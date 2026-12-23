// Windows waveOut and multimedia timers for Miles Sound System and iMUSE, mixed into the AC97 output thread (a3d_mix.c).
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <string.h>
extern void HleLog(const char* fmt, ...);
extern void MixInit(void);

typedef struct WaveHdr { uint8_t* data; uint32_t len, recorded, user, flags, loops; struct WaveHdr* next; uint32_t reserved; } WaveHdr;
enum { HDR_DONE = 1, HDR_PREPARED = 2, HDR_INQUEUE = 0x10, QN = 64 };
typedef struct { int used, paused; uint32_t rate, ch, bits, cbType, cb, inst; WaveHdr* q[QN]; unsigned qr, qw; uint32_t pos, frac; unsigned long long played; } Wave;
static Wave waves[4]; static int ready;
// Queue guard. Miles pauses its mixer with SuspendThread from other threads, so a thread must never be suspendable while it
// holds the queue (a normal lock deadlocked); raising to DPC level for these few instructions rules that out on the one CPU.
#define LOCK() KIRQL irql = KeRaiseIrqlToDpcLevel()
#define UNLOCK() KfLowerIrql(irql)
typedef void (__attribute__((stdcall)) *WaveCb)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static void Ready(void) { if (!ready) { ready = 1; MixInit(); } }
static Wave* Get(uint32_t h) { return h >= 0x7701 && h < 0x7705 && waves[h - 0x7701].used ? &waves[h - 0x7701] : NULL; }
static void Notify(uint32_t h, const Wave* w, uint32_t msg, WaveHdr* hdr) {
  if (w->cbType == 3 && w->cb) ((WaveCb)(uintptr_t)w->cb)(h, msg, w->inst, (uint32_t)(uintptr_t)hdr, 0);
  else if (w->cbType == 5 && w->cb) SetEvent((HANDLE)(uintptr_t)w->cb);
}

uint32_t TpmWaveOpen(uint32_t* phwo, const uint8_t* fmt, uint32_t cb, uint32_t inst, uint32_t flags) {
  uint16_t tag = *(const uint16_t*)fmt, ch = *(const uint16_t*)(fmt + 2), bits = *(const uint16_t*)(fmt + 14);
  uint32_t rate = *(const uint32_t*)(fmt + 4);
  HleLog("waveOutOpen: tag %u ch %u rate %u bits %u flags %x cb %x", tag, ch, rate, bits, flags, cb);
  if (tag != 1 || (ch != 1 && ch != 2) || (bits != 8 && bits != 16) || rate < 4000 || rate > 48000) return 32;   // WAVERR_BADFORMAT
  if (flags & 1) return 0;   // format query
  Ready();
  for (int i = 0; i < 4; i++) if (!waves[i].used) {
    Wave* w = &waves[i]; LOCK();
    memset(w, 0, sizeof *w); w->rate = rate; w->ch = ch; w->bits = bits; w->cb = cb; w->inst = inst; w->cbType = (flags >> 16) & 7; w->used = 1;
    UNLOCK();
    *phwo = 0x7701 + i; Notify(*phwo, w, 0x3BB, NULL); return 0;
  }
  return 4;   // MMSYSERR_ALLOCATED
}
uint32_t TpmWavePrepare(uint32_t h, WaveHdr* hdr) { (void)h; hdr->flags |= HDR_PREPARED; return 0; }
uint32_t TpmWaveUnprepare(uint32_t h, WaveHdr* hdr) { (void)h; if (hdr->flags & HDR_INQUEUE) return 33; hdr->flags &= ~HDR_PREPARED; return 0; }
uint32_t TpmWaveWrite(uint32_t h, WaveHdr* hdr) {
  Wave* w = Get(h); if (!w) return 5;
  LOCK();
  if (w->qw - w->qr >= QN) { UNLOCK(); return 1; }
  hdr->flags = (hdr->flags & ~HDR_DONE) | HDR_INQUEUE; w->q[w->qw++ % QN] = hdr;
  UNLOCK(); return 0;
}
uint32_t TpmWaveReset(uint32_t h) {
  Wave* w = Get(h); if (!w) return 5;
  for (;;) {
    LOCK();
    if (w->qr == w->qw) { w->pos = w->frac = 0; w->paused = 0; UNLOCK(); return 0; }
    WaveHdr* hdr = w->q[w->qr++ % QN]; hdr->flags = (hdr->flags & ~HDR_INQUEUE) | HDR_DONE;
    UNLOCK(); Notify(h, w, 0x3BD, hdr);
  }
}
uint32_t TpmWaveClose(uint32_t h) { Wave* w = Get(h); if (!w) return 5; if (w->qr != w->qw) return 33; Notify(h, w, 0x3BC, NULL); w->used = 0; return 0; }

// Called by the audio thread after the Racer mixer: adds every open device's queue into the 48 kHz stereo output.
void TpmWaveMix(int16_t* out, int frames) {
  if (!ready) return;
  for (int d = 0; d < 4; d++) {
    Wave* w = &waves[d]; if (!w->used || w->paused) continue;
    WaveHdr* done[QN]; int nd = 0; unsigned frameBytes = w->ch * w->bits / 8; uint32_t step = (uint32_t)(((uint64_t)w->rate << 16) / 48000);
    LOCK();
    for (int f = 0; f < frames && w->qr != w->qw; f++) {
      WaveHdr* hdr = w->q[w->qr % QN]; uint32_t n = hdr->len / frameBytes;
      if (w->pos < n) {
        const uint8_t* s = hdr->data + (size_t)w->pos * frameBytes; int l, r;
        if (w->bits == 16) { l = ((const int16_t*)s)[0]; r = w->ch == 2 ? ((const int16_t*)s)[1] : l; }
        else { l = (s[0] - 128) << 8; r = w->ch == 2 ? (s[1] - 128) << 8 : l; }
        l += out[f * 2]; r += out[f * 2 + 1];
        out[f * 2] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l); out[f * 2 + 1] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
        w->frac += step; w->pos += w->frac >> 16; w->played += w->frac >> 16; w->frac &= 0xFFFF;
      }
      while (w->qr != w->qw) { WaveHdr* h = w->q[w->qr % QN]; uint32_t hn = h->len / frameBytes; if (w->pos < hn) break;
        w->pos -= hn; w->qr++; h->flags = (h->flags & ~HDR_INQUEUE) | HDR_DONE; if (nd < QN) done[nd++] = h; }
    }
    UNLOCK();
    for (int i = 0; i < nd; i++) Notify(0x7701 + d, w, 0x3BD, done[i]);
  }
}

// Multimedia timers (iMUSE streams its music and voices from one).
typedef struct { volatile int live; uint32_t delay, proc, user, flags, id; } Timer;
static Timer timers[8]; static uint32_t nextId = 1;
static DWORD WINAPI TimerThread(LPVOID p) {
  Timer t = *(Timer*)p; Timer* slot = (Timer*)p; uint32_t due = GetTickCount() + t.delay;
  while (slot->live && slot->id == t.id) {
    int wait = (int)(due - GetTickCount()); if (wait > 0) Sleep(wait);
    if (!slot->live || slot->id != t.id) break;
    if (t.flags & 0x10) SetEvent((HANDLE)(uintptr_t)t.proc); else ((WaveCb)(uintptr_t)t.proc)(t.id, 0, t.user, 0, 0);
    if (!(t.flags & 1)) { slot->live = 0; break; }
    due += t.delay; if ((int)(GetTickCount() - due) > 500) due = GetTickCount() + t.delay;   // far behind: do not burst
  }
  return 0;
}
uint32_t TpmTimerSet(uint32_t delay, uint32_t proc, uint32_t user, uint32_t flags) {
  for (int i = 0; i < 8; i++) if (!timers[i].live) {
    Timer* t = &timers[i]; t->delay = delay ? delay : 1; t->proc = proc; t->user = user; t->flags = flags; t->id = nextId++; t->live = 1;
    HANDLE th = CreateThread(NULL, 0x20000, TimerThread, t, 0, NULL);
    if (!th) { t->live = 0; return 0; }
    SetThreadPriority(th, THREAD_PRIORITY_ABOVE_NORMAL); CloseHandle(th);
    HleLog("timeSetEvent: id %u every %u ms flags %x", t->id, delay, flags);
    return t->id;
  }
  return 0;
}
void TpmTimerKill(uint32_t id) { for (int i = 0; i < 8; i++) if (timers[i].live && timers[i].id == id) timers[i].live = 0; }
