// What The Phantom Menace needs beyond the Racer set.
extern uint32_t PeModule(const char* name); extern uint32_t PeExport(uint32_t mod, const char* name);
H(GetModuleHandleA) { extern uint32_t g_imageBase; return a[0] ? PeModule(P(0, const char*)) : g_imageBase; }
H(LoadLibraryA) { uint32_t m = PeModule(P(0, const char*)); HleLog("LoadLibraryA(%s) -> %08x", P(0, const char*), m); return m; }
H(GetProcAddress) { const char* n = a[1] < 0x10000 ? "#ord" : P(1, const char*); uint32_t r = a[1] < 0x10000 ? 0 : PeExport(a[0], n); HleLog("GetProcAddress(%s) -> %08x", n, r); return r; }
H(RegOpenKeyExA) { HleLog("reg open %s", a[1] ? P(1, const char*) : ""); if (a[4]) *P(4, uint32_t*) = 0x5001; return 0; }
H(RegQueryValueExA) { HleLog("reg query %s", a[1] ? P(1, const char*) : ""); return 2; }
H(Sleep) { Sleep(a[0]); return 0; }
H(QueryPerformanceCounter) { *P(0, unsigned long long*) = KeQueryPerformanceCounter(); return 1; }
H(QueryPerformanceFrequency) { *P(0, unsigned long long*) = KeQueryPerformanceFrequency(); return 1; }
H(GetCurrentThread) { return 0xFFFFFFFE; }
H(GetCurrentProcessId) { return 1; }
H(GetVersionExA) { uint32_t* p = P(0, uint32_t*); p[1] = 4; p[2] = 10; p[3] = 1998; p[4] = 1; return 1; }
H(GlobalMemoryStatus) { uint32_t* p = P(0, uint32_t*); p[0] = 32; p[1] = 50; p[2] = 64 << 20; p[3] = 40 << 20; p[4] = p[5] = 128 << 20; p[6] = 0x7ffe0000; p[7] = 0x70000000; return 0; }
H(GlobalAlloc) { return (uint32_t)calloc(a[1] ? a[1] : 1, 1); }
H(GlobalFree) { free(P(0, void*)); return 0; }
H(GlobalLock) { return a[0]; }
H(GlobalHandle) { return a[0]; }
H(GlobalUnlock) { return 1; }
H(GetFileSize) { return GetFileSize(P(0, HANDLE), P(1, DWORD*)); }
H(DisableThreadLibraryCalls) { return 1; }
H(TlsFree) { return TlsFree(a[0]); }
H(GetPrivateProfileStringA) { char* o = P(3, char*); const char* d = a[2] ? P(2, const char*) : ""; if (a[1] && !strcmp(P(1, const char*), "JOYENABLE")) d = "1"; snprintf(o, a[4], "%s", d); HleLog("ini %s/%s", a[0] ? P(0, const char*) : "?", a[1] ? P(1, const char*) : "?"); return strlen(o); }
extern const HleEntry gfxImports[]; extern const unsigned gfxImportCount;
#define TPM_HANDLERS E(GetModuleHandleA),E(LoadLibraryA),E(GetProcAddress),E(RegOpenKeyExA),E(RegQueryValueExA),E(Sleep),E(QueryPerformanceCounter),E(QueryPerformanceFrequency), \
  E(GetCurrentThread),E(GetCurrentProcessId),E(GetVersionExA),E(GlobalMemoryStatus),E(GlobalAlloc),E(GlobalFree),E(GlobalLock),E(GlobalHandle),E(GlobalUnlock),E(GetFileSize),E(DisableThreadLibraryCalls), \
  E(TlsFree),E(GetPrivateProfileStringA),
H(RegisterClassA) { return 0xC001; }
H(GetWindowsDirectoryA) { if (a[1] > 10) strcpy(P(0, char*), "C:\\WINDOWS"); return 10; }
H(GetSystemDirectoryA) { if (a[1] > 17) strcpy(P(0, char*), "C:\\WINDOWS\\SYSTEM"); return 17; }
H(GetDC) { return 0x4001; }
H(ReleaseDC) { return 1; }
#define TPM_HANDLERS2 E(RegisterClassA),E(GetWindowsDirectoryA),E(GetSystemDirectoryA),E(GetDC),E(ReleaseDC),
// the installer's settings, as the game enumerates them
static const char* const regVals[][2] = { { "CD Path", "D:" }, { "CDRom Drive path", "D:" } };
H(RegEnumValueA) {
  if (a[1] >= 2) return 259;   // no more values
  const char* n = regVals[a[1]][0]; const char* v = regVals[a[1]][1];
  strcpy(P(2, char*), n); *P(3, uint32_t*) = strlen(n); if (a[5]) *P(5, uint32_t*) = 1;
  if (a[6]) strcpy(P(6, char*), v); if (a[7]) *P(7, uint32_t*) = strlen(v) + 1; return 0;
}
extern uint32_t TpmWaveOpen(uint32_t*, const uint8_t*, uint32_t, uint32_t, uint32_t), TpmWavePrepare(uint32_t, void*), TpmWaveUnprepare(uint32_t, void*), TpmWaveWrite(uint32_t, void*), TpmWaveReset(uint32_t), TpmWaveClose(uint32_t), TpmTimerSet(uint32_t, uint32_t, uint32_t, uint32_t);
extern void TpmTimerKill(uint32_t);
H(waveOutOpen) { return TpmWaveOpen(P(0, uint32_t*), P(2, const uint8_t*), a[3], a[4], a[5]); }
H(waveOutPrepare) { return TpmWavePrepare(a[0], P(1, void*)); }
H(waveOutUnprepare) { return TpmWaveUnprepare(a[0], P(1, void*)); }
H(waveOutWriteT) { return TpmWaveWrite(a[0], P(1, void*)); }
H(waveOutResetT) { return TpmWaveReset(a[0]); }
H(waveOutCloseT) { return TpmWaveClose(a[0]); }
H(waveOutCaps) { uint8_t* c = P(1, uint8_t*); if (a[2] >= 48) { memset(c, 0, a[2]); strcpy((char*)c + 8, "Xbox AC97"); *(uint32_t*)(c + 40) = 0xFFF; *(uint16_t*)(c + 44) = 2; } return 0; }
H(waveOutGetIDT) { *P(1, uint32_t*) = 0; return 0; }
H(timeSet) { return TpmTimerSet(a[0], a[2], a[3], a[4]); }
H(timeDevCaps) { uint32_t* c = P(0, uint32_t*); if (c && a[1] >= 8) { c[0] = 1; c[1] = 1000000; } return 0; }
H(timeKill) { TpmTimerKill(a[0]); return 0; }
#define TPM_HANDLERS6 {"SetTimer",h_SetTimerT},{"KillTimer",h_KillTimerT},{"waveOutPrepareHeader",h_waveOutPrepare},{"waveOutUnprepareHeader",h_waveOutUnprepare},{"waveOutWrite",h_waveOutWriteT},{"waveOutReset",h_waveOutResetT}, \
  {"waveOutClose",h_waveOutCloseT},{"waveOutGetDevCapsA",h_waveOutCaps},{"waveOutGetID",h_waveOutGetIDT},{"DestroyWindow",h_DestroyWindowTpm},{"timeSetEvent",h_timeSet},{"timeGetDevCaps",h_timeDevCaps},{"timeKillEvent",h_timeKill},
H(midiOutOpen) { return 2; }
// A real handle: Miles suspends its mixer through a duplicate of GetCurrentThread() from the audio callback.
H(DuplicateHandle) { HANDLE h = NULL; if (!NT_SUCCESS(NtDuplicateObject(P(1, HANDLE), &h, 2 /* same access */))) h = P(1, HANDLE); *P(3, HANDLE*) = h; return 1; }
H(SetErrorMode) { return 0; }
#define TPM_HANDLERS3 E(RegEnumValueA),E(waveOutOpen),E(midiOutOpen),E(DuplicateHandle),E(SetErrorMode),

// The engine's menus listen for window messages, so key changes are queued as WM_KEYDOWN/UP (and Enter/Esc as WM_CHAR).
extern uint8_t keyboardState[256]; extern void UpdateKeyboardState(void);
static uint32_t wndProc; static struct { uint32_t hwnd, msg, wp, lp; } msgq[32]; static unsigned qr, qw;
static void Post(uint32_t m, uint32_t w, uint32_t l) { if (qw - qr < 32) { msgq[qw & 31].hwnd = 0x1002; msgq[qw & 31].msg = m; msgq[qw & 31].wp = w; msgq[qw & 31].lp = l; qw++; } }
// Menus are mouse driven: D-pad / left stick move a cursor, A clicks.
static int curX = 320, curY = 240;
static void PumpMouse(void) {
  static unsigned last; unsigned now = GetTickCount(); if (now - last < 16) return; last = now;
  extern int tpmInGame; if (tpmInGame) return;
  extern int tpmCurDX, tpmCurDY, tpmClick;
  int dx = tpmCurDX, dy = tpmCurDY;
  static int down; int click = tpmClick;
  if (dx || dy) { curX += dx; curY += dy; curX = curX < 0 ? 0 : curX > 639 ? 639 : curX; curY = curY < 0 ? 0 : curY > 479 ? 479 : curY; }
  if (dx || dy) Post(0x200, down, curY << 16 | curX);
  if (click != down) { down = click; Post(click ? 0x201 : 0x202, click, curY << 16 | curX); }
}
H(GetCursorPosTpm) { P(0, int*)[0] = curX; P(0, int*)[1] = curY; return 1; }
H(SetCursorPosTpm) { curX = a[0]; curY = a[1]; return 1; }
static void PumpKeys(void) {
  static uint8_t prev[256]; UpdateKeyboardState(); PumpMouse();
  static const struct { uint8_t dik, vk; } map[] = { {0x1C,0x0D}, {0x01,0x1B}, {0xC8,0x26}, {0xD0,0x28}, {0xCB,0x25}, {0xCD,0x27}, {0x39,0x20}, {0x0F,0x09} };
  for (unsigned i = 0; i < sizeof map / sizeof *map; i++) {
    uint8_t now = keyboardState[map[i].dik]; if (now == prev[map[i].dik]) continue; prev[map[i].dik] = now;
    Post(now ? 0x100 : 0x101, map[i].vk, now ? 1 : 0xC0000001);
    if (now && (map[i].vk == 0x0D || map[i].vk == 0x1B || map[i].vk == 0x20)) Post(0x102, map[i].vk, 1);
  }
}
// Miles' only SetTimer callback hands the sound device back to Windows when it thinks it should; on a console it keeps it.
H(SetTimerT) { return a[1] ? a[1] : 1; }
H(KillTimerT) { return 1; }
static int Take(uint32_t* out, int remove) {
  PumpKeys(); if (qr == qw) return 0;
  out[0] = msgq[qr & 31].hwnd; out[1] = msgq[qr & 31].msg; out[2] = msgq[qr & 31].wp; out[3] = msgq[qr & 31].lp; out[4] = GetTickCount(); out[5] = out[6] = 0;
  if (remove) qr++; return 1;
}
H(PeekMsg) { return Take(P(0, uint32_t*), a[4] & 1); }
H(GetMsg) { for (int i = 0; i < 16 && !Take(P(0, uint32_t*), 1); i++) Sleep(1); return 1; }
H(DispatchMsg) { uint32_t* m = P(0, uint32_t*); if (!wndProc || !m[1]) return 0; return ((uint32_t (__attribute__((stdcall))*)(uint32_t, uint32_t, uint32_t, uint32_t))(uintptr_t)wndProc)(m[0], m[1], m[2], m[3]); }
// The menus are lists of 56-byte records in WMAIN.EXE, {type, action, state, 1, ?, text, ?, -1, x, y, w, h, ...}, ended by one of
// type -1. The addresses below are those of the state field. Entries that make no sense on a console are deleted and the list
// closed up: merely moving one off screen left it reachable with the D-pad.
static int* Button(uint32_t va, int x, int y) {
  int* r = (int*)va;
  if ((unsigned)r[1] <= 1 && r[6] == x && r[7] == y) return r;
  HleLog("menu patch: unexpected record at %08x", (unsigned)va); return NULL;
}
static void RemoveButton(uint32_t va, int x, int y) {
  if (!Button(va, x, y)) return;
  for (int32_t* e = (int32_t*)(va - 8); *e != -1; e += 14) { memcpy(e, e + 14, 56); if (*e == -1) break; }
}
static void HideButton(uint32_t va, int x, int y) { int* r = Button(va, x, y); if (r) r[6] = r[7] = -2000; }   // boxes and headings
// Sliders cannot be deleted (the screens find them by position) or worked with a pad: move away and make them unselectable.
static void DropSlider(uint32_t va, int x, int y) { int* r = Button(va, x, y); if (r) { r[0] = -29; r[6] = r[7] = -2000; } }
static void MoveButton(uint32_t va, int x, int y, int newY) { int* r = Button(va, x, y); if (r) r[7] = newY; }
static void TpmPatchMenus(void) {
  // iMUSE needs a DirectSound object, which Miles only has on its DirectSound path: replace the call that fetches it.
  { extern void __stdcall TpmDirectSoundInfo(void*, void**, void**); *(void**)0x8c17a0 = (void*)TpmDirectSoundInfo; }
  // No mouse pointer on a console: menus are driven by the highlight. 0x45fd01 draws the pointer; return at once.
  if (*(uint8_t*)0x45fd01 == 0x55) *(uint8_t*)0x45fd01 = 0xC3; else HleLog("menu patch: unexpected code at the pointer routine");
  DropSlider(0x4b0370, 365, 20);          // Sound Options: music volume slider
  DropSlider(0x4b03e0, 365, 120);         //   effects volume slider (the two on/off switches stay)
  DropSlider(0x4afc00, 325, 250);         // General Options: brightness slider (nothing here applies it)
  HideButton(0x4afdc0, 325, 300);         //   and its caption
  MoveButton(0x4af8b0, 0, 250, 200);      // Options: Sound Options moves up into the gap
  RemoveButton(0x4af8e8, 0, 300);         //   Control Options (keyboard and joystick rebinding); later entries first
  RemoveButton(0x4af878, 0, 200);         //   Performance Options (PC video settings)
  MoveButton(0x4b1f20, 640, 255, 175);    // Pause menu > Options, the same three
  RemoveButton(0x4b1f58, 640, 335);
  RemoveButton(0x4b1ee8, 640, 175);
  // Pause menu: Quit, which did nothing here (hidden, not deleted: the game counts these by position). Each tab has its own copy of the button art and label. Dashboard is on the title screen.
  // Pause menu > Quit is kept: it asks "are you sure" and goes back to the game's title screen, so it reads Main Menu
  // (string 59, added by patch_data.py). The title screen's own button stays Dashboard. One copy per pause tab.
  { static const uint32_t quit[] = { 0x4b2be0, 0x4b2780, 0x4b2540, 0x4b20e0, 0x4b1e40, 0x4b1af8, 0x4b1628, 0x4b12e0, 0x4b0d00, 0x4b09f0 };
    for (unsigned i = 0; i < sizeof quit / sizeof *quit; i++) { int* r = Button(quit[i], 141, 385); if (r && r[3] == 3) r[3] = 59; } }
  RemoveButton(0x4afd50, 300, 150);       // General Options: Apply Resolution Change
  HideButton(0x4afd18, 300, 50);          //   the resolution list
  HideButton(0x4b0450, 20, 260);          // Sound Options: PC sound-card list,
  HideButton(0x4b0488, 20, 200);          //   its "Select Sound Provider" heading
  HideButton(0x4b04c0, 20, 415);          //   and its status line
}
// The game closes its window as the last step of quitting (the title screen's Dashboard button).
H(DestroyWindowTpm) { extern void GoDashboard(void); HleLog("quit: back to dashboard"); GoDashboard(); return 1; }
H(RegisterClassTpm) { TpmPatchMenus(); wndProc = P(0, uint32_t*)[1]; HleLog("window proc %08x", wndProc); return 0xC001; }
#define TPM_HANDLERS4 {"PeekMessageA",h_PeekMsg},{"GetMessageA",h_GetMsg},{"DispatchMessageA",h_DispatchMsg},{"RegisterClassA",h_RegisterClassTpm},{"GetCursorPos",h_GetCursorPosTpm},{"SetCursorPos",h_SetCursorPosTpm},

// The pad as a ten-button, two-axis Windows joystick (axes stay centred: movement comes from the arrow keys).
H(joyNum) { return 1; }
H(joyCaps) { uint8_t* c = P(1, uint8_t*); if (a[0] + 1 > 1) return 165; memset(c, 0, a[2]); strcpy((char*)c + 4, "Xbox Controller");
  uint32_t* v = (uint32_t*)(c + 36); v[0] = 0; v[1] = 65535; v[2] = 0; v[3] = 65535; v[4] = 0; v[5] = 65535; v[6] = 10; v[7] = 10; v[8] = 1000;
  if (a[2] >= 404) { uint32_t* w = (uint32_t*)(c + 72); w[7] = 2; w[8] = 2; w[9] = 32; } return 0; }
H(joyPos) { uint32_t* j = P(1, uint32_t*); extern unsigned tpmJoyButtons; if (a[0] + 1 > 1) return 165;  // the game asks for stick -1 when none is configured UpdateKeyboardState();
  j[2] = j[3] = j[4] = j[5] = j[6] = j[7] = 32767; j[8] = tpmJoyButtons; j[9] = tpmJoyButtons ? __builtin_ctz(tpmJoyButtons) + 1 : 0; j[10] = 0xFFFF; return 0; }
#define TPM_HANDLERS5 {"joyGetNumDevs",h_joyNum},{"joyGetDevCapsA",h_joyCaps},{"joyGetPosEx",h_joyPos},
