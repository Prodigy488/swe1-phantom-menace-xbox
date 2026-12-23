#include <stdio.h>
// Tiny software mixer behind the A3D emulation: voices hold PCM, SDL audio callback sums them.
#include <windows.h>
#include <hal/audio.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
extern void HleLog(const char* fmt, ...);
#define MAXV 512
typedef struct { int16_t* pcm; uint32_t frames; int ch, rate; double pos; float gain, pitch, smooth; int playing, loop, used;
  unsigned frameBytes, mark[4]; HANDLE event[4]; } Voice;
static Voice vo[MAXV]; static int nv = 1; static int dev; static int outRate = 48000; static CRITICAL_SECTION mixCs;
#define MLOCK() EnterCriticalSection(&mixCs)
#define MUNLOCK() LeaveCriticalSection(&mixCs)

#define BUFFRAMES_MAX 1024
unsigned gfxMixPeak, gfxMixCb, gfxMixVoices;
static unsigned notices, writes;
static void Notify(Voice* v, uint64_t from, uint64_t to) {
  if (!v->frameBytes || to <= from) return;
  for (unsigned j = 0; j < 4; ++j) if (v->event[j]) {
    uint64_t mark = (uint64_t)(v->mark[j] / v->frameBytes) << 16;
    if (from <= mark && mark < to) { SetEvent(v->event[j]); notices++; }
  }
}
// Catmull-Rom with wrapped loop taps and held endpoints for one-shots.
static inline int cubic(int a,int b,int c,int d,float t) {
  return (int)(b + .5f*t*((c-a) + t*((2*a-5*b+4*c-d) + t*(3*(b-c)+d-a))));
}
static int32_t acc[BUFFRAMES_MAX * 2];
static void Cb(void* ud, uint8_t* out, int len) {
  int16_t* o = (int16_t*)out; int frames = len / 4; unsigned act = 0;
  if (frames > BUFFRAMES_MAX) frames = BUFFRAMES_MAX;
  memset(acc, 0, (size_t)frames * 8); gfxMixCb++; if (dev) MLOCK();
  for (int i = 1; i < nv; i++) {
    Voice* v = &vo[i];
    if (!v->playing || !v->pcm || !v->frames) continue;
    act++;
    uint64_t fp = (uint64_t)(v->pos * 65536.0), end = (uint64_t)v->frames << 16;
    float from = v->smooth>0 ? v->smooth : v->pitch;
    float weight = frames / (1440.f + frames);
    v->smooth = from + (v->pitch-from)*weight;
    double unit = (double)v->rate * 65536.0 / outRate;
    double step = unit*from, delta = frames ? unit*(v->smooth-from)/frames : 0;
    int g = (int)(v->gain * 256.0f); if (g < 0) g = 0; if (g > 4096) g = 4096;
    const int16_t* pcm = v->pcm; const int ch = v->ch; const uint32_t nfr = v->frames;
    uint64_t start = fp;
    int f;
    for (f = 0; f < frames; f++) {

      uint32_t p = (uint32_t)(fp >> 16), fr = (uint32_t)(fp & 0xFFFF), p2 = p + 1 < nfr ? p + 1 : (v->loop ? 0 : p);
      unsigned p0 = p ? p-1 : v->loop ? nfr-1 : 0;
      unsigned p3 = p2+1<nfr ? p2+1 : v->loop ? 0 : p2;
      float t = fr*(1.f/65536.f);
      int l = cubic(pcm[p0*ch],pcm[p*ch],pcm[p2*ch],pcm[p3*ch],t);
      int r = ch==2 ? cubic(pcm[2*p0+1],pcm[2*p+1],pcm[2*p2+1],pcm[2*p3+1],t) : l;
      acc[f * 2] += (l * g) >> 8; acc[f * 2 + 1] += (r * g) >> 8;
      fp += (uint32_t)(step+.5); step += delta;
      if (fp >= end) {
        Notify(v, start, end); start = 0;
        if (!v->loop) { fp = 0; v->playing = 0; break; }
        do { fp -= end; } while (fp >= end);
      }
    }
    Notify(v, start, fp);
    v->pos = (double)fp / 65536.0;
  }
  if (dev) MUNLOCK();
  unsigned pk = 0;
  // Soft knee linked across stereo. Smooth recovery after transients.
  static float recovery = 1.f;
  for (int f=0;f<frames;f++) {
    int left=acc[2*f],right=acc[2*f+1];
    int peak=abs(left)>abs(right)?abs(left):abs(right);
    float want=1.f;
    if (peak>22000) {
      float above=peak-22000.f;
      want=(22000.f+10600.f*above/(above+10600.f))/peak;
    }
    if (want<recovery) recovery=want;
    else recovery+=(want-recovery)*.0005f;
    o[2*f]=(int16_t)(left*recovery); o[2*f+1]=(int16_t)(right*recovery);
    unsigned level=(unsigned)(peak*recovery); if(level>pk)pk=level;
  }
  { extern void TpmWaveMix(int16_t*, int); TpmWaveMix(o, frames); extern void TpmDsMix(int16_t*, int); TpmDsMix(o, frames); }
  for (int f = 0; f < frames * 2; f += 16) { unsigned m = o[f] < 0 ? -o[f] : o[f]; if (m > pk) pk = m; }
  gfxMixVoices = act; if (pk > gfxMixPeak) gfxMixPeak = pk;
}

// ---- MCPX APU output: one looping stereo S16 voice fed with the mixed output. xbased (and the console's VP when no DSP
// firmware is needed) mixes VP voices straight to the speakers; AC97 PCM is not audible in xbased. Registers/methods follow
// the NV_PAPU / NV1BA0_PIO layout DirectSound uses. Disabled by a file E:\racer-audio.txt containing "ac97".
#define APUR(o) (*(volatile uint32_t*)(0xFE800000u + (o)))
#define APUM(m, v) (APUR(0x20000 + (m)) = (v))
#define APU_RING_FRAMES 8192   /* stereo S16 frames */
#define APU_VOICE 128          /* handles below 64 are 3D voices (HRTF routing); use a 2D voice */
static uint8_t* apuVoice; static int16_t* apuRing; static int apuOn; static unsigned apuW; static unsigned apuLastCbo, apuPlayed, apuDrops, apuPads; static int apuPrimed, apuTone;
static void* ApuAlloc(unsigned sz) { void* p = MmAllocateContiguousMemoryEx(sz, 0, 0x03FFFFFF, 0x1000, PAGE_READWRITE | PAGE_NOCACHE); if (p) memset(p, 0, sz); return p; }
// xbased models neither the NV2A PLL nor the DSP: the PLL coefficient register reads 0 there. Real hardware and xemu have a PLL.
static int HostIsXbased(void) { return (*(volatile uint32_t*)(0xFD000000u + 0x680500u) & 0xFF) == 0; }
static void ApuInit(void) {
  if (!HostIsXbased()) { HleLog("audio: real GPU host, AC97 output only"); return; }
  FILE* f = fopen("E:\\racer-audio.txt", "r"); if (f) { char b[32] = { 0 }; fread(b, 1, 31, f); fclose(f); if (strstr(b, "tone")) apuTone = 1; if (strstr(b, "ac97")) { HleLog("audio: APU disabled by racer-audio.txt"); return; } }
  apuVoice = (uint8_t*)ApuAlloc(256 * 0x80); uint8_t* sge = (uint8_t*)ApuAlloc(4096); uint8_t* ssl = (uint8_t*)ApuAlloc(4096);
  apuRing = (int16_t*)ApuAlloc(APU_RING_FRAMES * 4);
  if (!apuVoice || !sge || !ssl || !apuRing) { HleLog("audio: APU alloc failed"); return; }
  uint32_t ringPhys = (uint32_t)MmGetPhysicalAddress(apuRing);
  for (int i = 0; i < APU_RING_FRAMES * 4 / 4096; i++) ((volatile uint32_t*)sge)[i * 2] = ringPhys + i * 4096;
  APUR(0x2054) = 0xFFFF; APUR(0x2060) = 0xFFFF; APUR(0x206C) = 0xFFFF;                       // empty voice lists
  APUR(0x202C) = (uint32_t)MmGetPhysicalAddress(apuVoice); APUR(0x2030) = (uint32_t)MmGetPhysicalAddress(sge); APUR(0x2034) = (uint32_t)MmGetPhysicalAddress(ssl);
  APUR(0x2000) = 0x08;                                                                      // SECTL: sample counter running
  APUM(0x2F8, APU_VOICE);                                                                            // current voice 1
  APUM(0x300, 0);                                                                            // VBIN: bin 0
  APUM(0x304, (1u << 30) | (1u << 28) | (1u << 27) | (1u << 25) | (1u << 16));                           // 16-bit stereo, looping buffer
  APUM(0x308, 0); APUM(0x30C, 0);
  APUM(0x360, 0xFFFF000Fu); APUM(0x364, 0xFFFFFFFFu); APUM(0x368, 0xFFFFFFFFu);            // route 0 at full volume, others off
  APUM(0x37C, 0);                                                                            // pitch: 48 kHz
  APUM(0x3A0, 0); APUM(0x3A4, 0); APUM(0x3D8, 0); APUM(0x3DC, APU_RING_FRAMES - 1);
  APUM(0x120, 0x1FFFF);                                                                      // add to the 2D list top
  APUM(0x124, APU_VOICE);                                                                            // voice on
  apuW = 0; apuOn = 1; HleLog("audio: APU voice started (ring phys %08x)", ringPhys);
}
// append one chunk of mixed frames; keeps the write cursor between 256 and 7936 frames ahead of the voice's play offset
static void ApuPush(const int16_t* pcm, unsigned frames) {
  if (!apuOn) return;
  unsigned cbo = *(volatile uint32_t*)(apuVoice + APU_VOICE * 0x80 + 0x58) & 0xFFFFFF;
  if (!apuPrimed) { apuPrimed = 1; apuLastCbo = cbo; apuPlayed = cbo; apuW = cbo + 512; HleLog("audio: APU primed at cbo %u", cbo); }
  unsigned adv = (cbo - apuLastCbo) & (APU_RING_FRAMES - 1); apuLastCbo = cbo; apuPlayed += adv;
  unsigned ahead = apuW - apuPlayed;
  if (ahead > APU_RING_FRAMES - frames - 256 && ahead < 0x80000000u) { apuDrops++; return; }       // consumer slower than us: drop this chunk
  if (ahead >= 0x80000000u || ahead < 256) { apuPads++; unsigned pad = 1800 - (ahead >= 0x80000000u ? 0 : ahead); if (ahead >= 0x80000000u) { apuW = apuPlayed + 1800; pad = 0; } for (unsigned i = 0; i < pad; i++) { unsigned k = (apuW++ & (APU_RING_FRAMES - 1)) * 2; apuRing[k] = 0; apuRing[k + 1] = 0; } }
  static unsigned n;
  if ((++n % 200) == 0) HleLog("audio: ahead %u drops %u pads %u events %u partial %u", apuW - apuPlayed, apuDrops, apuPads, notices, writes);
  for (unsigned i = 0; i < frames; i++) { unsigned k = (apuW++ & (APU_RING_FRAMES - 1)) * 2; if (apuTone) { int16_t s = ((apuW >> 6) & 1) ? 9000 : -9000; apuRing[k] = s; apuRing[k + 1] = s; } else { apuRing[k] = pcm[i * 2]; apuRing[k + 1] = pcm[i * 2 + 1]; } }
}
// Direct AC97 driver (nxdk XAudio). SDL's backend waits for the S/PDIF stream as well, which some hosts never advance;
// here we poll the analog stream's current-index register and top up a ring of DMA buffers ourselves.
#define NBUF 8
#define BUFFRAMES 1024
static int16_t* abuf[NBUF];
static DWORD WINAPI AudioThread(LPVOID p) {
  volatile unsigned char* pb = (volatile unsigned char*)0xfec00000;
  unsigned queued = 0, head = 0; // buffers handed to the chip, next ring slot
  unsigned char lastCiv = 0; unsigned consumed = 0; (void)lastCiv;
  // prime with silence/mix, then start
  for (unsigned i = 0; i < 4; i++) { Cb(NULL, (uint8_t*)abuf[head], BUFFRAMES * 4); ApuPush(abuf[head], BUFFRAMES); XAudioProvideSamples((unsigned char*)abuf[head], BUFFRAMES * 4, 0); head = (head + 1) % NBUF; queued++; }
  XAudioPlay();
  unsigned char civ0 = pb[0x114]; unsigned char prevCiv = civ0;
  for (;;) {
    unsigned char civ = pb[0x114];
    while (prevCiv != civ) { prevCiv = (prevCiv + 1) & 31; if (queued) { queued--; consumed++; } }
    while (queued < 6) { { unsigned lo, hi, lo2, hi2; extern volatile unsigned long long gProfAudio; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); Cb(NULL, (uint8_t*)abuf[head], BUFFRAMES * 4); __asm__ volatile("rdtsc" : "=a"(lo2), "=d"(hi2)); gProfAudio += (((unsigned long long)hi2 << 32) | lo2) - (((unsigned long long)hi << 32) | lo); } ApuPush(abuf[head], BUFFRAMES); XAudioProvideSamples((unsigned char*)abuf[head], BUFFRAMES * 4, 0); head = (head + 1) % NBUF; queued++; }
    Sleep(4);
  }
  return 0;
}
void MixInit(void) {
  if (dev) return;
  { FILE* nf = fopen("D:\\noaudio.txt", "r"); if (nf) { fclose(nf); HleLog("audio: disabled by D:\\noaudio.txt"); return; } }
  InitializeCriticalSection(&mixCs);
  for (int i = 0; i < NBUF; i++) { abuf[i] = (int16_t*)MmAllocateContiguousMemoryEx(BUFFRAMES * 4, 0, 0x03FFFFFF, 0, PAGE_READWRITE | PAGE_NOCACHE); if (!abuf[i]) { HleLog("audio: buffer alloc failed"); return; } memset(abuf[i], 0, BUFFRAMES * 4); }
  XAudioInit(16, 2, NULL, NULL);
  ApuInit();
  dev = 1; outRate = 48000;
  HANDLE th = CreateThread(NULL, 0x20000, AudioThread, NULL, 0, NULL);
  if (!th) { HleLog("audio: thread failed"); dev = 0; return; }
  SetThreadPriority(th, THREAD_PRIORITY_HIGHEST);
  HleLog("audio: AC97 ring started %d Hz", outRate);
}
unsigned long gfxAudioBytes;
static int freeList[MAXV], nfree;
void MixFree(int i) { if (i <= 0 || i >= nv || !vo[i].used) return; if (dev) MLOCK(); int16_t* old = vo[i].pcm; gfxAudioBytes -= vo[i].frames * vo[i].ch * 2; memset(&vo[i], 0, sizeof vo[i]); if (dev) MUNLOCK(); free(old); if (nfree < MAXV) freeList[nfree++] = i; }
int MixNew(void) { if (nfree) { int i = freeList[--nfree]; vo[i].gain = 1; vo[i].pitch = 1; vo[i].used = 1; vo[i].pos = 0; return i; } if (nv >= MAXV) return 0; vo[nv].gain = 1; vo[nv].pitch = 1; vo[nv].used = 1; return nv++; }
int MixDup(int s) {
  int n = MixNew(); if (n <= 0 || s <= 0 || s >= nv) return n;
  Voice* a = &vo[s]; if (a->pcm && a->frames) { size_t b = (size_t)a->frames * a->ch * 2; int16_t* p = (int16_t*)malloc(b); if (p) { memcpy(p, a->pcm, b); gfxAudioBytes += b; MLOCK(); vo[n].frameBytes = a->frameBytes; vo[n].pcm = p; vo[n].frames = a->frames; vo[n].ch = a->ch; vo[n].rate = a->rate; vo[n].gain = a->gain; vo[n].pitch = a->pitch; MUNLOCK(); } }
  return n;
}
void MixEvent(int i, uint32_t offset, uint32_t handle) {
  if (i <= 0 || i >= nv) return;
  if (dev) MLOCK();
  Voice* v = &vo[i];
  for (unsigned j = 0; j < 4; ++j) {
    if (!v->event[j] || v->mark[j] == offset) {
      v->mark[j] = offset; v->event[j] = (HANDLE)(uintptr_t)handle; break;
    }
  }
  if (dev) MUNLOCK();
}
// Optional local PCM overrides for full static sounds only. Keep timing and
// channel count identical, reject partial reads and malformed chunk lengths.
static unsigned le16(const uint8_t* p) { return p[0] | ((unsigned)p[1]<<8); }
static unsigned le32(const uint8_t* p) { return le16(p)|(le16(p+2)<<16); }
static int wavData(FILE* f,void* dst,unsigned size,int ch,int bits,int rate) {
  uint8_t h[16];
  if(fread(h,1,12,f)!=12 || memcmp(h,"RIFF",4) || memcmp(h+8,"WAVE",4)) return 0;
  unsigned left=le32(h+4);
  if(left<4 || left>1024*1024) return 0;
  left-=4;
  int fmt=0;
  for(unsigned count=0;count<48 && left>=8;count++){
    if(fread(h,1,8,f)!=8) return 0;
    left-=8;
    unsigned n=le32(h+4);
    if(n>left || n+(n&1)>left) return 0;
    left-=n+(n&1);
    if(!memcmp(h,"data",4)) return fmt && n==size && fread(dst,1,n,f)==n;
    if(!memcmp(h,"fmt ",4)){
      if(n<16 || fread(h,1,16,f)!=16 || le16(h)!=1 || le16(h+2)!=(unsigned)ch ||
         le32(h+4)!=(unsigned)rate || le16(h+12)!=(unsigned)(ch*bits/8) || le16(h+14)!=(unsigned)bits) return 0;
      fmt=1; n-=16;
    }
    if(fseek(f,(long)(n+(n&1)),SEEK_CUR)) return 0;
  }
  return 0;
}
static void* Replacement(const void* src,unsigned len,int ch,int bits,int rate) {
  static int enabled=-1;
  if(enabled<0){FILE* f=fopen("E:\\RacerWav\\enable.txt","rb"); enabled=f!=NULL; if(f)fclose(f);}
  if(!enabled || len>262144) return NULL;
  unsigned id=2166136261u;
  for(unsigned j=0;j<len;j++) id=(id^((const uint8_t*)src)[j])*16777619u;
  char name[64]; snprintf(name,sizeof name,"E:\\RacerWav\\%08x.wav",id);
  HleLog("wav: %08x bytes %u channels %d bits %d rate %d",id,len,ch,bits,rate);
  FILE* f=fopen(name,"rb"); if(!f)return NULL;
  void* temp=malloc(len);
  if(temp && !wavData(f,temp,len,ch,bits,rate)){free(temp);temp=NULL;}
  fclose(f); HleLog("wav: %08x %s",id,temp?"loaded":"rejected"); return temp;
}
int MixWrite(int i, const void* data, uint32_t size, uint32_t off, uint32_t len, int ch, int bits, int rate) {
  if (i <= 0 || i >= nv || !data || !vo[i].used || (ch != 1 && ch != 2) ||
      (bits != 8 && bits != 16) || rate <= 0 || off >= size || !len || len > size) return 0;
  unsigned bytes = ch * (bits / 8);
  if (size % bytes || off % bytes || len % bytes) return 0;
  Voice* v = &vo[i]; unsigned frames = size / bytes;
  void* repl=NULL;
  if(!off && len==size && !v->event[0] && !v->event[1] && !v->event[2] && !v->event[3])
    repl=Replacement(data,size,ch,bits,rate);
  if(repl) data=repl;
  if (dev) MLOCK();
  if (!v->pcm || v->frames != frames || v->ch != ch || v->frameBytes != bytes) {
    int16_t* p = (int16_t*)calloc(frames, ch * 2);
    if (!p) { if (dev) MUNLOCK(); free(repl); return 0; }
    gfxAudioBytes -= v->frames * v->ch * 2;
    free(v->pcm); v->pcm = p; v->frames = frames; v->ch = ch; v->pos = 0;
    gfxAudioBytes += frames * ch * 2; v->frameBytes = bytes;
  }
  v->rate = rate;
  if (len < size) ++writes;
  while (len) {
    unsigned part = len < size - off ? len : size - off;
    if (bits == 16) memcpy(v->pcm + off / 2, (const uint8_t*)data + off, part);
    else for (unsigned j = off; j < off + part; ++j) v->pcm[j] = (((const uint8_t*)data)[j] - 128) * 256;
    len -= part; off = 0;
  }
  if (dev) MUNLOCK();
  free(repl);
  return 1;
}
#define LK(body) do { if (dev) MLOCK(); body; if (dev) MUNLOCK(); } while (0)
void MixPlay(int i, int loop) { if (i > 0 && i < nv) LK(if (!vo[i].playing) { vo[i].pos = 0; vo[i].smooth = vo[i].pitch; } vo[i].playing = 1; vo[i].loop = loop; ); }
void MixStop(int i) { if (i > 0 && i < nv) LK(vo[i].playing = 0); }
void MixRewind(int i) { if (i > 0 && i < nv) LK(vo[i].pos = 0); }
void MixGain(int i, float g) { if (i > 0 && i < nv) LK(vo[i].gain = g); }
void MixPitch(int i, float p) { if (i > 0 && i < nv && p > 0 && p <= 16.f) LK(vo[i].pitch = p); }
int MixPlaying(int i) { return i > 0 && i < nv && vo[i].playing; }

uint32_t MixCursor(int i) {
  if (i <= 0 || i >= nv) return 0;
  uint32_t pos;
  LK(pos = (uint32_t)vo[i].pos * vo[i].frameBytes);
  static unsigned checks;
  if (++checks <= 8) HleLog("audio: cursor %u voice %d", pos, i);
  return pos;
}
