// Software renderer for the pre-transformed D3D6 vertices the game submits (D3DFVF_XYZRHW|DIFFUSE|SPECULAR|TEXn).
// The Xbox build runs in xbased "native" mode, which exposes no NV2A command processor to pbkit, so frames are
// rasterised on the CPU into a 640x480x32 back buffer and copied to the scan-out framebuffer on flip.
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <hal/video.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>

extern void HleLog(const char* fmt, ...);
extern int tex0Blend; extern bool depthMask; extern bool alphaTest; extern unsigned srcBlend, destBlend;
extern float clipScale[3], clipOffset[3];

#define SW 640
#define SH 480
static uint32_t* colorBuf; static uint16_t* depthBuf;
static unsigned frames, draws, tris;
static void StockPost(unsigned vcount);
int gfxCover = -1; int gfxCheatHover, gfx3dFrame = -100; static unsigned z3dDraws; extern int gfxCurX, gfxCurY, gfxPadDX, gfxPadDY;

typedef struct { int w, h, mask, fmt; uint32_t* px; uint16_t* p16; uint32_t hash; uint16_t* mip[5]; int nmip, mipTried; } Tex; // fmt 0=565 1=1555 2=4444 3=32bit(px)
static uint32_t* lut[3];
static void BuildLut(int f) { lut[f] = (uint32_t*)malloc(65536 * 4); if (!lut[f]) return; for (uint32_t v = 0; v < 65536; v++) { uint32_t r, g, b, a; if (f == 1) { r = ((v >> 10) & 31) * 255 / 31; g = ((v >> 5) & 31) * 255 / 31; b = (v & 31) * 255 / 31; a = (v & 0x8000) ? 255 : 0; } else if (f == 2) { r = ((v >> 8) & 15) * 17; g = ((v >> 4) & 15) * 17; b = (v & 15) * 17; a = ((v >> 12) & 15) * 17; } else { r = ((v >> 11) & 31) * 255 / 31; g = ((v >> 5) & 63) * 255 / 63; b = (v & 31) * 255 / 31; a = 255; } lut[f][v] = (a << 24) | (r << 16) | (g << 8) | b; } }
static unsigned long gfxTexBytes;
static void FreeMips(Tex* t);
int gfxClampU, gfxClampV;
static unsigned long long tDraw, lastPC, tDrawAll; static inline unsigned long long Now(void) { return KeQueryPerformanceCounter(); }
static int gfxDbgFrames = 1;
// Menu entries removed from the game: textures matched by content hash at draw time (the game files are the user's own)
unsigned gfxPauseFrame = 0xFFFFFF00u; int gfxBlockRect[4]; unsigned gfxBlockFrame = 0xFFFFFF00u; unsigned GfxFrames(void);
static Tex* texs; static unsigned texCount, texCap; static unsigned curTex;

// GL-like state fed by the shim in gfx_port.c
bool gfxBlend, gfxDepthTest, gfxScissor;
int gfxVp[4] = { 0, 0, SW, SH };
int gfxScissorRect[4] = { 0, 0, SW, SH }; // x, y(top-down), w, h
float gfxClearColor[4]; float gfxClearDepth = 1.0f;

extern int NvInit(void); extern void NvClear(int, int, float, float, float); extern void NvSetTexture(unsigned, int, int, int, int, uint32_t, const uint8_t*);
extern void NvBind(unsigned); extern void NvPresent(void);
typedef struct { int blend, src, dst, depthTest, depthMask, alphaTest; } NvState; extern void NvDraw(const float*, unsigned, const NvState*);
static int nv, inited;
static void Init(void) {
  if (inited) return;
  inited = 1;
  nv = NvInit();
  if (!nv) {
  colorBuf = (uint32_t*)calloc(SW * SH, 4);
  depthBuf = (uint16_t*)malloc(SW * SH * 2);
  for (int i = 0; i < SW * SH; i++) depthBuf[i] = 0xFFFF;
  }
  texCap = 1024; texs = (Tex*)calloc(texCap, sizeof(Tex)); texCount = 1; // handle 0 = none
}

static unsigned short* hown; static unsigned hownCap;
int GfxOwn(unsigned h, int d) {   // how many surfaces/textures still use this texture handle
  if (!h) return 1;
  if (h >= hownCap) { unsigned nc = h + 4096; hown = (unsigned short*)realloc(hown, nc * sizeof(unsigned short)); memset(hown + hownCap, 0, (nc - hownCap) * sizeof(unsigned short)); hownCap = nc; }
  int v = (int)hown[h] + d; if (v < 0) v = 0; hown[h] = (unsigned short)v; return v;
}
// Free queue grows as needed: leaving a race releases thousands of textures at once and none may be dropped.
static unsigned *fqH, *fqT; static int nfq, fqCap; static unsigned freedN, cancelN, deferN, fqPeak;
// Texture handles are reused once the game and the GPU are done with them, so their number stays bounded however long the game runs.
static unsigned* recH; static unsigned recN, recCap, recUsed; static unsigned char* recFlag; static unsigned recFlagCap;
void GfxQueueFree(unsigned h) {
  if (nfq == fqCap) { int nc = fqCap ? fqCap * 2 : 1024; unsigned* a = (unsigned*)realloc(fqH, nc * sizeof(unsigned)); if (!a) return; fqH = a; a = (unsigned*)realloc(fqT, nc * sizeof(unsigned)); if (!a) return; fqT = a; fqCap = nc; }
  fqH[nfq] = h; fqT[nfq] = frames + 4; nfq++; if ((unsigned)nfq > fqPeak) fqPeak = nfq;
}
static unsigned char* srcLoaded; static unsigned srcLoadedCap;
static void Recycle(unsigned h) {
  if (!h || h >= texCount || texs[h].p16 || texs[h].px) return;
  if (h >= recFlagCap) { unsigned nc = h + 4096; unsigned char* a = (unsigned char*)realloc(recFlag, nc); if (!a) return; memset(a + recFlagCap, 0, nc - recFlagCap); recFlag = a; recFlagCap = nc; }
  if (recFlag[h]) return;
  if (recN == recCap) { unsigned nc = recCap ? recCap * 2 : 1024; unsigned* a = (unsigned*)realloc(recH, nc * sizeof(unsigned)); if (!a) return; recH = a; recCap = nc; }
  memset(&texs[h], 0, sizeof texs[h]); if (h < srcLoadedCap) srcLoaded[h] = 0;
  recH[recN++] = h; recFlag[h] = 1;
}
extern int NvFreeTexture(unsigned); extern void NvTick(void);
static void GfxRunFrees(void) {
  NvTick();
  for (int i = 0; i < nfq; ) {
    unsigned h = fqH[i];
    if (frames < fqT[i]) { i++; continue; }
    int done = 1;
    if (h < recFlagCap && recFlag[h]) { }                               // already recycled (queued twice)
    else if (h < hownCap && hown[h] != 0) { cancelN++; }                // somebody took it again
    else if (h < texCount && (texs[h].p16 || texs[h].px)) { cancelN++; }   // stock-UI textures stay
    else if (nv) { int rc = NvFreeTexture(h); if (rc < 0) { fqT[i] = frames + 4; if (++deferN > 100000) deferN = 100000; done = 0; } else { if (rc > 0) freedN++; if (h < texCount) texs[h].hash = 0; Recycle(h); } }
    if (done) { fqH[i] = fqH[--nfq]; fqT[i] = fqT[nfq]; } else i++;
  }
  if (frames % 600 == 5) { extern void SrefStats(void); SrefStats(); }
  if (frames % 600 == 5) HleLog("texfree: freed %u cancelled %u deferred %u queued %d peakq %u handles %u reused %u spare %u", freedN, cancelN, deferN, nfq, fqPeak, texCount, recUsed, recN);
}
// The game keeps every texture it has drawn in a cache and only empties it when creating a video-memory texture fails with
// "out of video memory". So fail those creations while the GPU copy is over budget; the game then drops its least recently used ones.
int GfxVidMemFull(void) {
  extern unsigned nvTexBytes, nvTexBudget; extern unsigned NvTexSize(unsigned);
  return 0;   // off: the game's cache holds nothing to evict when this matters (the leaked textures are not in it); the swap file handles it
  static unsigned holdUntil, lastPending, noProg, fails; static int failing;
  if (!nv || !nvTexBudget || frames < holdUntil) { failing = 0; return 0; }
  unsigned pending = 0; for (int i = 0; i < nfq; i++) if (!(fqH[i] < hownCap && hown[fqH[i]])) pending += NvTexSize(fqH[i]);
  unsigned used = nvTexBytes > pending ? nvTexBytes - pending : 0;
  if (used <= nvTexBudget) { failing = 0; noProg = 0; return 0; }
  if (failing && pending == lastPending) { if (++noProg >= 8) { holdUntil = frames + 600; failing = 0; noProg = 0; HleLog("vidmem: over budget (%u KB) but nothing left to evict, allowing", used / 1024); return 0; } } else noProg = 0;
  failing = 1; lastPending = pending;
  if (++fails <= 10 || fails % 500 == 0) HleLog("vidmem: full #%u, used %u KB pending free %u KB budget %u KB", fails, used / 1024, pending / 1024, nvTexBudget / 1024);
  return 1;
}
unsigned GfxNewTex(void) {
  Init();
  if (nv && recN) { unsigned h = recH[--recN]; recFlag[h] = 0; recUsed++;
    for (int i = 0; i < nfq; ) { if (fqH[i] == h) { fqH[i] = fqH[--nfq]; fqT[i] = fqT[nfq]; } else i++; }   // stale queue entries must not free the new owner
    return h; }
  if (texCount == texCap) { texCap *= 2; texs = (Tex*)realloc(texs, texCap * sizeof(Tex)); memset(texs + texCount, 0, (texCap - texCount) * sizeof(Tex)); }
  return texCount++;
}
void GfxBindTex(unsigned h) { curTex = h < texCount ? h : 0; if (nv) NvBind(curTex); }

unsigned GfxFrames(void) { return frames; }
extern unsigned gfxPaintSerial;
void GfxPresent(void) { gfxPaintSerial++;
  GfxRunFrees();
  { static unsigned lastMem; if (frames - lastMem >= 180 || frames < lastMem) { lastMem = frames; MM_STATISTICS ms; ms.Length = sizeof ms; if (MmQueryStatistics(&ms) >= 0) { extern unsigned nvBig565, nvBigAlpha, nvSmall; HleLog("mem: tex big565 %u KB bigalpha/32 %u KB small %u KB", nvBig565 / 1024, nvBigAlpha / 1024, nvSmall / 1024); } HleLog("mem: frame %u avail %u KB committed %u KB cache %u pool %u stack %u image %u (pages)", frames, ms.AvailablePages * 4, ms.VirtualMemoryBytesCommitted / 1024, ms.CachePagesCommitted, ms.PoolPagesCommitted, ms.StackPagesCommitted, ms.ImagePagesCommitted); } }
  Init();
  static unsigned long long lastPres, freq, slow20, slow33, maxdt, sumdt, sumwait, nwait;
  if (!freq) { freq = KeQueryPerformanceFrequency(); if (!freq) freq = 733333333ull; lastPres = Now(); }
  { unsigned long long n0 = Now(), dt = (n0 - lastPres) * 1000000ull / freq; // microseconds since the previous present
    if (dt > 20000) slow20++; if (dt > 33400) slow33++; if (dt > maxdt) maxdt = dt;
    // present on a vertical blank, always: 60 Hz while the frames fit (work < ~15 ms), a steady 30 Hz when they do not (an even
    // 33 ms cadence reads smoother than 45-58 fps with random late frames). The copy follows the blank, ahead of the beam.
    static unsigned long long ema = 8000; static int half;
    sumdt += dt; ema = (ema * 7 + dt) / 8;
    if (!half && ema > 15200) half = 1; else if (half && ema < 11500) half = 0;
    if (!nv) { unsigned long long target = half ? 33333 : 16667, t0 = Now(); int n = 0;
      do { XVideoWaitForVBlank(); n++; } while (n < 3 && (Now() - lastPres) * 1000000ull / freq < target - 4500);
      nwait++; sumwait += (Now() - t0) * 1000000ull / freq; } }
  { extern void GfxMenuBadge(void); GfxMenuBadge(); extern void CheatApply(void); extern void CheatDraw(uint32_t*, int, int, unsigned); CheatApply(); CheatDraw(nv ? NULL : colorBuf, SW, SH, frames); }
  { extern void PadBanner(void); PadBanner(); }
  if (nv) NvPresent(); else {
  unsigned char* fb = XVideoGetFB();
  if (fb) memcpy(fb, colorBuf, SW * SH * 4);
  }
  static unsigned long long prevFlip, winUs, peakUs;
  static unsigned over20, over33, samples;
  if (!prevFlip) prevFlip=lastPres;
  lastPres = Now();
  if (prevFlip) {
    unsigned long long delta = (lastPres - prevFlip) * 1000000ull / freq;
    winUs += delta; if (delta > peakUs) peakUs = delta;
    over20 += delta > 20000; over33 += delta > 33000;
    if (++samples == 180) {
      unsigned fps100 = winUs ? (unsigned)(18000000000ull / winUs) : 0;
      HleLog("frame180: end %u fps %u.%02u avg_us %u worst_us %u over20 %u over33 %u",
        frames+1, fps100/100, fps100%100, (unsigned)(winUs/180), (unsigned)peakUs, over20, over33);
      winUs = peakUs = samples = over20 = over33 = 0;
    }
  }
  prevFlip = lastPres;
  frames++; z3dDraws = 0;
  if (!(frames % 180)) { extern void ProfReport(unsigned long long); ProfReport(tDrawAll); }
  if ((frames % 60) == 0) { HleLog("pace: slow>20ms %u slow>33ms %u max %u us avgwork %u us waits %u avgwait %u us", (unsigned)slow20, (unsigned)slow33, (unsigned)maxdt, (unsigned)(sumdt / 60), (unsigned)nwait, (unsigned)(nwait ? sumwait / nwait : 0)); slow20 = slow33 = maxdt = sumdt = sumwait = nwait = 0; }
  if ((frames % 60) == 0) { static DWORD last; DWORD now = GetTickCount(); MM_STATISTICS ms; ms.Length = sizeof ms; MmQueryStatistics(&ms); extern unsigned long gfxAudioBytes, gfxHeapBytes, gfxHeapCalls; { unsigned long long pc = Now(); { extern unsigned gfxMixPeak, gfxMixCb, gfxMixVoices; HleLog("audio: cb %u peak %u voices %u", gfxMixCb, gfxMixPeak, gfxMixVoices); gfxMixPeak = 0; } HleLog("gfx: raster %u%% of wall", (unsigned)(tDraw * 100 / (pc - lastPC + 1))); lastPC = pc; tDraw = 0; } HleLog("gfx: %u frames, %u ms/60f, %u draws, %u tris, free %u/%u KB, tex %u KB, audio %u KB, heapalloc %u KB (%u)", frames, (unsigned)(now - last), draws, tris, (unsigned)(ms.AvailablePages * 4), (unsigned)(ms.TotalPhysicalPages * 4), (unsigned)(gfxTexBytes / 1024), (unsigned)(gfxAudioBytes / 1024), (unsigned)(gfxHeapBytes / 1024), (unsigned)gfxHeapCalls); last = now; }
}

void GfxClear(bool color, bool depth) {
  Init();
  if (nv) { if (color) gfxPaintSerial++; NvClear(color, depth, gfxClearColor[0], gfxClearColor[1], gfxClearColor[2]); return; }
  int x0 = 0, y0 = 0, x1 = SW, y1 = SH;
  if (gfxScissor) {
    x0 = gfxScissorRect[0]; y0 = gfxScissorRect[1]; x1 = x0 + gfxScissorRect[2]; y1 = y0 + gfxScissorRect[3];
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > SW) x1 = SW; if (y1 > SH) y1 = SH;
  }
  uint32_t c = 0xFF000000u | ((uint32_t)(gfxClearColor[0] * 255.0f + 0.5f) << 16) | ((uint32_t)(gfxClearColor[1] * 255.0f + 0.5f) << 8) | (uint32_t)(gfxClearColor[2] * 255.0f + 0.5f);
  uint16_t z = (uint16_t)(gfxClearDepth * 65535.0f);
  for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { if (color) colorBuf[y * SW + x] = c; if (depth) depthBuf[y * SW + x] = z; }
}

void GfxReadDepth(unsigned w, unsigned h, uint16_t* out) { // GL order: bottom row first
  Init();
  if (nv) { extern void NvReadDepth(unsigned,unsigned,uint16_t*); NvReadDepth(w,h,out); return; }
  for (unsigned r = 0; r < h; r++) { unsigned sy = SH - 1 - r; if (sy >= SH) continue; for (unsigned x = 0; x < w && x < SW; x++) out[r * w + x] = depthBuf[sy * SW + x]; }
}

void GfxUploadTexture(void* descp, unsigned handle) {
  typedef struct { uint32_t dwSize, dwFlags, dwHeight, dwWidth, lPitch, dwDepth, dwMip, dwAlphaBitDepth, dwReserved, lpSurface; } Head;
  // Real descriptor layout is parsed by the caller through this accessor to avoid duplicating the DDSURFACEDESC2 type.
  (void)descp; (void)handle;
}

void GfxNoteLoad(unsigned src) { if (src >= srcLoadedCap) { unsigned nc = src + 4096; srcLoaded = (unsigned char*)realloc(srcLoaded, nc); memset(srcLoaded + srcLoadedCap, 0, nc - srcLoadedCap); srcLoadedCap = nc; } srcLoaded[src] = 1; }
void GfxSetTexture(unsigned handle, int w, int h, int pitch, int bpp, uint32_t amask, const uint8_t* src) {
  Init();
  { static int nrw; if (handle < srcLoadedCap && srcLoaded[handle] && nrw < 80) { nrw++; HleLog("REWRITE of Load-source h=%u %dx%d frame %u", handle, w, h, frames); } }
  if (nv) NvSetTexture(handle, w, h, pitch, bpp, amask, src);   // the CPU copy below is kept only for the stock-UI textures (matched by hash)
  if (handle == 0 || handle >= texCount || !src || w <= 0 || h <= 0 || w > 1024 || h > 1024) return;
  if (nv) { // hash straight from the source (same bytes as the software copy would have), keep a CPU copy only for the stock-UI textures
    size_t bytes = (size_t)w * h * (bpp == 32 ? 4 : 2), rowb = (size_t)w * (bpp == 32 ? 4 : 2); uint32_t hh = 2166136261u;
    for (size_t i = 0; i < bytes; i += 7) hh = (hh ^ src[(i / rowb) * (size_t)pitch + i % rowb]) * 16777619u;
    hh ^= (uint32_t)(w * 4099 + h); texs[handle].hash = hh;
    if (!(hh == 0x81223f1au || hh == 0x03cd539au || hh == 0x007b5526u || hh == 0x912a38b8u || hh == 0x672f5d30u || hh == 0xa0d27072u)) return;
  }
  Tex* t = &texs[handle];
  FreeMips(t);
  { static int seen[64]; static int ns; int key = bpp * 100000 + (int)(amask & 0xFFFF); int k; for (k = 0; k < ns; k++) if (seen[k] == key) break; if (k == ns && ns < 64) { seen[ns++] = key; HleLog("texfmt bpp=%d amask=%x %dx%d", bpp, (unsigned)amask, w, h); } }
  int fmt = bpp == 32 ? 3 : amask == 0x8000 ? 1 : amask == 0xF000 ? 2 : 0;
  size_t need = (size_t)w * h * (fmt == 3 ? 4 : 2);
  if (t->w != w || t->h != h || t->fmt != fmt || (!t->px && !t->p16)) {
    if (t->px || t->p16) gfxTexBytes -= (size_t)t->w * t->h * (t->fmt == 3 ? 4 : 2);
    free(t->px); free(t->p16); t->px = NULL; t->p16 = NULL;
    if (fmt == 3) t->px = (uint32_t*)malloc(need); else { t->p16 = (uint16_t*)malloc(need); if (!lut[fmt]) BuildLut(fmt); }
    gfxTexBytes += need; t->w = w; t->h = h; t->fmt = fmt; t->mask = ((w & (w - 1)) == 0 && (h & (h - 1)) == 0);
  }
  if (!t->px && !t->p16) { HleLog("gfx: texture alloc failed %dx%d", w, h); t->w = 0; return; }
  for (int y = 0; y < h; y++) {
    const uint8_t* row = src + (size_t)y * pitch;
    if (fmt == 3) memcpy(t->px + (size_t)y * w, row, (size_t)w * 4); else memcpy(t->p16 + (size_t)y * w, row, (size_t)w * 2);
  }
  { uint32_t hh = 2166136261u; const uint8_t* bp = (const uint8_t*)(fmt == 3 ? (void*)t->px : (void*)t->p16); for (size_t i = 0; i < need; i += 7) hh = (hh ^ bp[i]) * 16777619u; t->hash = hh ^ (uint32_t)(w * 4099 + h); }
}

extern int NvGetTexture(unsigned, uint8_t*, int, int, int, int);
int GfxGetTexture(unsigned handle, uint8_t* dst, int pitch, int w, int h, int bpp) {
  if (nv) return NvGetTexture(handle, dst, pitch, w, h, bpp);
  if (handle == 0 || handle >= texCount) return 0;
  Tex* t = &texs[handle];
  if (t->w != w || t->h != h) return 0;
  if (bpp == 32 && t->fmt == 3 && t->px) { for (int y = 0; y < h; y++) memcpy(dst + (size_t)y * pitch, t->px + (size_t)y * w, (size_t)w * 4); return 1; }
  if (bpp == 16 && t->fmt != 3 && t->p16) { for (int y = 0; y < h; y++) memcpy(dst + (size_t)y * pitch, t->p16 + (size_t)y * w, (size_t)w * 2); return 1; }
  return 0;
}

static void FreeMips(Tex* t) { for (int i = 0; i < t->nmip; i++) { if (t->mip[i]) { gfxTexBytes -= (size_t)(t->w >> (i + 1)) * (t->h >> (i + 1)) * 2; free(t->mip[i]); t->mip[i] = NULL; } } t->nmip = 0; t->mipTried = 0; }
static uint16_t EncPix(int f, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
  if (f == 1) return (uint16_t)(((a >> 7) << 15) | ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
  if (f == 2) return (uint16_t)(((a >> 4) << 12) | ((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4));
  return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
static void BuildMips(Tex* t) {
  if (t->mipTried) return; t->mipTried = 1;
  if (t->fmt == 3 || !t->p16 || !t->mask || t->w < 16 || t->h < 16 || !lut[t->fmt]) return;
  const uint16_t* prev = t->p16; int pw = t->w, ph = t->h;
  for (int L = 1; L <= 4; L++) {
    int w = pw >> 1, h = ph >> 1; if (w < 4 || h < 4) break;
    uint16_t* m = (uint16_t*)malloc((size_t)w * h * 2); if (!m) break;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
      uint32_t c0 = lut[t->fmt][prev[(2 * y) * pw + 2 * x]], c1 = lut[t->fmt][prev[(2 * y) * pw + 2 * x + 1]], c2 = lut[t->fmt][prev[(2 * y + 1) * pw + 2 * x]], c3 = lut[t->fmt][prev[(2 * y + 1) * pw + 2 * x + 1]];
      uint32_t a = ((c0 >> 24) + (c1 >> 24) + (c2 >> 24) + (c3 >> 24)) >> 2, rr = (((c0 >> 16) & 255) + ((c1 >> 16) & 255) + ((c2 >> 16) & 255) + ((c3 >> 16) & 255)) >> 2;
      uint32_t g = (((c0 >> 8) & 255) + ((c1 >> 8) & 255) + ((c2 >> 8) & 255) + ((c3 >> 8) & 255)) >> 2, b = ((c0 & 255) + (c1 & 255) + (c2 & 255) + (c3 & 255)) >> 2;
      m[y * w + x] = EncPix(t->fmt, rr, g, b, a);
    }
    t->mip[L - 1] = m; t->nmip = L; gfxTexBytes += (size_t)w * h * 2; prev = m; pw = w; ph = h;
  }
}
typedef struct { float x, y, z, rw, u, v; float r, g, b, a; } V;

static inline uint32_t Sample(const Tex* t, float u, float v) {
  int x = (int)floorf(u * t->w), y = (int)floorf(v * t->h);
  if (t->mask) { x &= t->w - 1; y &= t->h - 1; } else { x %= t->w; if (x < 0) x += t->w; y %= t->h; if (y < 0) y += t->h; }
  return t->fmt == 3 ? t->px[y * t->w + x] : lut[t->fmt][t->p16[y * t->w + x]];
}

#define AI __attribute__((always_inline)) static inline
typedef struct { const uint16_t* mip[5]; int nmip; int cu, cv, fmt, mask, w, h; const uint32_t* px; const uint16_t* p16; const uint32_t* lut; } TexV;
AI uint32_t Fetch(const TexV* t, int x, int y) { int i = y * t->w + x; return t->fmt == 3 ? t->px[i] : t->lut[t->p16[i]]; }
#define D255(x) ((((x) + 128) + (((x) + 128) >> 8)) >> 8)
AI int Clamp255(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
// one horizontal span; T=textured, BL=blend, ZT=depth test (compile-time constants after inlining)
AI void Span(const int T, const int BL, const int ZT, uint32_t* cp, uint16_t* dp, int n, int zf, int dzf,
             int cr, int dcr, int cg, int dcg, int cb, int dcb, int ca, int dca,
             float Q, float dQ, float U, float dU, float V, float dV, float dQy, float dUy, float dVy, const TexV* tx, int texBlend4, int aTest, int zWrite) {
  int tw = T ? tx->w : 1, th = T ? tx->h : 1, tmask = T ? tx->mask : 0;
  const int BLK = 16;
  int done = 0;
  while (done < n) {
    int len = n - done < BLK ? n - done : BLK;
    int tu = 0, tv = 0, du = 0, dv = 0, lvl = 0;
    if (T) {
      float q0 = Q, q1 = Q + dQ * len;
      float i0 = q0 != 0 ? 1.0f / q0 : 0, i1 = q1 != 0 ? 1.0f / q1 : 0;
      float u0 = (U) * i0 * tw, v0 = (V) * i0 * th, u1 = (U + dU * len) * i1 * tw, v1 = (V + dV * len) * i1 * th;
      float fu = tx->cu ? 0.0f : floorf(u0 / tw) * tw, fv = tx->cv ? 0.0f : floorf(v0 / th) * th; u0 -= fu; u1 -= fu; v0 -= fv; v1 -= fv;
      if (u1 > 30000 || u1 < -30000) u1 = u0; if (v1 > 30000 || v1 < -30000) v1 = v0;
      tu = (int)(u0 * 65536.0f); tv = (int)(v0 * 65536.0f);
      du = (int)((u1 - u0) * (65536.0f / len)); dv = (int)((v1 - v0) * (65536.0f / len));
      if (tx->nmip) { float m = fmaxf(fabsf(du), fabsf(dv)) * (1.0f / 65536.0f); if (i0 != 0) { float un = U * i0, vn = V * i0; float gy = fabsf((dUy - un * dQy) * i0 * tw), gx = fabsf((dVy - vn * dQy) * i0 * th); m = fmaxf(m, fmaxf(gy, gx)); }
        while (m >= 1.4f && lvl < tx->nmip) { m *= 0.5f; lvl++; } }
      Q += dQ * len; U += dU * len; V += dV * len;
    }
    const TexV* ts = tx; TexV tl; int tws = tw, ths = th;
    if (T && lvl > 0) { tl = *tx; tl.w = tw >> lvl; tl.h = th >> lvl; tl.p16 = tx->mip[lvl - 1]; ts = &tl; tu >>= lvl; tv >>= lvl; du >>= lvl; dv >>= lvl; tws = tl.w; ths = tl.h; }
    const int bil = T && tmask && (abs(du) + abs(dv) < 45000);
    for (int k = 0; k < len; k++, cp++, dp++) {
      int z = zf >> 8; z = z < 0 ? 0 : z > 65535 ? 65535 : z; zf += dzf;
      int r = cr >> 16, g = cg >> 16, b = cb >> 16, a = ca >> 16;
      cr += dcr; cg += dcg; cb += dcb; ca += dca;
      if (ZT && (uint16_t)z > *dp) { if (T) { tu += du; tv += dv; } continue; }
      if (T) {
        int x, y;
        if (ts->cu | ts->cv) { x = tu >> 16; y = tv >> 16; if (ts->cu) x = x < 0 ? 0 : x >= tws ? tws - 1 : x; else { x %= tws; if (x < 0) x += tws; } if (ts->cv) y = y < 0 ? 0 : y >= ths ? ths - 1 : y; else { y %= ths; if (y < 0) y += ths; } }
        else if (tmask) { x = (tu >> 16) & (tws - 1); y = (tv >> 16) & (ths - 1); }
        else { x = (tu >> 16) % tws; if (x < 0) x += tws; y = (tv >> 16) % ths; if (y < 0) y += ths; }
        tu += du; tv += dv;
        uint32_t t;
        if (bil) {
          int uu = tu - du - 32768, vv = tv - dv - 32768;
          int x0 = uu >> 16, y0 = vv >> 16, x1 = x0 + 1, y1 = y0 + 1;
          if (ts->cu) { x0 = x0 < 0 ? 0 : x0 >= tws ? tws - 1 : x0; x1 = x1 < 0 ? 0 : x1 >= tws ? tws - 1 : x1; } else { x0 &= tws - 1; x1 &= tws - 1; }
          if (ts->cv) { y0 = y0 < 0 ? 0 : y0 >= ths ? ths - 1 : y0; y1 = y1 < 0 ? 0 : y1 >= ths ? ths - 1 : y1; } else { y0 &= ths - 1; y1 &= ths - 1; }
          int fx = (uu >> 8) & 255, fy = (vv >> 8) & 255;
          uint32_t c00 = Fetch(ts, x0, y0), c10 = Fetch(ts, x1, y0), c01 = Fetch(ts, x0, y1), c11 = Fetch(ts, x1, y1);
#define LRP(A,B,F) ((((((A) & 0xFF00FFu) * (256 - (F)) + ((B) & 0xFF00FFu) * (F)) >> 8) & 0xFF00FFu) | (((((A) >> 8) & 0xFF00FFu) * (256 - (F)) + (((B) >> 8) & 0xFF00FFu) * (F)) & 0xFF00FF00u))
          uint32_t top = LRP(c00, c10, fx), bot = LRP(c01, c11, fx);
          t = LRP(top, bot, fy);
        } else t = Fetch(ts, x, y);
        int ta = t >> 24;
        { int xr = Clamp255(r) * ((t >> 16) & 255), xg = Clamp255(g) * ((t >> 8) & 255), xb = Clamp255(b) * (t & 255); r = D255(xr); g = D255(xg); b = D255(xb); }
        if (texBlend4) { int xa = Clamp255(a) * ta; a = D255(xa); } else a = ta;
      } else { r = Clamp255(r); g = Clamp255(g); b = Clamp255(b); a = Clamp255(a); }
      if (aTest && a <= 0) continue;
      if (BL && a < 255) {
        uint32_t d = *cp; int ia = 255 - a;
        { int xr = r * a + ((d >> 16) & 255) * ia, xg = g * a + ((d >> 8) & 255) * ia, xb = b * a + (d & 255) * ia; r = D255(xr); g = D255(xg); b = D255(xb); }
      }
      *cp = 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
      if (zWrite) *dp = (uint16_t)z;
    }
    done += len;
  }
}

static void Tri(const V* a, const V* b, const V* c) {
  float minx = fminf(a->x, fminf(b->x, c->x)), maxx = fmaxf(a->x, fmaxf(b->x, c->x));
  float miny = fminf(a->y, fminf(b->y, c->y)), maxy = fmaxf(a->y, fmaxf(b->y, c->y));
  int x0 = (int)floorf(minx), x1 = (int)ceilf(maxx), y0 = (int)floorf(miny), y1 = (int)ceilf(maxy);
  if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > SW) x1 = SW; if (y1 > SH) y1 = SH;
  float area = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
  if (area == 0.0f || x0 >= x1 || y0 >= y1) return;
  float inv = 1.0f / area; if (!(fabsf(inv) < 1e6f)) return;
  const Tex* tex = (curTex && (texs[curTex].px || texs[curTex].p16) && texs[curTex].w) ? &texs[curTex] : NULL;
  tris++;
  // planar (screen-affine) setup: weights at pixel (x0,y0) centre and per-pixel / per-row steps
  float bx = x0 + 0.5f, by = y0 + 0.5f;
#define W0AT(PX,PY) (((b->x - (PX)) * (c->y - (PY)) - (b->y - (PY)) * (c->x - (PX))) * inv)
#define W1AT(PX,PY) (((c->x - (PX)) * (a->y - (PY)) - (c->y - (PY)) * (a->x - (PX))) * inv)
  float w0o = W0AT(bx, by), w1o = W1AT(bx, by);
  float d0x = W0AT(bx + 1, by) - w0o, d1x = W1AT(bx + 1, by) - w1o;
  float d0y = W0AT(bx, by + 1) - w0o, d1y = W1AT(bx, by + 1) - w1o;
  float d2x = -d0x - d1x, d2y = -d0y - d1y, w2o = 1.0f - w0o - w1o;
  // attribute planes P = Pa*w0 + Pb*w1 + Pc*w2 ; perspective ones use rw-weighted values
  float qa = a->rw, qb = b->rw, qc = c->rw;
  float ua = a->u * qa, ub = b->u * qb, uc = c->u * qc, va = a->v * qa, vb = b->v * qb, vc = c->v * qc;
#define PL(A,B,C,W0,W1,W2) ((A)*(W0) + (B)*(W1) + (C)*(W2))
  int tw = tex ? tex->w : 0, th = tex ? tex->h : 0;
  if (tex) { float cr = (b->u - a->u) * (c->v - a->v) - (b->v - a->v) * (c->u - a->u); if (fabsf(cr) * tex->w * tex->h > 1.5f * fabsf(area)) BuildMips((Tex*)tex); }
  TexV tv = {0}; if (tex) { tv.nmip = tex->nmip; for (int i = 0; i < tex->nmip; i++) tv.mip[i] = tex->mip[i]; tv.cu = gfxClampU; tv.cv = gfxClampV; tv.fmt = tex->fmt; tv.mask = tex->mask; tv.w = tex->w; tv.h = tex->h; tv.px = tex->px; tv.p16 = tex->p16; tv.lut = tex->fmt == 3 ? NULL : lut[tex->fmt]; }
  const bool useBlend = gfxBlend, useZ = gfxDepthTest;
  for (int y = y0; y < y1; y++) {
    float r0 = w0o + d0y * (y - y0), r1 = w1o + d1y * (y - y0), r2 = w2o + d2y * (y - y0);
    // span where all three weights are >= 0
    float lo = 0.0f, hi = (float)(x1 - x0 - 1); bool ok = true;
    const float rr[3] = { r0, r1, r2 }, dd[3] = { d0x, d1x, d2x };
    for (int k = 0; k < 3; k++) {
      float W = rr[k] + 1e-5f, D = dd[k];
      if (D > 1e-9f) { float t = -W / D; if (t > lo) lo = t; }
      else if (D < -1e-9f) { float t = -W / D; if (t < hi) hi = t; }
      else if (W < 0) { ok = false; break; }
    }
    if (!ok || !(lo <= hi)) continue;
    int xa = (int)ceilf(lo), xb = (int)floorf(hi);
    if (xa < 0) xa = 0; if (xb > x1 - x0 - 1) xb = x1 - x0 - 1;
    if (xa > xb) continue;
    float t0 = (float)xa;
    float e0 = r0 + d0x * t0, e1 = r1 + d1x * t0, e2 = r2 + d2x * t0;
    float Z = PL(a->z, b->z, c->z, e0, e1, e2), dZ = PL(a->z, b->z, c->z, d0x, d1x, d2x);
    float Q = PL(qa, qb, qc, e0, e1, e2), dQ = PL(qa, qb, qc, d0x, d1x, d2x);
    float U = PL(ua, ub, uc, e0, e1, e2), dU = PL(ua, ub, uc, d0x, d1x, d2x);
    float V = PL(va, vb, vc, e0, e1, e2), dV = PL(va, vb, vc, d0x, d1x, d2x);
    float dQy = PL(qa, qb, qc, d0y, d1y, d2y), dUy = PL(ua, ub, uc, d0y, d1y, d2y), dVy = PL(va, vb, vc, d0y, d1y, d2y);
    float R = PL(a->r, b->r, c->r, e0, e1, e2), dR = PL(a->r, b->r, c->r, d0x, d1x, d2x);
    float G = PL(a->g, b->g, c->g, e0, e1, e2), dG = PL(a->g, b->g, c->g, d0x, d1x, d2x);
    float B = PL(a->b, b->b, c->b, e0, e1, e2), dB = PL(a->b, b->b, c->b, d0x, d1x, d2x);
    float A = PL(a->a, b->a, c->a, e0, e1, e2), dA = PL(a->a, b->a, c->a, d0x, d1x, d2x);
    uint32_t* cp = colorBuf + y * SW + x0 + xa; uint16_t* dp = depthBuf + y * SW + x0 + xa;
    int n = xb - xa + 1;
    int zf = (int)(Z * 16777215.0f), dzf = (int)(dZ * 16777215.0f);
    const float S = 255.0f * 65536.0f;
    int cr = (int)(R * S), cg = (int)(G * S), cb = (int)(B * S), ca = (int)(A * S);
    int dcr = (int)(dR * S), dcg = (int)(dG * S), dcb = (int)(dB * S), dca = (int)(dA * S);
    int t4 = tex0Blend == 4, at = alphaTest ? 1 : 0, zw = depthMask ? 1 : 0;
#define SP(T,BL,ZT) Span(T, BL, ZT, cp, dp, n, zf, dzf, cr, dcr, cg, dcg, cb, dcb, ca, dca, Q, dQ, U, dU, V, dV, dQy, dUy, dVy, &tv, t4, at, zw)
    if (tex) { if (useBlend) { if (useZ) SP(1,1,1); else SP(1,1,0); } else { if (useZ) SP(1,0,1); else SP(1,0,0); } }
    else { if (useBlend) { if (useZ) SP(0,1,1); else SP(0,1,0); } else { if (useZ) SP(0,0,1); else SP(0,0,0); } }
  }
  (void)tw; (void)th;
}

void GfxDimScreen(void) { // GPU path: the cheat panel's dimmed backdrop
  if (!nv) return;
  float q[6 * 10]; static const float xs[6] = { 0, 640, 640, 0, 640, 0 }, ys[6] = { 0, 0, 480, 0, 480, 480 };
  for (int i = 0; i < 6; i++) { float* d = q + i * 10; d[0] = xs[i]; d[1] = ys[i]; d[2] = 0.0f; d[3] = 1.0f; d[4] = d[5] = 0; d[6] = d[7] = d[8] = 0; d[9] = 0.88f; }
  NvState st = { 1, 0x0302, 0x0303, 0, 0, 0 }; // SRCALPHA, INVSRCALPHA
  NvBind(0); NvDraw(q, 6, &st);
}

// Title badge: a green "X" after the RACER logo ("Episode I Racer X"), drawn by the loader as plain coloured quads. GPU path only.
static void BadgeBar(float ax, float ay, float bx, float by, float w, float r, float g, float b, float a) {
  float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy); if (l < 1e-3f) return;
  float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f;
  float px[4] = { ax + nx, bx + nx, bx - nx, ax - nx }, py[4] = { ay + ny, by + ny, by - ny, ay - ny };
  static const int ord[6] = { 0, 1, 2, 0, 2, 3 }; float q[6 * 10];
  for (int i = 0; i < 6; i++) { float* d = q + i * 10; d[0] = px[ord[i]]; d[1] = py[ord[i]]; d[2] = 0.0f; d[3] = 1.0f; d[4] = d[5] = 0; d[6] = r; d[7] = g; d[8] = b; d[9] = a; }
  NvState st = { 1, 0x0302, 0x0303, 0, 0, 0 }; NvBind(0); NvDraw(q, 6, &st);
}
// One tapered, slightly curved blade of the X: a strip of quads from the centre out to a sharp tip.
static void BadgeBlade(float cx, float cy, float ang, float len, float w0, float bend, float pad, float r0, float g0, float b0, float r1, float g1, float b1, float a) {
  enum { N = 10 }; float q[N * 6 * 10]; int nq = 0; float dx = cosf(ang), dy = sinf(ang), nx = -dy, ny = dx;
  float px[N + 1][2], py[N + 1][2];
  for (int k = 0; k <= N; k++) {
    float t = (float)k / N, hw = (w0 + pad) * powf(1.0f - t, 0.75f) + (k == N ? 0.0f : 0.0f);
    float bx = cx + dx * len * t + nx * bend * sinf(3.14159f * t), by = cy + dy * len * t + ny * bend * sinf(3.14159f * t);
    px[k][0] = bx + nx * hw; py[k][0] = by + ny * hw; px[k][1] = bx - nx * hw; py[k][1] = by - ny * hw;
  }
  for (int k = 0; k < N; k++) {
    float t0 = (float)k / N, t1 = (float)(k + 1) / N;
    const float vx[6] = { px[k][0], px[k + 1][0], px[k + 1][1], px[k][0], px[k + 1][1], px[k][1] };
    const float vy[6] = { py[k][0], py[k + 1][0], py[k + 1][1], py[k][0], py[k + 1][1], py[k][1] };
    const float tt[6] = { t0, t1, t1, t0, t1, t0 };
    for (int i = 0; i < 6; i++) { float* d = q + nq++ * 10; float t = tt[i]; d[0] = vx[i]; d[1] = vy[i]; d[2] = 0.0f; d[3] = 1.0f; d[4] = d[5] = 0; d[6] = r0 + (r1 - r0) * t; d[7] = g0 + (g1 - g0) * t; d[8] = b0 + (b1 - b0) * t; d[9] = a; }
  }
  NvState st = { 1, 0x0302, 0x0303, 0, 0, 0 }; NvBind(0); NvDraw(q, (unsigned)nq, &st);
}
// Constant-width stroke with a colour gradient along its length (top to bottom): used to build an "X" in the menu font's look.
static void BadgeStroke(float ax, float ay, float bx, float by, float w, float r0, float g0, float b0, float r1, float g1, float b1, float a) {
  float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy); if (l < 1e-3f) return;
  float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f, ex = dx / l * w * 0.28f, ey = dy / l * w * 0.28f;   // ends cut slightly long so the tips are squared like the font's
  float xs[4] = { ax - ex + nx, bx + ex + nx, bx + ex - nx, ax - ex - nx }, ys[4] = { ay - ey + ny, by + ey + ny, by + ey - ny, ay - ey - ny };
  float cr[4] = { r0, r1, r1, r0 }, cg[4] = { g0, g1, g1, g0 }, cb[4] = { b0, b1, b1, b0 }; static const int ord[6] = { 0, 1, 2, 0, 2, 3 }; float q[6 * 10];
  for (int i = 0; i < 6; i++) { float* d = q + i * 10; int k = ord[i]; d[0] = xs[k]; d[1] = ys[k]; d[2] = 0.0f; d[3] = 1.0f; d[4] = d[5] = 0; d[6] = cr[k]; d[7] = cg[k]; d[8] = cb[k]; d[9] = a; }
  NvState st = { 1, 0x0302, 0x0303, 0, 0, 0 }; NvBind(0); NvDraw(q, 6, &st);
}
static void BadgeX(float xl, float yt, float w, float h) {   // italic "X" in the menu font's colours: soft drop shadow, then a light-cyan to deep-cyan gradient
  const float sh = 3.2f, sw = 5.2f, yb = yt + h, xr = xl + w;
  BadgeStroke(xl + sh + 1.0f, yt + 1.0f, xr + 1.0f, yb + 1.0f, sw, 0.00f, 0.05f, 0.12f, 0.00f, 0.05f, 0.12f, 0.75f);
  BadgeStroke(xr + sh + 1.0f, yt + 1.0f, xl + 1.0f, yb + 1.0f, sw, 0.00f, 0.05f, 0.12f, 0.00f, 0.05f, 0.12f, 0.75f);
  BadgeStroke(xl + sh, yt, xr, yb, sw, 0.72f, 0.99f, 1.00f, 0.28f, 0.82f, 0.96f, 1.0f);
  BadgeStroke(xr + sh, yt, xl, yb, sw, 0.72f, 0.99f, 1.00f, 0.28f, 0.82f, 0.96f, 1.0f);
}
void GfxMenuBadge(void) {   // "XBOX EDITION" under the logo: X, "BO" (game font), X, "EDITION" (game font)
  extern unsigned gfxMenuFrame; if (!nv || frames - gfxMenuFrame > 1) return;
}
#define MAX_VERTS 8192
static V vbuf[MAX_VERTS];

// QUIT GAME is the fourth pause-menu entry; it means nothing on a console, so its text triangles (font atlas, row y 198..232) are dropped.
// a triangle of the BACK or OK button: wholly inside its corner and no bigger than the button (background tiles are larger)
static int ButtonSized(const V* a, const V* b, const V* c) {
  float x0 = fminf(a->x, fminf(b->x, c->x)), x1 = fmaxf(a->x, fmaxf(b->x, c->x)), y0 = fminf(a->y, fminf(b->y, c->y)), y1 = fmaxf(a->y, fmaxf(b->y, c->y));
  if (x1 - x0 > 135.0f || y1 - y0 > 100.0f) return 0;
  return (x1 <= 200.0f && y0 >= 375.0f) || (x0 >= 505.0f && y0 >= 365.0f);
}
static int PauseHide(const V* vb, const uint16_t* ix, unsigned i0, unsigned i1, unsigned i2, int fontTex) {
  extern unsigned gfxPauseFrame, gfxBackFrame, gfxMenuFrame;
  const V *a = ix ? &vb[ix[i0]] : &vb[i0], *b = ix ? &vb[ix[i1]] : &vb[i1], *c = ix ? &vb[ix[i2]] : &vb[i2];
  float cx = (a->x + b->x + c->x) / 3.0f, cy = (a->y + b->y + c->y) / 3.0f;
  // pre-race menus: the on-screen BACK and OK buttons (2D art and labels) are replaced by the pad's B and A
  if (frames - gfxBackFrame <= 1 && frames - gfxMenuFrame > 2 && a->rw > 0.09f && a->rw < 0.11f && ButtonSized(a, b, c)) return 1;
  if (!fontTex || frames != gfxPauseFrame) return 0;   // only overlay draws issued after this frame's panel
  return cx >= 195 && cx <= 445 && cy >= 198 && cy <= 232;
}
static void GfxDrawBody(unsigned primType, unsigned vertexFormat, uint32_t verts, unsigned vcount, uint32_t indices, unsigned icount) {
  Init();
  if (vcount > MAX_VERTS || !verts || primType < 4) return; // points/lines not used by the game's 3D path
  unsigned texN = (vertexFormat & 0xF00) >> 8;
  unsigned stride = 24 + texN * 8;
  const uint8_t* p = (const uint8_t*)(uintptr_t)verts;
  for (unsigned i = 0; i < vcount; i++, p += stride) {
    const float* f = (const float*)p; V* o = &vbuf[i];
    float nx = f[0] * clipScale[0] + clipOffset[0], ny = f[1] * clipScale[1] + clipOffset[1], nz = f[2] * clipScale[2] + clipOffset[2];
    o->x = (nx + 1.0f) * 0.5f * gfxVp[2] + gfxVp[0];
    o->y = (ny + 1.0f) * 0.5f * gfxVp[3] + gfxVp[1];
    o->z = clipScale[2] == 2.0f && clipOffset[2] == -1.0f ? f[2] : (nz + 1.0f) * 0.5f;
    o->rw = f[3] != 0.0f ? f[3] : 1.0f;
    o->b = p[16] * (1.0f / 255.0f); o->g = p[17] * (1.0f / 255.0f); o->r = p[18] * (1.0f / 255.0f); o->a = p[19] * (1.0f / 255.0f);
    if (texN) { const float* t = (const float*)(p + 24); o->u = t[0]; o->v = t[1]; } else { o->u = o->v = 0; }
  }
  { // pause menu: a translucent panel (about 190..450 x 117..234) over the live 3D scene
    extern unsigned gfxPauseFrame; extern int gfx3dFrame;
    if (vcount >= 3 && vcount <= 6 && (int)frames - gfx3dFrame <= 4) {
      float mnx = 1e9f, mny = 1e9f, mxx = -1e9f, mxy = -1e9f;
      for (unsigned i = 0; i < vcount; i++) { if (vbuf[i].x < mnx) mnx = vbuf[i].x; if (vbuf[i].x > mxx) mxx = vbuf[i].x; if (vbuf[i].y < mny) mny = vbuf[i].y; if (vbuf[i].y > mxy) mxy = vbuf[i].y; }
      float w = mxx - mnx, h = mxy - mny;
            if (texN && curTex && curTex < texCount && texs[curTex].hash == 0xf3fc445bu && w > 230.0f && w < 290.0f && h > 100.0f && h < 150.0f) {
              static int pl; if (frames - gfxPauseFrame > 60 && pl < 40) { pl++; HleLog("pause panel %.0fx%.0f at %.0f,%.0f", w, h, mnx, mny); }
              gfxPauseFrame = frames; }
    }
  }
  if (texN && curTex && curTex < texCount) {
    // Remove the main-menu Settings entry: in frames where the main-menu backdrop tile is drawn, skip textured quads
    // that lie inside the Settings button area (Quit sits lower, its quads extend below y=416).
    static unsigned menuFrame = 0xFFFFFF00u;
    if (texs[curTex].hash == 0xd9fb12bfu) { extern unsigned gfxCursorFrame; gfxCursorFrame = frames; extern unsigned gfxMenuFrame; return; }   // the pointer sprite is never drawn; menus still highlight under the invisible pointer
    if (texs[curTex].hash == 0x4c6c809cu) { menuFrame = frames; extern unsigned gfxMenuFrame; gfxMenuFrame = frames; }
    if (frames - menuFrame <= 1) {
      float mnx = 1e9f, mny = 1e9f, mxx = -1e9f, mxy = -1e9f;
      for (unsigned i = 0; i < vcount; i++) { if (vbuf[i].x < mnx) mnx = vbuf[i].x; if (vbuf[i].x > mxx) mxx = vbuf[i].x; if (vbuf[i].y < mny) mny = vbuf[i].y; if (vbuf[i].y > mxy) mxy = vbuf[i].y; }
      if (gfxCover < 0) { FILE* cf = fopen("E:\\racer-cover.txt", "r"); gfxCover = cf != NULL; if (cf) fclose(cf); }
      if (gfxCover > 0) {   // cover-art capture: leave only the backdrop, logo and the XBOX EDITION line
        uint32_t ch = texs[curTex].hash;
        int ui = ch == 0x007b5526u || ch == 0x912a38b8u || ch == 0x672f5d30u || ch == 0xa0d27072u || ch == 0x8236478bu || ch == 0x0160d6e5u || ((ch == 0x81223f1au || ch == 0x03cd539au) && mny > 140.0f);
        if (mnx >= 140.0f && mxx <= 500.0f && mny >= 255.0f && mxy <= 312.0f) ui = 1;   // the highlighted Cheats pill
        if (mxx <= 205.0f && mny >= 300.0f && mny < 470.0f) ui = 1;                      // Quit button and its frame
        if (ui) { StockPost(vcount); return; }
        if (mxx <= 320.0f && mxy <= 112.0f && mxx - mnx <= 300.0f) { for (unsigned i = 0; i < vcount; i++) vbuf[i].x += 175.0f; }   // logo pieces: move to the horizontal centre
      }
      if (mnx >= -2 && mxx <= 262 && mny >= 318 && mxy <= 450) {   // Settings and Quit entries (and the frame line under Quit): neither means anything on a console
        if (gfxBlockFrame != frames) { gfxBlockRect[0] = 0; gfxBlockRect[1] = 324; gfxBlockRect[2] = 262; gfxBlockRect[3] = 450; }
        gfxBlockFrame = frames; return;
      }
    }
  }
  if (texN && curTex && curTex < texCount && vcount == 4) {   // the BACK / OK button art marks a pre-race menu
    uint32_t h = texs[curTex].hash; extern unsigned gfxBackFrame;
    if ((h == 0xddd7c17du && vbuf[0].x < 130.0f && vbuf[0].y > 400.0f) || (h == 0x4eded1afu && vbuf[0].x > 500.0f && vbuf[0].y > 370.0f)) gfxBackFrame = frames;
  }
  unsigned n = indices ? icount : vcount;
  const uint16_t* ix = (const uint16_t*)(uintptr_t)indices;
#define VI(k) (indices ? vbuf[ix[(k)]] : vbuf[(k)])
  if (nv) {
    int fontTex = texN && curTex && curTex < texCount && texs[curTex].hash != 0xf3fc445bu;
    static float* tv; if (!tv) tv = (float*)malloc(12288 * 10 * sizeof(float)); if (!tv) return; unsigned nvv = 0;
#define EMIT(k) do { const V* q = indices ? &vbuf[ix[(k)]] : &vbuf[(k)]; float* d = tv + nvv * 10; d[0]=q->x; d[1]=q->y; d[2]=q->z; d[3]=q->rw; d[4]=q->u; d[5]=q->v; d[6]=q->r; d[7]=q->g; d[8]=q->b; d[9]=q->a; nvv++; } while (0)
#define OKT(k) (nvv + 3 <= 12288 && (!indices || ix[(k)] < vcount))
    if (primType == 4) { for (unsigned i = 0; i + 2 < n; i += 3) if (OKT(i) && OKT(i+1) && OKT(i+2) && !PauseHide(vbuf, ix, i, i+1, i+2, fontTex)) { EMIT(i); EMIT(i+1); EMIT(i+2); } }
    else if (primType == 5) { for (unsigned i = 0; i + 2 < n; i++) if (OKT(i) && OKT(i+1) && OKT(i+2) && !PauseHide(vbuf, ix, i, i+1, i+2, fontTex)) { if (i & 1) { EMIT(i+1); EMIT(i); EMIT(i+2); } else { EMIT(i); EMIT(i+1); EMIT(i+2); } } }
    else if (primType == 6) { for (unsigned i = 1; i + 1 < n; i++) if (OKT(0) && OKT(i) && OKT(i+1) && !PauseHide(vbuf, ix, 0, i, i+1, fontTex)) { EMIT(0); EMIT(i); EMIT(i+1); } }
    NvState st = { gfxBlend, (int)srcBlend, (int)destBlend, gfxDepthTest, depthMask, alphaTest };
    NvBind(texN ? curTex : 0);
    NvDraw(tv, nvv, &st); draws++; return;
  }
#define CHK(k) (!indices || ix[(k)] < vcount)
  if (primType == 4) {
    for (unsigned i = 0; i + 2 < n; i += 3) if (CHK(i) && CHK(i + 1) && CHK(i + 2)) { V a = VI(i), b = VI(i + 1), c = VI(i + 2); Tri(&a, &b, &c); }
  } else if (primType == 5) {
    for (unsigned i = 0; i + 2 < n; i++) if (CHK(i) && CHK(i + 1) && CHK(i + 2)) { V a = VI(i), b = VI(i + 1), c = VI(i + 2); if (i & 1) Tri(&b, &a, &c); else Tri(&a, &b, &c); }
  } else if (primType == 6) {
    for (unsigned i = 1; i + 1 < n; i++) if (CHK(0) && CHK(i) && CHK(i + 1)) { V a = VI(0), b = VI(i), c = VI(i + 1); Tri(&a, &b, &c); }
  }
  draws++;
}
#include "stockui.inc"
static void GfxDrawInner(unsigned primType, unsigned vertexFormat, uint32_t verts, unsigned vcount, uint32_t indices, unsigned icount) {
  unsigned long long dummy = 0; (void)dummy;
  GfxDrawBody(primType, vertexFormat, verts, vcount, indices, icount);
  if (gfxDepthTest && vcount >= 3) { if (++z3dDraws > 20) gfx3dFrame = (int)frames; }
  { extern unsigned gfxMenuFrame; if (frames - gfxMenuFrame <= 1 && ((vertexFormat & 0xF00) >> 8)) StockPost(vcount); }
}
void GfxDraw(unsigned primType, unsigned vertexFormat, uint32_t verts, unsigned vcount, uint32_t indices, unsigned icount) { unsigned long long t = Now(); GfxDrawInner(primType, vertexFormat, verts, vcount, indices, icount); t = Now() - t; tDraw += t; tDrawAll += t; }

void PadBanner(void) {
  extern unsigned padBannerEnd;
  extern int classicLayout;
  if (!padBannerEnd || frames >= padBannerEnd || !textStOk || !txtTplOk) return;
  StSnap keep; StSave(&keep); unsigned kc = curTex;
  StSet(&textSt); DrawText(classicLayout ? "CLASSIC" : "MODERN", 320, 72, 0, 1);
  StSet(&keep); curTex = kc; if (nv) NvBind(kc);
}

// a whole 16-bit image as a screen-filling quad (movie frames and other CPU-drawn pictures)
// Changes whenever the GPU picture is started afresh (new frame or colour clear), so a CPU-drawn screen must be pasted whole again.
unsigned gfxPaintSerial = 1;
void Gfx2D(const void* pixels, int w, int h, int pitch, const short* rects, int n) {   // rects: n x {x0,y0,x1,y1} in surface pixels
  static unsigned tex; if (!nv || w <= 0 || h <= 0 || w > 1024 || h > 1024 || n <= 0) return;
  if (!tex) tex = GfxNewTex();
  { extern int nvNoDxt; int keep = nvNoDxt; nvNoDxt = 1; NvSetTexture(tex, w, h, pitch, 16, 0, (const uint8_t*)pixels); nvNoDxt = keep; }
  static float q[256 * 6 * 10]; static const float xs[6] = { 0, 1, 1, 0, 1, 0 }, ys[6] = { 0, 0, 1, 0, 1, 1 };
  NvState st = { 0, 0, 0, 0, 0, 0 };
  NvClear(0, 0, 0.0f, 0.0f, 0.0f);   // starts the frame if needed; nothing is cleared
  NvBind(tex);
  for (int done = 0; done < n;) {
    int batch = n - done < 256 ? n - done : 256;
    for (int k = 0; k < batch; k++) { const short* r = rects + (done + k) * 4;
      for (int i = 0; i < 6; i++) { float* d = q + (k * 6 + i) * 10; float u = (float)(xs[i] ? r[2] : r[0]) / w, v = (float)(ys[i] ? r[3] : r[1]) / h;
        d[0] = u * 640; d[1] = v * 480; d[2] = 0.0f; d[3] = 1.0f; d[4] = u; d[5] = v; d[6] = d[7] = d[8] = d[9] = 1.0f; } }
    NvDraw(q, batch * 6, &st); done += batch;
  }
}
