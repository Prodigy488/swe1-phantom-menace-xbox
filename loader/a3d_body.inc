// A3D emulation ported from OpenSWE1R com/a3d.c (GPLv2+): OpenAL replaced by the SDL mixer in a3d_mix.c.
extern void MixInit(void); extern int MixNew(void); extern int MixDup(int); extern void MixSet(int,const void*,uint32_t,int,int,int);
extern void MixPlay(int,int); extern void MixStop(int); extern void MixRewind(int); extern void MixGain(int,float); extern void MixPitch(int,float); extern int MixPlaying(int); extern void MixFree(int);
typedef struct { uint16_t wFormatTag, nChannels; uint32_t nSamplesPerSec, nAvgBytesPerSec; uint16_t nBlockAlign, wBitsPerSample, cbSize; } API(WAVEFORMATEX);
typedef struct { void* vtable; int voice; API(WAVEFORMATEX) fmt; Address data; uint32_t size; } A3DSOURCE;
extern void MixEvent(int, uint32_t, uint32_t);
extern int MixWrite(int, const void*, uint32_t, uint32_t, uint32_t, int, int, int);
// Implementation

// IA3d4 -> STDMETHOD(QueryInterface)				(THIS_ REFIID, LPVOID FAR *) PURE; // 0
HACKY_COM_BEGIN(IA3d4, 0)
  const API(IID)* iid = (const API(IID)*)Memory(stack[2]);

  char iidString[1024];
  sprintf(iidString, "%08" PRIX32 "-%04" PRIX16 "-%04" PRIX16 "-%02" PRIX8 "%02" PRIX8 "-%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8,
          iid->Data1, iid->Data2, iid->Data3,
          iid->Data4[0], iid->Data4[1], iid->Data4[2], iid->Data4[3],
          iid->Data4[4], iid->Data4[5], iid->Data4[6], iid->Data4[7]);
  printf("  (read iid: {%s})\n", iidString);

  char name[32];
  //FIXME: Add more classed / interfaces

  if (!strcmp(iidString, "C398E563-D90B-11D1-90FB-006008A1F441")) {
    strcpy(name, "IA3dListener");
  } else {
    assert(false);
  }
  
  *(Address*)Memory(stack[3]) = CreateInterface(name, 200);

  eax = 0;
  esp += 3 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(GetHardwareCaps)				(THIS_ LPA3DCAPS_HARDWARE) PURE; // 11
HACKY_COM_BEGIN(IA3d4, 11)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(Flush)						(THIS) PURE; // 13
HACKY_COM_BEGIN(IA3d4, 13)
  eax = 0;
  esp += 1 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(Init)							(THIS_ LPGUID, DWORD, DWORD) PURE; // 15
HACKY_COM_BEGIN(IA3d4, 15)
  MixInit();

  eax = 0;
  esp += 4 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(NewSource)					(THIS_ DWORD, LPA3DSOURCE *) PURE; // 17
HACKY_COM_BEGIN(IA3d4, 17)
  Address addr = CreateInterface("IA3dSource", 200);
  A3DSOURCE* source = Memory(addr);
  source->voice = MixNew();

  *(Address*)Memory(stack[3]) = addr;  

  eax = 0;
  esp += 3 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(DuplicateSource)				(THIS_ LPA3DSOURCE, LPA3DSOURCE *) PURE; // 18
HACKY_COM_BEGIN(IA3d4, 18)
  {
    A3DSOURCE* from = Memory(stack[2]);
    Address addr = CreateInterface("IA3dSource", 200);
    A3DSOURCE* source = Memory(addr);
    source->voice = MixDup(from->voice);
    source->fmt = from->fmt; source->size = from->size; source->data = 0;
    *(Address*)Memory(stack[3]) = addr;
  }
  eax = 0;
  esp += 3 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(SetCooperativeLevel)			(THIS_ HWND, DWORD) PURE; // 19
HACKY_COM_BEGIN(IA3d4, 19)
  eax = 0;
  esp += 3 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(SetCoordinateSystem)			(THIS_ DWORD) PURE; // 23
HACKY_COM_BEGIN(IA3d4, 23)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(SetOutputGain)				(THIS_ A3DVAL) PURE; // 25
HACKY_COM_BEGIN(IA3d4, 25)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(GetOutputGain)				(THIS_ LPA3DVAL) PURE; // 26
HACKY_COM_BEGIN(IA3d4, 26)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(SetNumFallbackSources)		(THIS_ DWORD) PURE; // 27
HACKY_COM_BEGIN(IA3d4, 27)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(SetUnitsPerMeter) 			(THIS_ A3DVAL) PURE; // 32
HACKY_COM_BEGIN(IA3d4, 32)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(SetDopplerScale)				(THIS_ A3DVAL) PURE; // 34
HACKY_COM_BEGIN(IA3d4, 34)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(SetDistanceModelScale)		(THIS_ A3DVAL) PURE; // 36
HACKY_COM_BEGIN(IA3d4, 36)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3d4 -> STDMETHOD(SetEq)						(THIS_ A3DVAL) PURE; // 38
HACKY_COM_BEGIN(IA3d4, 38)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD_(ULONG,Release)			(THIS) PURE; // 2
HACKY_COM_BEGIN(IA3dSource, 2)
  { A3DSOURCE* this = Memory(stack[1]); int live = this->data || this->voice; if (this->data) { Free(this->data); this->data = 0; } if (this->voice) { MixFree(this->voice); this->voice = 0; }
    // the source object goes too, a little later so a late touch by the game still finds valid memory
    if (live) { static Address ring[256]; static unsigned rp; if (ring[rp]) Free(ring[rp]); ring[rp] = stack[1]; rp = (rp + 1) & 255; } }
  eax = 0;
  esp += 1 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(AllocateWaveData)			(THIS_ INT) PURE; // 5
HACKY_COM_BEGIN(IA3dSource, 5)
  // a = size?
  A3DSOURCE* this = Memory(stack[1]);
  if (this->data) Free(this->data);
  this->size = stack[2]; this->data = 0;

  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetWaveFormat)			(THIS_ LPVOID) PURE; // 7
HACKY_COM_BEGIN(IA3dSource, 7)
  A3DSOURCE* this = Memory(stack[1]);
  memcpy(&this->fmt, Memory(stack[2]), sizeof(API(WAVEFORMATEX)));

  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(GetType)					(THIS_ LPDWORD) PURE; // 10
HACKY_COM_BEGIN(IA3dSource, 10)
  *(uint32_t*)Memory(stack[2]) = 0;

  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(Lock)						(THIS_ DWORD, DWORD, LPVOID *, LPDWORD, LPVOID *, LPDWORD, DWORD) PURE; // 11
HACKY_COM_BEGIN(IA3dSource, 11)
  assert(stack[8] == 0);

  A3DSOURCE* this = Memory(stack[1]);
  { static int nl; if (nl < 40) { nl++; HleLog("a3d: Lock src %x off %u len %u size %u flags %x ch %d bits %d rate %u", stack[1], stack[2], stack[3], this->size, stack[8], this->fmt.nChannels, this->fmt.wBitsPerSample, this->fmt.nSamplesPerSec); } }

  uint32_t off = stack[2], len = stack[3] ? stack[3] : this->size;
  eax = 0x80070057u;
  if (off < this->size && len <= this->size && stack[4] && stack[5]) {
    uint32_t first = len < this->size - off ? len : this->size - off;
    if (!this->data) this->data = Allocate(this->size);
    if (!this->data) eax = 0x8007000eu;
    else if (first == len || (stack[6] && stack[7])) {
      *(Address*)Memory(stack[4]) = this->data + off;
      *(uint32_t*)Memory(stack[5]) = first;
      if (stack[6]) *(Address*)Memory(stack[6]) = first < len ? this->data : 0;
      if (stack[7]) *(uint32_t*)Memory(stack[7]) = len - first;
      eax = 0;
    }
  }
  esp += 8 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(Unlock)					(THIS_ LPVOID, DWORD, LPVOID, DWORD) PURE; // 12
HACKY_COM_BEGIN(IA3dSource, 12)
  A3DSOURCE* this = Memory(stack[1]);
  { static int nu; if (nu < 40) { nu++; HleLog("a3d: Unlock src %x ptr %x len %u", stack[1], stack[2], stack[3]); } }
  uint32_t off = stack[2] - this->data;
  eax = 0x80070057u;
  if (this->data && off < this->size && stack[3] <= this->size - off &&
      (!stack[5] || (stack[4] == this->data && off + stack[3] == this->size && stack[5] <= off))) {
    if (MixWrite(this->voice, Memory(this->data), this->size, off, stack[3] + stack[5],
                 this->fmt.nChannels, this->fmt.wBitsPerSample, this->fmt.nSamplesPerSec)) eax = 0;
  }
  if (this->data) { Free(this->data); this->data = 0; }
  esp += 5 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(Play)						(THIS_ INT) PURE; // 13
HACKY_COM_BEGIN(IA3dSource, 13)
  A3DSOURCE* this = Memory(stack[1]);
  MixPlay(this->voice, stack[2] & 1);
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(Stop)						(THIS) PURE; // 14
HACKY_COM_BEGIN(IA3dSource, 14)
  A3DSOURCE* this = Memory(stack[1]);
  MixStop(this->voice);
  eax = 0;
  esp += 1 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(Rewind)					(THIS) PURE; // 15
HACKY_COM_BEGIN(IA3dSource, 15)
  A3DSOURCE* this = Memory(stack[1]);
  MixRewind(this->voice);
  eax = 0;
  esp += 1 * 4;
HACKY_COM_END()

// GetWavePosition uses byte offsets, matching SetWaveEvent and Lock.
HACKY_COM_BEGIN(IA3dSource, 19)
  extern uint32_t MixCursor(int);
  A3DSOURCE* this = Memory(stack[1]);
  if (stack[2]) *(uint32_t*)Memory(stack[2]) = MixCursor(this->voice);
  eax = stack[2] ? 0 : 0x80070057u;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetPosition3f)			(THIS_ A3DVAL, A3DVAL, A3DVAL) PURE; // 20
HACKY_COM_BEGIN(IA3dSource, 20)
  eax = 0;
  esp += 4 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetVelocity3f)			(THIS_ A3DVAL, A3DVAL, A3DVAL) PURE; // 32
HACKY_COM_BEGIN(IA3dSource, 32)
  eax = 0;
  esp += 4 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetMinMaxDistance)		(THIS_ A3DVAL, A3DVAL, DWORD) PURE; // 38
HACKY_COM_BEGIN(IA3dSource, 38)
  eax = 0;
  esp += 4 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetGain)					(THIS_ A3DVAL) PURE; // 40
HACKY_COM_BEGIN(IA3dSource, 40)
  { static int ng; if (ng < 60) { ng++; HleLog("a3d: SetGain src %x gain*1000 %d", stack[1], (int)(*(float*)&stack[2] * 1000)); } A3DSOURCE* t = Memory(stack[1]); MixGain(t->voice, *(float*)&stack[2]); }
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetPitch)					(THIS_ A3DVAL) PURE; // 42
HACKY_COM_BEGIN(IA3dSource, 42)
  { static int np; if (np < 60) { np++; HleLog("a3d: SetPitch src %x pitch*1000 %d", stack[1], (int)(*(float*)&stack[2] * 1000)); } A3DSOURCE* t = Memory(stack[1]); MixPitch(t->voice, *(float*)&stack[2]); }
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetDopplerScale)			(THIS_ A3DVAL) PURE; // 44
HACKY_COM_BEGIN(IA3dSource, 44)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetRenderMode)			(THIS_ DWORD) PURE; // 52
HACKY_COM_BEGIN(IA3dSource, 52)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(GetRenderMode)			(THIS_ LPDWORD) PURE; // 53
HACKY_COM_BEGIN(IA3dSource, 53)
  *(uint32_t*)Memory(stack[2]) = 0;

  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(GetStatus)				(THIS_ LPDWORD) PURE; // 56
HACKY_COM_BEGIN(IA3dSource, 56)
  { A3DSOURCE* t = Memory(stack[1]); *(uint32_t*)Memory(stack[2]) = MixPlaying(t->voice) ? 1u : 0u; }  // A3DSTATUS_PLAYING while it plays

  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetPanValues)				(THIS_ DWORD, LPA3DVAL) PURE; // 57
HACKY_COM_BEGIN(IA3dSource, 57)
  eax = 0;
  esp += 3 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetWaveEvent)				(THIS_ DWORD, HANDLE) PURE; // 59
HACKY_COM_BEGIN(IA3dSource, 59)
  A3DSOURCE* this = Memory(stack[1]);
  MixEvent(this->voice, stack[2], stack[3]);
  eax = 0;
  esp += 3 * 4;
HACKY_COM_END()

// IA3dSource -> STDMETHOD(SetTransformMode)			(THIS_ DWORD) PURE; // 61
HACKY_COM_BEGIN(IA3dSource, 61)
  eax = 0;
  esp += 2 * 4;
HACKY_COM_END()



// IA3dListener -> STDMETHOD(SetPosition3f)		(THIS_ A3DVAL, A3DVAL, A3DVAL) PURE; // 3
HACKY_COM_BEGIN(IA3dListener, 3)
  eax = 0;
  esp += 4 * 4;
HACKY_COM_END()

// IA3dListener -> STDMETHOD(SetOrientation6f)		(THIS_ A3DVAL, A3DVAL, A3DVAL, A3DVAL, A3DVAL, A3DVAL) PURE; // 11
HACKY_COM_BEGIN(IA3dListener, 11)
  eax = 0;
  esp += 7 * 4;
HACKY_COM_END()

// IA3dListener -> STDMETHOD(SetVelocity3f)		(THIS_ A3DVAL, A3DVAL, A3DVAL) PURE; // 15
HACKY_COM_BEGIN(IA3dListener, 15)
  eax = 0;
  esp += 4 * 4;
HACKY_COM_END()

