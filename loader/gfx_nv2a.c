// NV2A (GPU) backend for the Racer loader. Used when pbkit initialises (real hardware);
// the software rasterizer in gfx_render.c is the fallback (e.g. xbased native mode).
// Based on the nxdk "mesh" sample structure (MIT-licensed nxdk).
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <hal/video.h>
#include <pbkit/pbkit.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>

extern void HleLog(const char* fmt, ...);
#define MASK(mask, val) (((val) << (ffs(mask)-1)) & (mask))
#define MAXRAM 0x03FFAFFF
#define RING_BYTES (512 * 1024)
#define MAXTEX 8192

typedef struct TexPage {
  struct TexPage* next;
  uint8_t* base;
  unsigned slot, used;
} TexPage;
static TexPage* pages;
static unsigned poolPages, poolSlots, packedSaved;
static unsigned ringPeak, ringWraps, frameBytes, peakFrameBytes;
#define NV_FMT_DXT1 0x0C
typedef struct { void* mem; TexPage* page; int dxt, a1, packed; int w, h, lw, lh, fmt; int pw, ph; float us, vs; unsigned swapOff; unsigned char swapped, onDisk; } GTex;
static GTex* gt;
static int nvOk, frameOpen;
static uint8_t* ring; static uint32_t ringPos;
static GTex white;
static unsigned boundTex; static unsigned char* nvFreed; static unsigned nvUseFreed;
unsigned nvTexBytes, nvTexCount, nvBig565, nvBigAlpha, nvSmall;
static int curW = 640, curH = 480;

static void LoadShaders(void) {
  uint32_t *p;
  static const uint32_t vs_program[] = {
#include "vs.inl"
  };
  p = pb_begin();
  p = pb_push1(p, NV097_SET_TRANSFORM_PROGRAM_START, 0);
  p = pb_push1(p, NV097_SET_TRANSFORM_EXECUTION_MODE,
               MASK(NV097_SET_TRANSFORM_EXECUTION_MODE_MODE, NV097_SET_TRANSFORM_EXECUTION_MODE_MODE_PROGRAM)
               | MASK(NV097_SET_TRANSFORM_EXECUTION_MODE_RANGE_MODE, NV097_SET_TRANSFORM_EXECUTION_MODE_RANGE_MODE_PRIV));
  p = pb_push1(p, NV097_SET_TRANSFORM_PROGRAM_CXT_WRITE_EN, 0);
  pb_end(p);
  p = pb_begin();
  p = pb_push1(p, NV097_SET_TRANSFORM_PROGRAM_LOAD, 0);
  pb_end(p);
  for (unsigned i = 0; i < sizeof(vs_program) / 16; i++) {
    p = pb_begin();
    pb_push(p++, NV097_SET_TRANSFORM_PROGRAM, 4);
    memcpy(p, &vs_program[i * 4], 16); p += 4;
    pb_end(p);
  }
  // the vertex program outputs window coordinates already, so the fixed viewport stage must be the identity
  p = pb_begin();
  { static const float vo[4] = {0, 0, 0, 0}, vsc[4] = {1, 1, 1, 1};
    pb_push(p++, NV097_SET_VIEWPORT_OFFSET, 4); memcpy(p, vo, 16); p += 4;
    pb_push(p++, NV097_SET_VIEWPORT_SCALE, 4); memcpy(p, vsc, 16); p += 4; }
  pb_end(p);
  p = pb_begin();
#include "ps.inl"
  pb_end(p);
}

static int Log2i(int v) { int l = 0; while ((1 << l) < v) l++; return l; }
static uint32_t Swz(int x, int y, int lw, int lh) {
  uint32_t r = 0; int bit = 0, ix = 0, iy = 0, bx = lw, by = lh;
  while (bx || by) {
    if (bx) { r |= (uint32_t)((x >> ix) & 1) << bit++; ix++; bx--; }
    if (by) { r |= (uint32_t)((y >> iy) & 1) << bit++; iy++; by--; }
  }
  return r;
}

static int ReadCfg(void) { // E:\racer-gpu.txt: "nv2a" forces GPU, "soft" forces software
  FILE* f = fopen("E:\\racer-gpu.txt", "r"); if (!f) f = fopen("D:\\racer-gpu.txt", "r"); if (!f) return 0;
  char b[16] = {0}; fgets(b, sizeof b, f); fclose(f); return !strncmp(b, "nv32", 4) ? 2 : !strncmp(b, "nv2a", 4) ? 1 : !strncmp(b, "soft", 4) ? -1 : 0;
}
static void MemLog(const char* w) { MM_STATISTICS ms; ms.Length = sizeof ms; if (MmQueryStatistics(&ms) >= 0) HleLog("mem[%s]: avail %u KB committed %u KB", w, ms.AvailablePages * 4, ms.VirtualMemoryBytesCommitted / 1024); }
void DbgMark(int n);
static void Stage(unsigned short c) { DbgMark(c == 0xF800 ? 3 : c == 0x07E0 ? 4 : c == 0xFFE0 ? 5 : c == 0x001F ? 6 : 7); }
int pbActive;
unsigned nvTexBudget; static void SwapInit(void);
static void ArenaInit(void);
static unsigned arenaSize, arenaFreeBytes;
int nvNoDxt;
int NvInit(void) {
  // "nv32" keeps 32-bit scanout for comparison. Software always needs 32-bit.
  int cfg = ReadCfg();
  if (cfg < 0) return 0;
  nvNoDxt = cfg == 2;   // nv32 = quality mode: 32-bit scanout and no texture compression
  bool rgb565 = cfg != 2 && XVideoSetMode(640, 480, 16, REFRESH_DEFAULT);
  if (!rgb565 && XVideoGetMode().bpp != 32)
    XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);
  pb_set_color_format(rgb565 ? NV097_SET_SURFACE_FORMAT_COLOR_LE_R5G6B5 :
                      NV097_SET_SURFACE_FORMAT_COLOR_LE_A8R8G8B8, false);
  HleLog("nv2a: cfg=%d scanout %d bpp", cfg, XVideoGetMode().bpp);
  Stage(0xF800);
  MemLog("before pb_init");
  if (pb_init() != 0) {
    if (rgb565) XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);
    HleLog("nv2a: pb_init failed, using software renderer"); return 0;
  }
  MemLog("after pb_init"); { extern int pbActive; pbActive = 1; }
  pb_show_front_screen(); Stage(0x07E0);
  curW = pb_back_buffer_width(); curH = pb_back_buffer_height();
  ring = (uint8_t*)MmAllocateContiguousMemoryEx(RING_BYTES, 0, MAXRAM, 0, PAGE_READWRITE | PAGE_WRITECOMBINE);
  if (!ring) { pb_kill(); if (rgb565) XVideoSetMode(640, 480, 32, REFRESH_DEFAULT); HleLog("nv2a: no ring memory"); return 0; }
  Stage(0xFFE0); LoadShaders(); Stage(0x001F);
  // 4x4 opaque white texture for untextured draws
  white.w = white.h = 4; white.lw = white.lh = 2; white.fmt = NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A8R8G8B8;
  white.mem = MmAllocateContiguousMemoryEx(64, 0, MAXRAM, 0, PAGE_READWRITE | PAGE_WRITECOMBINE);
  if (white.mem) memset(white.mem, 0xFF, 64);
  ArenaInit();
  MemLog("after nv setup");
  Stage(0xFFFF); nvOk = 1; HleLog("nv2a: pbkit up, %dx%d", curW, curH);
  return 1;
}

// xbased may keep Z24S8 solely on the host GPU. Mirror opaque Z writes
// at 1/4 resolution for DirectDraw locks. Never read stale tiled VRAM.
#define ZW 160
#define ZH 120
static uint16_t zMirror[ZH][ZW], zPrev[ZH][ZW];
static unsigned dbgT, dbgM, dbgA, dbgF, dbgW, reads, touched, lateSky, lateOverlay, world, nDraw;
static unsigned trace, drawBudget, prevVbl, vblSkipped, uploadN, busyN, flipN;
static uint64_t vt, bt, ft, ut, rt, zt, dt;
void NvLogGpuErrors(void) {   // from a normal thread; the interrupt code only records
  extern void pb_gpu_errors(unsigned*); static unsigned seenG, seenP, seenS; unsigned v[15]; pb_gpu_errors(v);
  if (v[0] != seenG && (!seenG || v[0] >= seenG * 2 || v[0] - seenG >= 500)) { seenG = v[0];
    HleLog("GPU ERROR count %u first: nsource %x class %x method %x data %x/%x; last: nsource %x method %x data %x", v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8]); }
  if (v[13] != seenS && (!seenS || v[13] >= seenS * 2)) { seenS = v[13]; HleLog("GPU ERROR stuck wait %u times, last at %u", v[13], v[14]); }
  if (v[9] != seenP && (!seenP || v[9] >= seenP * 2)) { seenP = v[9]; HleLog("GPU ERROR push buffer count %u put %x hwput %x hwget %x", v[9], v[10], v[11], v[12]); }
}
unsigned gfxZFunc = 0x203;
static uint64_t ticks(void) { return KeQueryPerformanceCounter(); }
static unsigned micros(uint64_t t) {
  static uint64_t hz;
  if (!hz) hz = KeQueryPerformanceFrequency();
  return hz ? (unsigned)(t * 1000000ull / hz) : 0;
}
static void ZTri(const float* a) {
  const float *b = a+10, *c = a+20;
  float x=a[0]*.25f, y=a[1]*.25f, u=b[0]*.25f, v=b[1]*.25f, q=c[0]*.25f, r=c[1]*.25f;
  if (!(x>-32768 && x<32768 && y>-32768 && y<32768 && u>-32768 && u<32768 &&
        v>-32768 && v<32768 && q>-32768 && q<32768 && r>-32768 && r<32768)) return;
  float area=(u-x)*(r-y)-(q-x)*(v-y);
  if (area > -.001f && area < .001f) return;
  int l=(int)(x<u?(x<q?x:q):(u<q?u:q)), h=(int)(x>u?(x>q?x:q):(u>q?u:q));
  int top=(int)(y<v?(y<r?y:r):(v<r?v:r)), bot=(int)(y>v?(y>r?y:r):(v>r?v:r));
  if (l<0) l=0; if (h>=ZW) h=ZW-1;
  if (top<0) top=0; if (bot>=ZH) bot=ZH-1;
  float inv=1.f/area, ds=(r-y)*inv, dt=(y-v)*inv;
  for (int j=top;j<=bot;j++) {
    float s=(l+.5f-x)*ds-(j+.5f-y)*(q-x)*inv;
    float t=(l+.5f-x)*dt+(j+.5f-y)*(u-x)*inv;
    for (int i=l;i<=h;i++,s+=ds,t+=dt) {
      if (s<0 || t<0 || s+t>1) continue;
      float z=a[2]+s*(b[2]-a[2])+t*(c[2]-a[2]);
      if (!(z>=0 && z<1)) continue;
      uint16_t depth=(uint16_t)(z*65535.f);
      if (depth < zMirror[j][i]) { if(zMirror[j][i]==65535) touched++; zMirror[j][i]=depth; }
    }
  }
}
void NvReadDepth(unsigned w,unsigned h,uint16_t* out) {
  uint64_t start=ticks();
  if (!reads++) { memset(zMirror,255,sizeof zMirror); memset(zPrev,255,sizeof zPrev); }
  const uint16_t (*zs)[ZW] = world ? zMirror : zPrev;   // the game locks Z at the start of a frame, so it wants the previous frame's depth
  if (!(reads%180)) { char row[41]; for (int gy=0; gy<ZH; gy+=10) { for (int gx=0; gx<ZW; gx+=4) { uint16_t z=zs[gy][gx]; row[gx/4]= z==65535 ? '.' : (char)('0'+z*10/65536); } row[40]=0; HleLog("zmap %s", row); } }
  if (reads<=3 || !(reads%180)) HleLog("depth: lock %u size %ux%u draw %u covered %u/19200",reads,w,h,nDraw,touched);
  for(unsigned j=0;j<h;j++) {
    unsigned sy=(h-1-j)*ZH/h;
    uint16_t* row=out+j*w;
    if(w==640) for(unsigned i=0;i<ZW;i++) {
      uint16_t z=zs[sy][i]; row[4*i]=row[4*i+1]=row[4*i+2]=row[4*i+3]=z;
    } else for(unsigned i=0;i<w;i++) row[i]=zs[sy][i*ZW/w];
  }
  zt+=ticks()-start;
}
unsigned volatile nvDbg[8];
const char* volatile nvSite = "-";
extern void pb_irq_snapshot(unsigned *);
extern void pb_vbl_slice(void);
extern DWORD pb_retired_count(void);
static unsigned priorRetired, retryAt;
static int stopped, presented, strictFlip;
static void IrqTrace(const char *site) {
  unsigned v[16]; pb_irq_snapshot(v);
  HleLog("irq %s isr %u dpc %u/%u vbl %u ready/retired %u/%u pmc %x/%x crtc %x/%x",
         site,v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9]);
  HleLog("irq gr %x fifo %x source %x addr %x data %x scan %x",
         v[10],v[11],v[12],v[13],v[14],v[15]);
}
static unsigned timeouts;
static int TimedOut(uint64_t start) {   // never give up on the game: log, then let the caller carry on without the wait
  if (micros(ticks()-start)<100000) return 0;
  if (++timeouts <= 3 || !(timeouts % 600)) { HleLog("nv2a: wait timed out at %s (#%u)", nvSite, timeouts); IrqTrace(nvSite); }
  return 1;
}
static void NvStopDump(const char* why) {
  extern unsigned pb_pfifo_dump(unsigned);
  volatile uint32_t* g = (volatile uint32_t*)0xFD400000u;   // PGRAPH
  HleLog("GPU STOP %s site %s", why, nvSite);
  HleLog("r1 put %x get %x st %x", pb_pfifo_dump(0), pb_pfifo_dump(1), pb_pfifo_dump(2));
  HleLog("r2 pgst %x intr %x nsrc %x", g[0x700 / 4], g[0x100 / 4], g[0x108 / 4]);
  HleLog("r3 trapaddr %x data %x fifoI %x", g[0x704 / 4], g[0x708 / 4], pb_pfifo_dump(3));
  HleLog("r4 tex draws %u arena %u/%u", nvTexCount, (arenaSize - arenaFreeBytes) / 1024, arenaSize / 1024);
}
static unsigned pushBytes;
static int BeginFrame(void) {
  if (stopped) return 0;
  if (frameOpen) return 1;
  uint64_t t=ticks();
  if (!presented) {
    strictFlip=(*(volatile uint32_t*)0xFD680500u != 0);
    IrqTrace("first");
  } else if (strictFlip) {
    if (retryAt && (int)(GetTickCount()-retryAt)<0 && pb_retired_count()==priorRetired) return 0;
    retryAt=0;
    nvSite="retire"; { static int bc; unsigned v[16]; pb_irq_snapshot(v); ++bc; nvDbg[4]=bc; nvDbg[5]=priorRetired; nvDbg[6]=v[4]; nvDbg[7]=v[5]; }
    while (pb_retired_count()==priorRetired) {
      pb_vbl_slice();
      if (pb_retired_count()==priorRetired && TimedOut(t)) { static int rd; if (++rd == 1 || rd % 200 == 0) { NvStopDump("retire"); unsigned v[16]; pb_irq_snapshot(v); HleLog("r5 i%u d%u/%u v%u n%u ret%u prior%u", v[0], v[1], v[2], v[3], v[4], v[5], priorRetired); } retryAt=GetTickCount()+100; return 0; }
    }
  }
  else if (pb_get_vbl_counter()!=prevVbl) ++vblSkipped;
  else {
    nvSite="vbl";
    while (pb_get_vbl_counter()==prevVbl) {
      pb_vbl_slice();
      if (pb_get_vbl_counter()==prevVbl && TimedOut(t)) break;
    }
  }
  vt+=ticks()-t;
  nvSite="reset"; pb_reset(); nvSite="reset-done"; if (!strictFlip) pb_target_back_buffer(); // pb_init and pb_finished already bind the target
  if (reads && world) { memcpy(zPrev,zMirror,sizeof zMirror); memset(zMirror,255,sizeof zMirror); touched=0; }
  nDraw=world=0; drawBudget=6;
  frameBytes = ringPos = 0; pushBytes = 0; frameOpen = 1; return 1;
}

void NvClear(int color, int depth, float r, float g, float b) {
  if (!BeginFrame()) return;
  if (depth) { if (reads) memset(zMirror,255,sizeof zMirror); touched=world=0; }
  nvSite="clr-depth"; if (depth) {   // honour the game's clear depth: The Phantom Menace uses reversed Z (clears to 0)
    extern float gfxClearDepth; uint32_t* p = pb_begin();
    pb_push(p++, NV20_TCL_PRIMITIVE_3D_CLEAR_VALUE_HORIZ, 2); *(p++) = (curW - 1) << 16; *(p++) = (curH - 1) << 16;
    pb_push(p++, NV20_TCL_PRIMITIVE_3D_CLEAR_VALUE_DEPTH, 3); *(p++) = (uint32_t)(gfxClearDepth * 16777215.0f) << 8; *(p++) = 0; *(p++) = 0x03;
    pb_end(p); }
  nvSite="clr-fill"; if (color) pb_fill(0, 0, curW, curH, 0xFF000000u | ((uint32_t)(r * 255.f + .5f) << 16) | ((uint32_t)(g * 255.f + .5f) << 8) | (uint32_t)(b * 255.f + .5f));
  nvSite="clr-done";
}

// Swizzled allocations are powers of two. Pack sub-page textures into
// fixed-size slots, keeping offsets at least 128-byte aligned.
// Texture arena: one contiguous block taken at startup (while memory is clean) and carved up here. Thousands of separate kernel
// allocations fragment the limited contiguous memory below 64 MB and make later loads (after a race) fail.
#define ARENA_MAXBLK 4096
static uint8_t* arena; static unsigned arenaSize, arenaFreeBytes, arenaPeak, arenaNblk, arenaFallbacks;
static struct { unsigned off, len; } arenaBlk[ARENA_MAXBLK];   // free blocks sorted by offset
static int InArena(const void* p) { return arena && (const uint8_t*)p >= arena && (const uint8_t*)p < arena + arenaSize; }
static void ArenaInit(void) {
  static const unsigned mb[] = { 24, 20, 16, 12, 8, 6 };
  MM_STATISTICS ms; ms.Length = sizeof ms; unsigned cap = 24;   // on a 64 MB console take at most a third of what is free
  if (MmQueryStatistics(&ms) >= 0) { cap = ms.TotalPhysicalPages <= 16384u ? 6u : 16u;   // 64 MB console: small arena, the game heap needs the rest (bigger textures fall back to kernel allocations)
    HleLog("nv2a: %u MB free, arena cap %u MB", ms.AvailablePages * 4u / 1024u, cap); }
  for (unsigned i = 0; i < sizeof mb / sizeof *mb && !arena; i++) {
    if (mb[i] > cap && i + 1 < sizeof mb / sizeof *mb) continue;
    arena = (uint8_t*)MmAllocateContiguousMemoryEx(mb[i] << 20, 0, MAXRAM, 0, PAGE_READWRITE | PAGE_WRITECOMBINE);
    if (arena) arenaSize = mb[i] << 20;
  }
  if (arena) { arenaBlk[0].off = 0; arenaBlk[0].len = arenaSize; arenaNblk = 1; arenaFreeBytes = arenaSize; }
  nvTexBudget = arenaSize >= (16u << 20) ? 14u << 20 : 6u << 20; SwapInit();
  { FILE* f = fopen("D:\\texbudget.txt", "r"); if (f) { unsigned kb = 0; if (fscanf(f, "%u", &kb) == 1 && kb >= 512) nvTexBudget = kb << 10; fclose(f); HleLog("nv2a: test budget %u KB", nvTexBudget / 1024); } }   // test hook: force a small budget   // what the game is told it has for textures (it evicts its texture cache against this)
  HleLog("nv2a: texture arena %u KB at %p, budget %u KB", arenaSize / 1024, arena, nvTexBudget / 1024);
}
static void* ArenaAlloc(unsigned size) {
  size = (size + 127u) & ~127u; unsigned best = ~0u;
  for (unsigned i = 0; i < arenaNblk; i++) if (arenaBlk[i].len >= size && (best == ~0u || arenaBlk[i].len < arenaBlk[best].len)) best = i;
  if (best == ~0u) { arenaFallbacks++; return NULL; }
  void* r = arena + arenaBlk[best].off;
  arenaBlk[best].off += size; arenaBlk[best].len -= size; arenaFreeBytes -= size;
  if (!arenaBlk[best].len) { for (unsigned i = best; i + 1 < arenaNblk; i++) arenaBlk[i] = arenaBlk[i + 1]; arenaNblk--; }
  if (arenaSize - arenaFreeBytes > arenaPeak) arenaPeak = arenaSize - arenaFreeBytes;
  return r;
}
static void ArenaFree(void* p, unsigned size) {
  size = (size + 127u) & ~127u; unsigned off = (unsigned)((uint8_t*)p - arena), i = 0;
  while (i < arenaNblk && arenaBlk[i].off < off) i++;
  int mergePrev = i > 0 && arenaBlk[i - 1].off + arenaBlk[i - 1].len == off;
  int mergeNext = i < arenaNblk && off + size == arenaBlk[i].off;
  arenaFreeBytes += size;
  if (mergePrev) { arenaBlk[i - 1].len += size; if (mergeNext) { arenaBlk[i - 1].len += arenaBlk[i].len; for (unsigned j = i; j + 1 < arenaNblk; j++) arenaBlk[j] = arenaBlk[j + 1]; arenaNblk--; } }
  else if (mergeNext) { arenaBlk[i].off = off; arenaBlk[i].len += size; }
  else if (arenaNblk < ARENA_MAXBLK) { for (unsigned j = arenaNblk; j > i; j--) arenaBlk[j] = arenaBlk[j - 1]; arenaBlk[i].off = off; arenaBlk[i].len = size; arenaNblk++; }
  // (a full free list simply leaks this block until the next arena reset; 4096 entries is far above normal use)
}
static void* ArenaMakeRoom(unsigned size);
static void* TexAlloc(unsigned size, TexPage** owner) {
  *owner = NULL;
  { void* a = ArenaAlloc(size); if (a) return a; }
  { void* a = ArenaMakeRoom(size); if (a) return a; }
  if (size >= 4096) return MmAllocateContiguousMemoryEx(size, 0, MAXRAM, 0, PAGE_READWRITE | PAGE_WRITECOMBINE);
  unsigned slot = size < 128 ? 128 : size;
  unsigned mask = ~0u >> (32 - 4096 / slot);
  TexPage* p = pages;
  while (p && (p->slot != slot || p->used == mask)) p = p->next;
  if (!p) {
    p = (TexPage*)calloc(1, sizeof *p);
    if (!p) return NULL;
    p->base = MmAllocateContiguousMemoryEx(4096, 0, MAXRAM, 0, PAGE_READWRITE | PAGE_WRITECOMBINE);
    if (!p->base) { free(p); return NULL; }
    p->slot = slot; p->next = pages; pages = p; poolPages++;
  }
  unsigned i = 0;
  while (p->used & (1u << i)) ++i;
  p->used |= 1u << i;
  *owner = p; poolSlots++;
  return p->base + i * slot;
}

static unsigned* TexCategory(const GTex* t) {
  if (t->pw * t->ph < 4096) return &nvSmall;
  return t->fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_R5G6B5 ? &nvBig565 : &nvBigAlpha;
}

static unsigned nvDrawsPending;
// Freed texture memory is reused at once (arena), so the GPU must be done with queued draws first. Cheap when nothing was drawn since the last wait.
static void NvWaitGpuIdle(void) { if (strictFlip && nvDrawsPending) { nvSite = "rel-busy"; unsigned t0 = GetTickCount(); while (pb_busy() && GetTickCount() - t0 < 250) {} nvDrawsPending = 0; } }
static void TexRelease(GTex* t) {
  NvWaitGpuIdle();
  TexPage* p = t->page;
  unsigned size0 = t->fmt == NV_FMT_DXT1 ? t->pw * t->ph / 2 : t->pw * t->ph * (t->fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A8R8G8B8 ? 4 : 2);
  if (InArena(t->mem)) ArenaFree(t->mem, size0);
  else if (!p) MmFreeContiguousMemory(t->mem);
  else {
    unsigned i = ((uint8_t*)t->mem - p->base) / p->slot;
    p->used &= ~(1u << i); poolSlots--;
    if (!p->used) {
      TexPage** link = &pages;
      while (*link != p) link = &(*link)->next;
      *link = p->next;
      MmFreeContiguousMemory(p->base); free(p); poolPages--;
    }
  }
  unsigned size = t->fmt == NV_FMT_DXT1 ? t->pw * t->ph / 2 : t->pw * t->ph * (t->fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A8R8G8B8 ? 4 : 2);
  nvTexBytes -= size; nvTexCount--; *TexCategory(t) -= size;
  if (t->packed) packedSaved -= size;
  memset(t, 0, sizeof *t);
}

// ---- texture swap file. The game never releases a race's textures (on a PC they simply pile up in system memory), so when the
// GPU copy goes over budget the least recently drawn ones are written to the hard drive and their memory is reused. A texture
// that is drawn again is read back. Leaked ones are never drawn again and so cost only disk space until the next start.
static HANDLE swapF; static unsigned swapEnd, swapOuts, swapIns, swapFail; static unsigned* nvLastBind; static unsigned nvFrameNo;
static unsigned TexBytes(const GTex* t) { return t->fmt == NV_FMT_DXT1 ? t->pw * t->ph / 2 : t->pw * t->ph * (t->fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A8R8G8B8 ? 4 : 2); }
static void SwapInit(void) {
  swapF = CreateFileA("E:\\tpm-texcache.bin", GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  if (swapF == INVALID_HANDLE_VALUE) { HleLog("nv2a: swap file on E: failed (error %u), trying next to the game", (unsigned)GetLastError()); swapF = CreateFileA("D:\\tpm-texcache.bin", GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL); }
  if (swapF == INVALID_HANDLE_VALUE) swapF = NULL;
  HleLog("nv2a: texture swap file %s", swapF ? "ready" : "unavailable (textures stay in memory)");
}
static int SwapOut(GTex* t) {
  unsigned size = TexBytes(t), off = t->onDisk ? t->swapOff : swapEnd;
  if (!swapF || swapEnd > (768u << 20)) return 0;
  if (!t->onDisk) {
    DWORD done = 0;
    if (SetFilePointer(swapF, (LONG)off, NULL, FILE_BEGIN) == 0xFFFFFFFFu || !WriteFile(swapF, t->mem, size, &done, NULL) || done != size) { if (++swapFail <= 3) HleLog("nv2a: swap write failed at %u (error %u)", off, (unsigned)GetLastError()); if (swapFail > 8) { CloseHandle(swapF); swapF = NULL; } return 0; }
    swapEnd += size;
  }
  GTex keep = *t; TexRelease(t); *t = keep; t->mem = NULL; t->page = NULL; t->swapped = 1; t->onDisk = 1; t->swapOff = off; swapOuts++;
  return 1;
}
static int SwapIn(GTex* t) {
  unsigned size = TexBytes(t);
  if (!swapF) { t->swapped = 0; return 0; }
  void* m = TexAlloc(size, &t->page); if (!m) return 0;
  DWORD done = 0;
  if (SetFilePointer(swapF, (LONG)t->swapOff, NULL, FILE_BEGIN) == 0xFFFFFFFFu || !ReadFile(swapF, m, size, &done, NULL) || done != size) { if (++swapFail <= 3) HleLog("nv2a: swap read failed at %u", t->swapOff); memset(m, 0xFF, size); }
  __asm__ __volatile__("sfence" ::: "memory");
  t->mem = m; t->swapped = 0; nvTexCount++; nvTexBytes += size; *TexCategory(t) += size; if (t->packed) packedSaved += size; swapIns++;
  return 1;
}
static unsigned SwapOldest(unsigned minAge) {
  unsigned best = 0, bestAge = minAge;
  if (swapF && gt && nvLastBind) for (unsigned h = 1; h < MAXTEX; h++) if (gt[h].mem) { unsigned age = nvFrameNo + 1 - nvLastBind[h]; if (age > bestAge) { bestAge = age; best = h; } }
  return best;
}
// The arena is full in the middle of a load: make room now rather than spilling into the memory the game itself needs.
static void* ArenaMakeRoom(unsigned size) {
  for (int n = 0; n < 24; n++) {
    unsigned h = SwapOldest(120);
    if (!h || !SwapOut(&gt[h])) break;
    void* a = ArenaAlloc(size); if (a) return a;
  }
  return NULL;
}
// Once a frame, over budget: push out the textures that have gone longest without being drawn. A real drive is slow, so
// each frame does only a little: at most 8 textures, 128 KB written, or about 2 ms.
static void SwapEvict(void) {
  if (!swapF || !gt || !nvLastBind || nvTexBytes <= nvTexBudget) return;
  unsigned target = nvTexBudget - (nvTexBudget >> 3), written = 0; uint64_t start = ticks();
  for (int n = 0; n < 8 && nvTexBytes > target && written < 131072 && micros(ticks() - start) < 2000; n++) {
    unsigned h = SwapOldest(300);   // never touch anything drawn or uploaded in the last 5 seconds
    if (!h) break;
    unsigned before = swapEnd;
    if (!SwapOut(&gt[h])) break;
    written += swapEnd - before;
  }
  { static unsigned lastLog; if (swapOuts - lastLog >= 200) { lastLog = swapOuts; HleLog("swap: out %u in %u file %u KB, gpu textures %u KB", swapOuts, swapIns, swapEnd / 1024, nvTexBytes / 1024); } }
}

// Only narrow channels that expand exactly, including alpha on later Lock.
static int Fits4444(const uint8_t* src, int pitch, int w, int h) {
  for (int y = 0; y < h; y++) {
    const uint32_t* row = (const uint32_t*)(src + (size_t)y * pitch);
    for (int x = 0; x < w; x++)
      if ((row[x] ^ (row[x] >> 4)) & 0x0f0f0f0fu) return 0;
  }
  return 1;
}


// DXT1 for big opaque 16-bit textures (terrain, sky): 4:1 against 16-bit, endpoints from the block's inset bounding box.
static uint32_t Rgb565To888(unsigned c) { unsigned r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31; return ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2); }
static int Opaque1555(const uint8_t* src, int pitch, int w, int h) {
  for (int y = 0; y < h; y++) { const uint16_t* r = (const uint16_t*)(src + (size_t)y * pitch); for (int x = 0; x < w; x++) if (!(r[x] & 0x8000)) return 0; }
  return 1;
}
static void EncodeDxt1(uint8_t* dst, const uint8_t* src, int pitch, int w, int h, int pw, int ph, int a1) {
  for (int by = 0; by < ph / 4; by++) for (int bx = 0; bx < pw / 4; bx++) {
    int px[16][3]; int mn[3] = {255,255,255}, mx[3] = {0,0,0};
    for (int i = 0; i < 16; i++) {
      int sx = bx * 4 + (i & 3), sy = by * 4 + (i >> 2); if (sx >= w) sx = w - 1; if (sy >= h) sy = h - 1;
      unsigned c = ((const uint16_t*)(src + (size_t)sy * pitch))[sx];
      if (a1) c = ((c & 0x7fe0) << 1) | (c & 0x1f) | ((c >> 4) & 0x20);   // 1555 -> 565 (green LSB from its MSB)
      uint32_t v = Rgb565To888(c); px[i][0] = (v >> 16) & 255; px[i][1] = (v >> 8) & 255; px[i][2] = v & 255;
      for (int k = 0; k < 3; k++) { if (px[i][k] < mn[k]) mn[k] = px[i][k]; if (px[i][k] > mx[k]) mx[k] = px[i][k]; }
    }
    int hi[3], lo[3]; for (int k = 0; k < 3; k++) { int in = (mx[k] - mn[k]) / 16; hi[k] = mx[k] - in; lo[k] = mn[k] + in; }
    unsigned c0 = ((hi[0] >> 3) << 11) | ((hi[1] >> 2) << 5) | (hi[2] >> 3), c1 = ((lo[0] >> 3) << 11) | ((lo[1] >> 2) << 5) | (lo[2] >> 3);
    uint32_t idx = 0;
    if (c0 != c1) {
      if (c0 < c1) { unsigned t = c0; c0 = c1; c1 = t; }
      uint32_t a = Rgb565To888(c0), b = Rgb565To888(c1); int pal[4][3];
      for (int k = 0; k < 3; k++) { int sh = 16 - 8 * k; int ca = (a >> sh) & 255, cb = (b >> sh) & 255; pal[0][k] = ca; pal[1][k] = cb; pal[2][k] = (2 * ca + cb) / 3; pal[3][k] = (ca + 2 * cb) / 3; }
      for (int i = 0; i < 16; i++) { int best = 0, bd = 1 << 30; for (int j = 0; j < 4; j++) { int d = 0; for (int k = 0; k < 3; k++) { int e = px[i][k] - pal[j][k]; d += e * e; } if (d < bd) { bd = d; best = j; } } idx |= (uint32_t)best << (2 * i); }
    }
    uint8_t* o = dst + ((size_t)by * (pw / 4) + bx) * 8;
    o[0] = c0 & 255; o[1] = c0 >> 8; o[2] = c1 & 255; o[3] = c1 >> 8; o[4] = idx; o[5] = idx >> 8; o[6] = idx >> 16; o[7] = idx >> 24;
  }
}
static unsigned DecodeDxt1Px(const uint8_t* mem, int pw, int x, int y, int a1) {
  const uint8_t* o = mem + (((size_t)(y >> 2) * (pw / 4)) + (x >> 2)) * 8; unsigned c0 = o[0] | o[1] << 8, c1 = o[2] | o[3] << 8;
  unsigned idx = (o[4] | o[5] << 8 | o[6] << 16 | (unsigned)o[7] << 24) >> (2 * ((y & 3) * 4 + (x & 3))) & 3; unsigned c;
  if (idx == 0) c = c0; else if (idx == 1) c = c1; else {
    uint32_t a = Rgb565To888(c0), b = Rgb565To888(c1); int wa = idx == 2 ? 2 : 1, wb = 3 - wa; unsigned ch[3];
    for (int k = 0; k < 3; k++) { int sh = 16 - 8 * k; ch[k] = (wa * ((a >> sh) & 255) + wb * ((b >> sh) & 255)) / 3; }
    c = ((ch[0] >> 3) << 11) | ((ch[1] >> 2) << 5) | (ch[2] >> 3);
  }
  return a1 ? (((c & 0xffc0) >> 1) | (c & 0x1f) | 0x8000) : c;
}

static void UploadTexture(unsigned handle, int w, int h, int pitch, int bpp, uint32_t amask, const uint8_t* src) {
  nvSite="upload";
  if (!gt) gt = (GTex*)calloc(MAXTEX, sizeof(GTex));
  if (handle >= MAXTEX) { static unsigned over; if (++over <= 5 || over % 500 == 0) HleLog("nv2a: TEXTURE HANDLE %u over limit (#%u)", handle, over); }
  if (!gt || handle == 0 || handle >= MAXTEX || !src || w < 1 || h < 1 || w > 2048 || h > 2048) return;
  GTex* t = &gt[handle]; if (nvFreed) nvFreed[handle] = 0;
  if (t->swapped) memset(t, 0, sizeof *t);   // new pixels replace the copy on disk
  t->onDisk = 0;
  if (!nvLastBind) nvLastBind = (unsigned*)calloc(MAXTEX, sizeof(unsigned)); if (nvLastBind) nvLastBind[handle] = nvFrameNo + 1;   // an upload counts as a use
  int fmt = bpp == 32 ? NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A8R8G8B8 : amask == 0x8000 ? NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A1R5G5B5 :
            amask == 0xF000 ? NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A4R4G4B4 : NV097_SET_TEXTURE_FORMAT_COLOR_SZ_R5G6B5;
  int bytes = bpp == 32 ? 4 : 2;
  int lw = Log2i(w < 4 ? 4 : w), lh = Log2i(h < 4 ? 4 : h), pw = 1 << lw, ph = 1 << lh;   // non-power-of-two images are padded; UVs are rescaled at draw time
  int packed = bpp == 32 && pw * ph >= 4096 && Fits4444(src, pitch, w, h);
  if (packed) { fmt = NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A4R4G4B4; bytes = 2; }
  int a1 = fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A1R5G5B5;
  int dxt = !nvNoDxt && bpp == 16 && pw * ph >= 16384 && w >= 8 && h >= 8 && (fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_R5G6B5 || (a1 && Opaque1555(src, pitch, w, h)));
  if (dxt) fmt = NV_FMT_DXT1;
  if (t->mem && (t->pw != pw || t->ph != ph || t->fmt != fmt || t->packed != packed || t->a1 != (dxt ? a1 : 0))) {
    nvSite="upl-busy"; while (pb_busy()) {}
    TexRelease(t);
  }
  if (!t->mem) {
    unsigned size = dxt ? (unsigned)pw * ph / 2 : (unsigned)pw * ph * bytes;
    nvSite="upl-alloc"; t->mem = TexAlloc(size, &t->page); nvSite="upl-alloced";
    if (!t->mem) { HleLog("nv2a: texture alloc failed %dx%d", w, h); return; }
    t->pw = pw; t->ph = ph; t->lw = lw; t->lh = lh; t->fmt = fmt; t->packed = packed; t->dxt = dxt; t->a1 = dxt ? a1 : 0;
    nvTexCount++; nvTexBytes += size; *TexCategory(t) += size;
    { static unsigned hb[6][2], hc[6][2]; static unsigned n; int k = packed ? 4 : fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A8R8G8B8 ? 3 : fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_R5G6B5 ? 0 : fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A1R5G5B5 ? 1 : 2; int big = pw * ph >= 16384;
      hb[k][big] += size / 1024; hc[k][big]++; if (++n % 40 == 0) HleLog("texhist KB(count) small/big: 565 %u(%u)/%u(%u) 1555 %u(%u)/%u(%u) 4444 %u(%u)/%u(%u) 8888 %u(%u)/%u(%u) packed %u(%u)/%u(%u)", hb[0][0],hc[0][0],hb[0][1],hc[0][1],hb[1][0],hc[1][0],hb[1][1],hc[1][1],hb[2][0],hc[2][0],hb[2][1],hc[2][1],hb[3][0],hc[3][0],hb[3][1],hc[3][1],hb[4][0],hc[4][0],hb[4][1],hc[4][1]); }
    if (packed) packedSaved += size;
    nvSite="upl-memset"; memset(t->mem, 0, size); nvSite="upl-memset-ok";
  }
  t->w = w; t->h = h; t->us = (float)w / pw; t->vs = (float)h / ph;
  nvSite="upl-encode"; if (dxt) { EncodeDxt1((uint8_t*)t->mem, src, pitch, w, h, pw, ph, a1); return; }
  // Texture memory is write-combined: scattered writes cost real hardware about 0.3 us per pixel (170 ms for a full
  // screen picture; emulators do not show it). So walk it in address order, one contiguous swizzled tile at a time.
  { static uint8_t ix[1024], iy[1024];
    int tw = pw < 32 ? pw : 32, th = ph < 32 ? ph : 32, n = tw * th;
    for (int j = 0; j < th; j++) for (int i = 0; i < tw; i++) { uint32_t k = Swz(i, j, t->lw, t->lh); ix[k] = (uint8_t)i; iy[k] = (uint8_t)j; }
    for (int ty = 0; ty < ph; ty += th) for (int tx = 0; tx < pw; tx += tw) {
      uint32_t base = Swz(tx, ty, t->lw, t->lh);
      for (int k = 0; k < n; k++) {
        int x = tx + ix[k], y = ty + iy[k], sx = x < w ? x : w - 1, sy = y < h ? y : h - 1;
        const uint8_t* row = src + (size_t)sy * pitch; uint32_t o = base + k;
        if (packed) {
          uint32_t c = ((const uint32_t*)row)[sx];
          ((uint16_t*)t->mem)[o] = ((c >> 16) & 0xf000) | ((c >> 12) & 0xf00) | ((c >> 8) & 0xf0) | ((c >> 4) & 15);
        } else if (bytes == 4) ((uint32_t*)t->mem)[o] = ((const uint32_t*)row)[sx];
        else ((uint16_t*)t->mem)[o] = ((const uint16_t*)row)[sx];
      }
    }
  }
}

void NvSetTexture(unsigned handle,int w,int h,int pitch,int bpp,uint32_t amask,const uint8_t* src) {
  uint64_t t=ticks(); UploadTexture(handle,w,h,pitch,bpp,amask,src); ut+=ticks()-t; uploadN++;
}
int NvGetTexture(unsigned handle, uint8_t* dst, int pitch, int w, int h, int bpp) {   // read the pixels back out of the GPU copy (the game read-modify-writes textures)
  if (!gt || handle == 0 || handle >= MAXTEX) return 0;
  GTex* t = &gt[handle]; int bytes = bpp == 32 ? 4 : 2;
  if (t->swapped) { nvSite = "swapin-get"; SwapIn(t); }
  if (!t->mem || t->w != w || t->h != h || (t->fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A8R8G8B8 || t->packed) != (bytes == 4)) return 0;
  if (t->fmt == NV_FMT_DXT1) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) ((uint16_t*)(dst + (size_t)y * pitch))[x] = (uint16_t)DecodeDxt1Px((uint8_t*)t->mem, t->pw, x, y, t->a1); return 1; }
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    uint32_t o = Swz(x, y, t->lw, t->lh);
    if (t->packed) {
      uint32_t c = ((uint16_t*)t->mem)[o];
      uint32_t n = ((c & 0xf000) << 12) | ((c & 0xf00) << 8) | ((c & 0xf0) << 4) | (c & 15);
      ((uint32_t*)(dst + (size_t)y * pitch))[x] = n * 17u;
    } else if (bytes == 4) ((uint32_t*)(dst + (size_t)y * pitch))[x] = ((uint32_t*)t->mem)[o];
    else ((uint16_t*)(dst + (size_t)y * pitch))[x] = ((uint16_t*)t->mem)[o];
  }
  return 1;
}
void NvBind(unsigned h) { boundTex = h < MAXTEX ? h : 0; if (boundTex) { if (!nvLastBind) nvLastBind = (unsigned*)calloc(MAXTEX, sizeof(unsigned)); if (nvLastBind) nvLastBind[boundTex] = nvFrameNo + 1; } }
void NvTick(void) { nvFrameNo++; nvSite = "swap-evict"; SwapEvict(); }
// Release a texture's GPU copy once the game has dropped every reference. Refuses (returns 0) if it was drawn in the last few frames.
unsigned NvTexSize(unsigned h) { if (!gt || h == 0 || h >= MAXTEX || !gt[h].mem) return 0; const GTex* t = &gt[h]; return t->fmt == NV_FMT_DXT1 ? t->pw * t->ph / 2 : t->pw * t->ph * (t->fmt == NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A8R8G8B8 ? 4 : 2); }
int NvFreeTexture(unsigned h) {
  if (gt && h && h < MAXTEX && gt[h].swapped) { memset(&gt[h], 0, sizeof gt[h]); return 1; }
  if (!gt || h == 0 || h >= MAXTEX || !gt[h].mem) return 0;
  if (nvLastBind && nvLastBind[h] && nvFrameNo + 1 - nvLastBind[h] < 4) return -1;
  nvSite="free-busy"; while (pb_busy()) {}
  TexRelease(&gt[h]); if (!nvFreed) nvFreed = (unsigned char*)calloc(MAXTEX, 1); if (nvFreed) nvFreed[h] = 1; return 1;
}

typedef struct { int blend, src, dst, depthTest, depthMask, alphaTest; } NvState;

static void NvDrawBatch(const float* v, unsigned nverts, const NvState* s);
void NvDraw(const float* v, unsigned nverts, const NvState* s) {
  uint64_t start = ticks(); NvDrawBatch(v, nverts, s); dt += ticks() - start;
}
// pbkit's command buffer (512 KB) is only rewound once a frame, and writing past it runs off the end of RAM. Busy levels of
// The Phantom Menace emit more than that, so count what a frame has pushed and rewind early, after the GPU has drained it.
static void NvDrawBatch(const float* v, unsigned nverts, const NvState* s) {
  nvDrawsPending = 1;
  nvSite="draw";
  // v: 10 floats per vertex: x,y,z,rw,u,v,r,g,b,a (screen space), triangle list
  if (!BeginFrame()) return;
  if (!nverts) return;
  const unsigned batch = (RING_BYTES / 120) * 3;
  while (nverts > batch) {
    NvDrawBatch(v, batch, s); v += batch * 10; nverts -= batch;
  }
  { unsigned need = 320 + (nverts / 255 + 1) * 24;
    if (pushBytes + need > 384 * 1024) { nvSite = "push-busy"; while (pb_busy()) {} pb_reset(); pushBytes = 0; ringPos = 0; }
    pushBytes += need; }
  if (ringPos + nverts * 40 > RING_BYTES) {
    nvSite="ring-busy"; uint64_t wait=ticks(); while (pb_busy()) {} rt+=ticks()-wait;
    ringPos = 0; ringWraps++;
  }
  frameBytes += nverts * 40;
  if (frameBytes > peakFrameBytes) peakFrameBytes = frameBytes;
  if (ringPos + nverts * 40 > ringPeak) ringPeak = ringPos + nverts * 40;
  ++nDraw;
  int farDepth = v[2]>=.9999f && nverts>=3 && v[12]>=.9999f && v[22]>=.9999f;
  if (world && !s->depthTest) { lateOverlay++; if (farDepth) lateSky++; }
  if (trace && drawBudget && world && (!s->depthTest || farDepth || (!s->depthMask && s->blend))) {
    HleLog("zdraw: order %u tex %u z24 %u test %d write %d cmp %x blend %d src %x dst %x",nDraw,boundTex,
      (unsigned)(v[2]>=0 && v[2]<=1 ? v[2]*16777215.f : 0),s->depthTest,s->depthMask,gfxZFunc,s->blend,s->src,s->dst);
    --drawBudget;
  }
  dbgT += s->depthTest != 0; dbgM += s->depthMask != 0; dbgA += s->alphaTest != 0; dbgF += (gfxZFunc==0x203 || gfxZFunc==0x201);
  if (s->depthTest && s->depthMask && (gfxZFunc==0x203 || gfxZFunc==0x201)) {
    ++world; ++dbgW;
    if (reads) {
      uint64_t start=ticks();
      for (unsigned i=0;i+2<nverts;i+=3) ZTri(v+i*10);
      zt+=ticks()-start;
    }
  }
  if (gt && boundTex && gt[boundTex].swapped) { nvSite = "swapin-draw"; SwapIn(&gt[boundTex]); nvSite = "draw"; }
  GTex* tt = (gt && boundTex && gt[boundTex].mem) ? &gt[boundTex] : &white;
  float us = tt->us > 0 ? tt->us : 1.0f, vs = tt->vs > 0 ? tt->vs : 1.0f;
  float* o = (float*)(ring + ringPos);
  for (unsigned i = 0; i < nverts; i++, v += 10, o += 10) {
    float w = v[3] > 1e-6f ? 1.0f / v[3] : 1e6f;
    o[0] = v[0]; o[1] = v[1]; o[2] = v[2] <= 0 ? 0 : v[2] >= 1 ? 16777215.0f : v[2] * 16777215.0f; o[3] = w;   // the NV2A does not divide by w itself
    o[4] = v[6]; o[5] = v[7]; o[6] = v[8]; o[7] = v[9];
    o[8] = v[4] * us; o[9] = v[5] * vs;
  }
  uint32_t base = (uint32_t)(uintptr_t)(ring + ringPos) & 0x03ffffff; ringPos += nverts * 40;
  if (gt && boundTex && !gt[boundTex].mem && nvFreed && nvFreed[boundTex]) { if (++nvUseFreed <= 30 || nvUseFreed % 1000 == 0) HleLog("texfree: DRAW USES FREED h=%u (count %u)", boundTex, nvUseFreed); }
  GTex* t = (gt && boundTex && gt[boundTex].mem) ? &gt[boundTex] : &white;
  // One 62-word state packet per draw, below pbkit’s 128-word limit.
  uint32_t* p;
  p = pb_begin();
  p = pb_push1(p, NV097_SET_DEPTH_TEST_ENABLE, s->depthTest ? 1 : 0);
  // Depth must be the game's z, not w: with w-buffering its reversed depth (clear 0, GREATER) hides everything near.
  p = pb_push1(p, NV097_SET_CONTROL0, NV097_SET_CONTROL0_STENCIL_WRITE_ENABLE | NV097_SET_CONTROL0_TEXTURE_PERSPECTIVE_ENABLE);
  p = pb_push1(p, NV097_SET_DEPTH_FUNC, gfxZFunc);
  p = pb_push1(p, NV097_SET_DEPTH_MASK, s->depthTest && s->depthMask ? 1 : 0);
  p = pb_push1(p, NV097_SET_BLEND_ENABLE, s->blend ? 1 : 0);
  p = pb_push1(p, NV097_SET_BLEND_FUNC_SFACTOR, s->src);
  p = pb_push1(p, NV097_SET_BLEND_FUNC_DFACTOR, s->dst);
  p = pb_push1(p, NV097_SET_ALPHA_TEST_ENABLE, s->alphaTest ? 1 : 0);
  p = pb_push1(p, NV097_SET_ALPHA_FUNC, NV097_SET_ALPHA_FUNC_V_NOTEQUAL);
  p = pb_push1(p, NV097_SET_ALPHA_REF, 0);
  p = pb_push1(p, NV097_SET_CULL_FACE_ENABLE, 0);
  p = pb_push2(p, NV20_TCL_PRIMITIVE_3D_TX_OFFSET(0), (DWORD)(uintptr_t)t->mem & 0x03ffffff,
               0x0000002a | ((uint32_t)t->fmt << 8) | (1u << 16) | ((uint32_t)t->lw << 20) | ((uint32_t)t->lh << 24));
  extern int gfxClampU, gfxClampV;
  // NV097 address modes 1 = repeat, 3 = clamp to edge.
  unsigned address = 0x10000u | (gfxClampU ? 3u : 1u) | ((gfxClampV ? 3u : 1u) << 8);
  p = pb_push1(p, NV20_TCL_PRIMITIVE_3D_TX_WRAP(0), address);
  p = pb_push1(p, NV20_TCL_PRIMITIVE_3D_TX_ENABLE(0), 0x4003ffc0);
  p = pb_push1(p, NV20_TCL_PRIMITIVE_3D_TX_FILTER(0), 0x02022000);   // plain bilinear; 0x04074000 is NV2A convolution (blurs text)
  p = pb_push1(p, NV20_TCL_PRIMITIVE_3D_TX_ENABLE(1), 0x0003ffc0);
  p = pb_push1(p, NV20_TCL_PRIMITIVE_3D_TX_ENABLE(2), 0x0003ffc0);
  p = pb_push1(p, NV20_TCL_PRIMITIVE_3D_TX_ENABLE(3), 0x0003ffc0);
  pb_push(p++, NV097_SET_VERTEX_DATA_ARRAY_FORMAT, 16);
  for (int i = 0; i < 16; i++) *(p++) = 2;
#define ATTR(idx, size, off) do { uint32_t* q = p; \
    q = pb_push1(q, NV097_SET_VERTEX_DATA_ARRAY_FORMAT + (idx) * 4, MASK(NV097_SET_VERTEX_DATA_ARRAY_FORMAT_TYPE, NV097_SET_VERTEX_DATA_ARRAY_FORMAT_TYPE_F) | MASK(NV097_SET_VERTEX_DATA_ARRAY_FORMAT_SIZE, (size)) | MASK(NV097_SET_VERTEX_DATA_ARRAY_FORMAT_STRIDE, 40)); \
    q = pb_push1(q, NV097_SET_VERTEX_DATA_ARRAY_OFFSET + (idx) * 4, base + (off)); p = q; } while (0)
  ATTR(0, 4, 0); ATTR(3, 4, 16); ATTR(9, 2, 32);
  // Real NV2A keeps a vertex-buffer cache that the CPU's write-combined ring writes do not invalidate (streaks on real hardware).
  // Confirmed on the console: SFENCE plus NV097_BREAK_VERTEX_BUFFER_CACHE (0x1710) before the draw.
  if (strictFlip) {
    __asm__ __volatile__("sfence" ::: "memory");
    p = pb_push1(p, 0x1710, 0);
  }
  pb_end(p);
  for (unsigned start = 0; start < nverts; start += 255) {
    unsigned n = nverts - start < 255 ? nverts - start : 255;
    p = pb_begin();
    p = pb_push1(p, NV097_SET_BEGIN_END, NV097_SET_BEGIN_END_OP_TRIANGLES);
    p = pb_push1(p, 0x40000000 | NV097_DRAW_ARRAYS, MASK(NV097_DRAW_ARRAYS_COUNT, (n - 1)) | MASK(NV097_DRAW_ARRAYS_START_INDEX, start));
    p = pb_push1(p, NV097_SET_BEGIN_END, NV097_SET_BEGIN_END_OP_END);
    pb_end(p);
  }
}

void NvPresent(void) {
  if (!BeginFrame()) return;
  uint64_t t=ticks();
  nvSite = "present-busy"; while (pb_busy()) { ++busyN; if (!(busyN & 63)) { if (TimedOut(t)) { if (strictFlip) { NvStopDump("busy"); stopped=1; frameOpen=0; return; } break; } Sleep(0); } }
  bt+=ticks()-t; t=ticks();
  if (strictFlip) priorRetired=pb_retired_count();
  { static int pc; unsigned v[16]; pb_irq_snapshot(v); ++pc; nvDbg[0]=pc; nvDbg[1]=priorRetired; nvDbg[2]=v[4]; nvDbg[3]=v[5]; }
  nvSite = "present-finished"; while (pb_finished()) { ++flipN; if (!(flipN & 63)) { if (TimedOut(t)) { if (strictFlip) { NvStopDump("finished"); stopped=1; frameOpen=0; return; } break; } Sleep(1); } }
  prevVbl=pb_get_vbl_counter(); nvSite = "present-done"; if (!presented) IrqTrace("submitted"); presented=1;
  ft+=ticks()-t;
  static unsigned frames, lastWraps;
  ++frames;
  NvLogGpuErrors();
  if (!(frames%180)) { HleLog("cost180: avg_us draw %u (includes depth mirror %u)", micros(dt)/180, micros(zt)/180); dt=0; }
  trace = frames%180 == 179;
  if (!(frames%180)) {
    static unsigned oldWrap;
    HleLog("stall180: avg_us vbl %u busy %u flip %u z %u spins %u/%u missed_wait %u uploads %u upload_us %u wraps %u wrap_us %u",
      micros(vt)/180,micros(bt)/180,micros(ft)/180,micros(zt)/180,busyN,flipN,vblSkipped,uploadN,micros(ut),ringWraps-oldWrap,micros(rt));
    HleLog("zstat: test %u mask %u alpha %u func %u world %u", dbgT, dbgM, dbgA, dbgF, dbgW); HleLog("depth180: locks_total %u late_noZ %u late_far_noZ %u covered %u",reads,lateOverlay,lateSky,touched);
    oldWrap=ringWraps; vt=bt=ft=ut=rt=zt=0;
    busyN=flipN=vblSkipped=uploadN=lateSky=lateOverlay=0;
  }
  if (frames == 1 || !(frames % 180) || (!lastWraps && ringWraps)) {
    HleLog("mem: ring peak %u/512 KiB frame peak %u KiB wraps %u", (ringPeak + 1023)/1024, (peakFrameBytes + 1023)/1024, ringWraps);
    HleLog("arena: used %u KB of %u KB, peak %u KB, free blocks %u, fallbacks %u", (arenaSize - arenaFreeBytes) / 1024, arenaSize / 1024, arenaPeak / 1024, arenaNblk, arenaFallbacks);
    HleLog("mem: pool %u slots %u pages saved %u KiB (est), exact 4444 saved %u KiB", poolSlots, poolPages, (poolSlots - poolPages)*4, packedSaved/1024);
    lastWraps = ringWraps;
  }
  frameOpen = 0;
}

// Leave the game for the dashboard (main menu button, or both triggers + Back + Start).
#include <hal/xbox.h>
#include <hal/audio.h>
void GoDashboard(void) {
  HleLog("returning to the dashboard");
  XAudioPause();
  pb_kill();
  XLaunchXBE(NULL);
}
