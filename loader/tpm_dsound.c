// Just enough DirectSound for iMUSE (music and streamed speech): software secondary buffers mixed into the 48 kHz output.
// The game asks Miles for its DirectSound object; Miles here plays through waveOut, so the loader hands out this one.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
extern void HleLog(const char*, ...);
extern void MixInit(void);

#define API __stdcall
#define DS_OK 0
#define DS_FAIL 0x80004005u
#define E_NOIF 0x80004002u
#define NB 64

typedef struct { uint32_t size, flags, bytes, reserved; const uint8_t* fmt; } Desc;
typedef struct Snd {
  const void* const* vt; int refs, primary;
  uint8_t* data; int* shared; uint32_t bytes, flags;
  uint32_t rate, ch, bits; volatile int playing, looping; volatile uint32_t pos; uint32_t frac;
  int vol, pan, gl, gr;
} Snd;
static Snd* bufs[NB];
// Same guard as the waveOut queue: nothing may suspend a thread that holds it.
#define LOCK() KIRQL irql = KeRaiseIrqlToDpcLevel()
#define UNLOCK() KfLowerIrql(irql)

static int Gain(int mb) {   // hundredths of a dB (0..-10000) to Q15; 602 halves the level
  if (mb >= 0) return 32768; if (mb <= -9000) return 0;
  int m = -mb, g = 32768 >> (m / 602); return g - g * (m % 602) / 1204;
}
static void Gains(Snd* s) { s->gl = Gain(s->vol - (s->pan > 0 ? s->pan : 0)); s->gr = Gain(s->vol + (s->pan < 0 ? s->pan : 0)); }
static void SetFmt(Snd* s, const uint8_t* f) {
  if (!f) return;
  s->ch = *(const uint16_t*)(f + 2) == 2 ? 2 : 1; s->rate = *(const uint32_t*)(f + 4); s->bits = *(const uint16_t*)(f + 14) == 8 ? 8 : 16;
}
static uint32_t API NoIf(void* t, const void* iid, void** out) { if (out) *out = NULL; return E_NOIF; }
static uint32_t API AddRef(Snd* s) { return ++s->refs; }
static uint32_t API Release(Snd* s) {
  if (--s->refs > 0) return s->refs;
  { LOCK(); for (int i = 0; i < NB; i++) if (bufs[i] == s) bufs[i] = NULL; UNLOCK(); }
  if (s->shared && --*s->shared == 0) { free(s->data); free(s->shared); }
  free(s); return 0;
}
static uint32_t API GetCaps(Snd* s, uint32_t* c) { c[1] = s->flags; c[2] = s->bytes; c[3] = 0; c[4] = 0; return DS_OK; }
static uint32_t API GetCurrentPosition(Snd* s, uint32_t* play, uint32_t* write) {
  uint32_t p = s->pos, lead = s->playing ? s->rate * s->ch * (s->bits / 8) / 64 : 0;   // about 15 ms ahead
  if (play) *play = p; if (write) *write = s->bytes ? (p + (lead & ~3u)) % s->bytes : 0; return DS_OK;
}
static uint32_t API GetFormat(Snd* s, uint8_t* f, uint32_t size, uint32_t* wrote) {
  if (f && size >= 16) { uint32_t al = s->ch * s->bits / 8; *(uint16_t*)f = 1; *(uint16_t*)(f + 2) = (uint16_t)s->ch; *(uint32_t*)(f + 4) = s->rate; *(uint32_t*)(f + 8) = s->rate * al; *(uint16_t*)(f + 12) = (uint16_t)al; *(uint16_t*)(f + 14) = (uint16_t)s->bits; if (size >= 18) *(uint16_t*)(f + 16) = 0; }
  if (wrote) *wrote = size >= 18 ? 18 : 16; return DS_OK;
}
static uint32_t API GetVolume(Snd* s, int* v) { *v = s->vol; return DS_OK; }
static uint32_t API GetPan(Snd* s, int* v) { *v = s->pan; return DS_OK; }
static uint32_t API GetFrequency(Snd* s, uint32_t* v) { *v = s->rate; return DS_OK; }
static uint32_t API GetStatus(Snd* s, uint32_t* v) { *v = s->playing ? (s->looping ? 5 : 1) : 0; return DS_OK; }
static uint32_t API Initialize(Snd* s, void* a, void* b) { return DS_OK; }
static uint32_t API Lock(Snd* s, uint32_t off, uint32_t n, uint8_t** p1, uint32_t* n1, uint8_t** p2, uint32_t* n2, uint32_t flags) {
  if (s->primary || !s->bytes || !p1 || !n1) return DS_FAIL;
  if (flags & 1) { uint32_t p; GetCurrentPosition(s, NULL, &p); off = p; }
  if (flags & 2) n = s->bytes;
  off %= s->bytes; if (n > s->bytes) n = s->bytes;
  uint32_t first = s->bytes - off < n ? s->bytes - off : n;
  *p1 = s->data + off; *n1 = first;
  if (p2) *p2 = n > first ? s->data : NULL; if (n2) *n2 = n - first;
  return DS_OK;
}
static uint32_t API Play(Snd* s, uint32_t r1, uint32_t r2, uint32_t flags) { s->looping = flags & 1; s->playing = 1; return DS_OK; }
static uint32_t API SetCurrentPosition(Snd* s, uint32_t p) { s->pos = s->bytes ? p % s->bytes : 0; s->frac = 0; return DS_OK; }
static uint32_t API SetFormat(Snd* s, const uint8_t* f) { SetFmt(s, f); return DS_OK; }
static uint32_t API SetVolume(Snd* s, int v) { s->vol = v; Gains(s); return DS_OK; }
static uint32_t API SetPan(Snd* s, int v) { s->pan = v; Gains(s); return DS_OK; }
static uint32_t API SetFrequency(Snd* s, uint32_t v) { if (v) s->rate = v; return DS_OK; }
static uint32_t API Stop(Snd* s) { s->playing = 0; return DS_OK; }
static uint32_t API Unlock(Snd* s, void* p1, uint32_t n1, void* p2, uint32_t n2) { return DS_OK; }
static uint32_t API Restore(Snd* s) { return DS_OK; }
static const void* const bufVt[] = { NoIf, AddRef, Release, GetCaps, GetCurrentPosition, GetFormat, GetVolume, GetPan, GetFrequency, GetStatus,
  Initialize, Lock, Play, SetCurrentPosition, SetFormat, SetVolume, SetPan, SetFrequency, Stop, Unlock, Restore };

static Snd* NewSnd(void) {
  Snd* s = calloc(1, sizeof *s); if (!s) return NULL;
  s->vt = bufVt; s->refs = 1; s->rate = 22050; s->ch = 2; s->bits = 16; Gains(s); return s;
}
static int AddBuf(Snd* s) { int ok = 0; LOCK(); for (int i = 0; i < NB && !ok; i++) if (!bufs[i]) { bufs[i] = s; ok = 1; } UNLOCK(); return ok; }
static uint32_t API CreateSoundBuffer(void* t, const Desc* d, Snd** out, void* outer) {
  Snd* s = NewSnd(); if (!s || !out) { free(s); return DS_FAIL; }
  s->flags = d->flags; s->primary = d->flags & 1;
  if (!s->primary) {
    SetFmt(s, d->fmt); s->bytes = d->bytes; s->data = calloc(1, d->bytes + 4); s->shared = malloc(sizeof(int));
    if (!s->data || !s->shared) { free(s->data); free(s->shared); free(s); return DS_FAIL; }
    *s->shared = 1; if (s->bits == 8) memset(s->data, 0x80, d->bytes);
    HleLog("dsound: buffer %u bytes, %u Hz %u ch %u bit", s->bytes, s->rate, s->ch, s->bits);
    if (!AddBuf(s)) HleLog("dsound: too many buffers");
  }
  *out = s; return DS_OK;
}
static uint32_t API Duplicate(void* t, Snd* src, Snd** out) {
  Snd* s = NewSnd(); if (!s) return DS_FAIL;
  *s = *src; s->refs = 1; s->playing = 0; s->pos = s->frac = 0; if (s->shared) ++*s->shared;
  AddBuf(s); *out = s; return DS_OK;
}
static uint32_t API DevAddRef(void* t) { return 2; }
static uint32_t API DevRelease(void* t) { return 1; }
static uint32_t API DevCaps(void* t, uint32_t* c) { memset(c + 1, 0, c[0] > 4 ? c[0] - 4 : 0); c[1] = 0xF5F; c[2] = 100; c[3] = 100000; return DS_OK; }
static uint32_t API Coop(void* t, void* w, uint32_t level) { return DS_OK; }
static uint32_t API Compact(void* t) { return DS_OK; }
static uint32_t API GetSpeaker(void* t, uint32_t* v) { *v = 4; return DS_OK; }
static uint32_t API SetSpeaker(void* t, uint32_t v) { return DS_OK; }
static uint32_t API DevInit(void* t, const void* guid) { return DS_OK; }
static const void* const devVt[] = { NoIf, DevAddRef, DevRelease, CreateSoundBuffer, DevCaps, Duplicate, Coop, Compact, GetSpeaker, SetSpeaker, DevInit };
static struct { const void* const* vt; } device = { devVt };

// Stands in for Miles' AIL_get_DirectSound_info(sample, &directSound, &buffer).
void API TpmDirectSoundInfo(void* sample, void** ds, void** buf) {
  MixInit();
  if (ds) *ds = &device; if (buf) *buf = NULL;
  HleLog("dsound: handed to the game");
}

void TpmDsMix(int16_t* out, int frames) {
  for (int i = 0; i < NB; i++) {
    LOCK();
    Snd* s = bufs[i];
    if (s && s->playing && s->bytes >= 4) {
      unsigned fb = s->ch * s->bits / 8; uint32_t step = (uint32_t)(((uint64_t)s->rate << 16) / 48000), pos = s->pos;
      for (int f = 0; f < frames; f++) {
        const uint8_t* p = s->data + pos; int l, r;
        if (s->bits == 16) { l = ((const int16_t*)p)[0]; r = s->ch == 2 ? ((const int16_t*)p)[1] : l; }
        else { l = (p[0] - 128) << 8; r = s->ch == 2 ? (p[1] - 128) << 8 : l; }
        l = out[f * 2] + ((l * s->gl) >> 15); r = out[f * 2 + 1] + ((r * s->gr) >> 15);
        out[f * 2] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l); out[f * 2 + 1] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
        s->frac += step; pos += (s->frac >> 16) * fb; s->frac &= 0xFFFF;
        if (pos + fb > s->bytes) { if (s->looping) pos %= s->bytes; else { pos = 0; s->playing = 0; break; } }
      }
      s->pos = pos;
    }
    UNLOCK();
  }
}
