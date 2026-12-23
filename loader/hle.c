// High-level emulation of the Win32 subset used by SWEP1RCR.EXE, running natively.
// Guest pointers are host pointers (identity mapped), so args are used directly.
#include "hle.h"
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

extern void HleLog(const char* fmt, ...);
#define ARGS uint32_t* a
#define P(i, T) ((T)(uintptr_t)a[i])
#define H(name) static uint32_t h_##name(ARGS)

static const char* GAME_DIR = "D:\\GAMEDATA\\";
static int fixWrite;
static const char* FixPath2(const char* in, char* buf, size_t n);
// The Xbox kernel only accepts backslashes (a Windows host tolerates the game's data/lev01/x.bin).
static const char* FixPath(const char* in, char* buf, size_t n) {
  if (!in) return in;
  char tmp[300]; size_t i = 0; for (; in[i] && i < sizeof tmp - 1; i++) tmp[i] = in[i] == '/' ? '\\' : in[i]; tmp[i] = 0;
  return FixPath2(tmp, buf, n);
}
static const char* FixPath2(const char* in, char* buf, size_t n) {
  // anything under a "gamedata" folder lives in D:\\GAMEDATA, whatever prefix the game built from its CD settings
  { const char* g = in; for (; *g; g++) if (!_strnicmp(g, "amedata\\", 8)) { snprintf(buf, n, "%s%s", GAME_DIR, g + 8); return buf; } }
  { size_t l = strlen(in); if (l > 4 && !_stricmp(in + l - 4, ".bik") && !strchr(in, '\\')) { snprintf(buf, n, "%sBIN\\%s", GAME_DIR, in); return buf; } }
  // The game's "CD" is D:\ (optionally D:\gnome\); both map to the user's install in E:\Racer.
  if ((in[0] == 'd' || in[0] == 'D') && in[1] == ':') {
    in += 2; if (*in == '\\') in++;
    if (!_strnicmp(in, "gnome\\", 6)) in += 6;
  } else if (strchr(in, ':')) { snprintf(buf, n, "%s", in); return buf; }
  if (in[0] == '.' && in[1] == '\\') in += 2;
  snprintf(buf, n, "%s%s", GAME_DIR, in);
  // Single-disc build: game files that are not in E:\Racer are read from the disc (D:\Racer). Writes always go to E:.
  if (!fixWrite) {
    DWORD at = GetFileAttributesA(buf);
    if (at == INVALID_FILE_ATTRIBUTES) {
      char alt[260]; snprintf(alt, sizeof alt, "D:\\GAMEDATA\\%s", in);
      char* w = strpbrk(alt, "*?"); if (w) { while (w > alt && *w != '\\') w--; *w = 0; }
      if (GetFileAttributesA(alt) != INVALID_FILE_ATTRIBUTES) snprintf(buf, n, "D:\\GAMEDATA\\%s", in);
    }
  }
  return buf;
}

// ---------- kernel32: process/misc ----------
H(GetVersion) { return 0x0A280105; } // Windows XP 5.1 build 2600
H(GetCurrentProcess) { return 0xFFFFFFFF; }
H(GetCommandLineA) { return (uint32_t)"WMAIN.EXE"; }
H(GetModuleFileNameA) { const char* s = "D:\\GAMEDATA\\BIN\\WMAIN.EXE"; unsigned n = strlen(s); if (a[2] <= n) return 0; memcpy(P(1, char*), s, n + 1); return n; }
H(GetStartupInfoA) { memset(P(0, void*), 0, 68); *P(0, uint32_t*) = 68; return 0; }
H(GetStdHandle) { return a[0] == (uint32_t)-10 ? 1 : a[0] == (uint32_t)-11 ? 2 : 3; }
H(SetStdHandle) { return 1; }
H(SetHandleCount) { return a[0]; }
H(GetFileType) { return a[0] <= 3 ? 2 : 1; }
H(GetEnvironmentStrings) { static char e[4] = {0}; return (uint32_t)e; }
H(GetEnvironmentStringsW) { static uint16_t e[4] = {0}; return (uint32_t)e; }
H(FreeEnvironmentStrings) { return 1; }
H(SetEnvironmentVariableA) { return 1; }
H(GetACP) { return 1252; }
H(GetOEMCP) { return 437; }
H(GetCPInfo) { uint8_t* p = P(1, uint8_t*); memset(p, 0, 18); p[0] = 1; p[4] = '?'; return 1; }
H(UnhandledExceptionFilter) {
  uint32_t* ep = P(0, uint32_t*); uint32_t* er = (uint32_t*)(uintptr_t)ep[0]; uint8_t* cx = (uint8_t*)(uintptr_t)ep[1];
  uint32_t* c = (uint32_t*)(cx + 0x74); // Xbox CONTEXT: edi esi ebx edx ecx eax ebp eip cs eflags esp
  HleLog("EXCEPTION code %08x at %08x (info %x %08x) edi %08x esi %08x ebx %08x edx %08x ecx %08x eax %08x ebp %08x eip %08x esp %08x",
         er[0], er[3], er[5], er[6], c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[10]);
  { uint32_t* sp = (uint32_t*)(uintptr_t)c[10]; if (sp) HleLog("stack: %08x %08x %08x %08x %08x %08x %08x %08x", sp[0], sp[1], sp[2], sp[3], sp[4], sp[5], sp[6], sp[7]); }
  return 1;
}
H(RtlUnwind) { HleLog("RtlUnwind called (unsupported)"); return 0; }
H(OutputDebugStringA) { HleLog("game: %s", P(0, const char*)); return 0; }
H(DebugBreak) { HleLog("DebugBreak"); return 0; }
H(ExitProcess) { extern void GoDashboard(void); HleLog("ExitProcess(%u)", a[0]); GoDashboard(); for (;;) Sleep(1000); return 0; }
H(TerminateProcess) { HleLog("TerminateProcess"); for (;;) Sleep(1000); return 0; }
H(GetComputerNameA) { strcpy(P(0, char*), "XBOX"); *P(1, uint32_t*) = 4; return 1; }
static int cdCheck; H(GetDriveTypeA) { cdCheck = 1; return 5; }  /* 1.0 disc check: a CD-ROM that cannot be written to */
H(GetVolumeInformationA) { if (a[1]) strcpy(P(1, char*), "racer100_0"); return 1; }
H(GetTimeZoneInformation) { memset(P(0, void*), 0, 172); return 0; }
H(FileTimeToLocalFileTime) { memcpy(P(1, void*), P(0, void*), 8); return 1; }
H(FileTimeToSystemTime) { memset(P(1, void*), 0, 16); P(1, uint16_t*)[0] = 2000; P(1, uint16_t*)[1] = 1; P(1, uint16_t*)[3] = 1; return 1; }
H(SetConsoleTextAttribute) { return 1; }
H(WriteConsoleA) { return 1; }
H(timeGetTime) { return GetTickCount(); }
H(InterlockedIncrement) { return __atomic_add_fetch(P(0, volatile int32_t*), 1, __ATOMIC_SEQ_CST); }
H(InterlockedDecrement) { return __atomic_sub_fetch(P(0, volatile int32_t*), 1, __ATOMIC_SEQ_CST); }

// ---------- kernel32: memory ----------
H(HeapCreate) { return 0x100; }
H(HeapDestroy) { return 1; }
unsigned long gfxHeapBytes, gfxHeapCalls;
static void BigNote(void* p);
H(HeapAlloc) { if (a[2] >= 262144) HleLog("bigalloc %u KB", a[2] / 1024); void* p = malloc(a[2] ? a[2] : 1); if (!p) HleLog("out of memory: %u", a[2]); else if (a[1] & 8) memset(p, 0, a[2]); if (a[2] >= 262144) BigNote(p); return (uint32_t)p; }
// Windows lets the movie library look at a large block for a moment after freeing it; here it would fault, so release those late.
static void* bigLive[64]; static void* bigLate[8]; static unsigned lateN;
static void BigNote(void* p) { for (int i = 0; i < 64; i++) if (!bigLive[i]) { bigLive[i] = p; return; } }
H(HeapFree) { void* p = P(2, void*); for (int i = 0; i < 64; i++) if (p && bigLive[i] == p) { bigLive[i] = 0; free(bigLate[lateN & 7]); bigLate[lateN++ & 7] = p; return 1; } free(p); return 1; }
H(HeapReAlloc) { return (uint32_t)realloc(P(2, void*), a[3]); }
H(VirtualAlloc) { return (uint32_t)VirtualAlloc(P(0, void*), a[1], a[2], a[3]); }
H(VirtualFree) { return VirtualFree(P(0, void*), a[1], a[2]); }

// ---------- kernel32: threads/sync/tls (nxdk implements these natively) ----------
H(GetLastError) { return GetLastError(); }
H(SetLastError) { SetLastError(a[0]); return 0; }
H(GetCurrentThreadId) { return GetCurrentThreadId(); }
H(TlsAlloc) { return TlsAlloc(); }
H(TlsGetValue) { return (uint32_t)TlsGetValue(a[0]); }
H(TlsSetValue) { return TlsSetValue(a[0], P(1, void*)); }
H(InitializeCriticalSection) { InitializeCriticalSection(P(0, CRITICAL_SECTION*)); return 0; }
H(EnterCriticalSection) { EnterCriticalSection(P(0, CRITICAL_SECTION*)); return 0; }
H(LeaveCriticalSection) { LeaveCriticalSection(P(0, CRITICAL_SECTION*)); return 0; }
H(DeleteCriticalSection) { DeleteCriticalSection(P(0, CRITICAL_SECTION*)); return 0; }
static unsigned resOpen, resClose, resEvent, resThread;
// The files the game holds open. A real console refuses some second opens of a held file, and the game's answer to any
// failed open is to loop for ever.
#define OPENMAX 64
static struct { HANDLE h; uint32_t access, share; char path[120]; int own; DWORD pos; } held[OPENMAX];
static HANDLE lastDup;   // duplicates share one file position, so each handle in such a group keeps its own
static void HeldAdd(HANDLE h, const char* path, uint32_t access, uint32_t share) {
  for (int i = 0; i < OPENMAX; i++) if (!held[i].h) { held[i].h = h; held[i].own = h == lastDup; held[i].pos = 0; lastDup = 0; held[i].access = access; held[i].share = share; snprintf(held[i].path, sizeof held[i].path, "%s", path); return; }
}
static void HeldDrop(HANDLE h) { for (int i = 0; i < OPENMAX; i++) if (held[i].h == h) { held[i].h = 0; return; } }
static HANDLE HeldReuse(const char* path) {   // last resort: hand out the handle we already have, rewound
  for (int i = 0; i < OPENMAX; i++) if (held[i].h && !_stricmp(held[i].path, path)) {
    if (!held[i].own) { held[i].pos = SetFilePointer(held[i].h, 0, NULL, FILE_CURRENT); held[i].own = 1; }
    HANDLE d = 0; if (!NT_SUCCESS(NtDuplicateObject(held[i].h, &d, 2 /* same access */))) return INVALID_HANDLE_VALUE;
    lastDup = d; SetFilePointer(d, 0, NULL, FILE_BEGIN); { static unsigned n; if (++n <= 5 || n % 500 == 0) HleLog("open: reusing held handle for %s (#%u)", path, n); } return d;
  }
  return INVALID_HANDLE_VALUE;
}
static int PosEnter(HANDLE h) {
  for (int i = 0; i < OPENMAX; i++) if (held[i].h == h) { if (!held[i].own) return -1; SetFilePointer(h, held[i].pos, NULL, FILE_BEGIN); return i; }
  return -1;
}
static void PosLeave(int i) { if (i >= 0) { DWORD e = GetLastError(); held[i].pos = SetFilePointer(held[i].h, 0, NULL, FILE_CURRENT); SetLastError(e); } }
static int HeldPath(const char* path) { for (int i = 0; i < OPENMAX; i++) if (held[i].h && !_stricmp(held[i].path, path)) return 1; return 0; }
static void HeldDump(const char* why) {
  for (int i = 0; i < OPENMAX; i++) if (held[i].h) HleLog("held (%s): a%x s%x %s", why, held[i].access, held[i].share, held[i].path);
}
H(CreateEventA) { resEvent++; return (uint32_t)CreateEventA(NULL, a[1], a[2], NULL); }
H(SetEvent) { return SetEvent(P(0, HANDLE)); }
H(WaitForSingleObject) { return WaitForSingleObject(P(0, HANDLE), a[1]); }
H(CloseHandle) { resClose++; if (a[0] <= 3) return 1; HeldDrop(P(0, HANDLE)); return CloseHandle(P(0, HANDLE)); }
H(CreateThread) { resThread++; return (uint32_t)CreateThread(NULL, a[1] ? a[1] : 0x100000, P(2, LPTHREAD_START_ROUTINE), P(3, void*), a[4], P(5, DWORD*)); }
H(SuspendThread) { return SuspendThread(P(0, HANDLE)); }
H(ResumeThread) { return ResumeThread(P(0, HANDLE)); }
H(TerminateThread) { HleLog("TerminateThread ignored"); return 1; }

// ---------- kernel32: files (relative paths resolve inside E:\Racer) ----------
H(CreateFileA) { char b[260]; if (cdCheck) { cdCheck = 0; if (a[1] == 0x40000000) { HleLog("cd check: write-create refused (%s)", FixPath(P(0, const char*), b, sizeof b)); return (uint32_t)INVALID_HANDLE_VALUE; } } fixWrite = (a[1] & 0x40000000u) != 0; const char* fp = FixPath(P(0, const char*), b, sizeof b); fixWrite = 0; uint32_t share = a[2] | FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;   // the console enforces share modes; the game reopens files it still holds
  static int dupTest = -1;   // D:\\dupheld.txt exercises the reuse path on hosts that do not enforce sharing
  static char save[260];   // the disc is read-only: anything the game writes goes to E:\\TPM
  if ((a[1] & 0x40000000u) && !_strnicmp(fp, "D:\\", 3)) { CreateDirectoryA("E:\\TPM", NULL); const char* leaf = strrchr(fp, '\\'); snprintf(save, sizeof save, "E:\\TPM\\%s", leaf + 1); fp = save; }
  if (dupTest < 0) { dupTest = GetFileAttributesA("D:\\dupheld.txt") != INVALID_FILE_ATTRIBUTES; }
  HANDLE hh = INVALID_HANDLE_VALUE;
  if (dupTest && !(a[1] & 0x40000000u) && HeldPath(fp)) hh = HeldReuse(fp);
  if (hh == INVALID_HANDLE_VALUE) hh = CreateFileA(fp, a[1], share, NULL, a[4], a[5], NULL);
  // Files the game unpacked itself (voice lines) live on the writable drive: fall back to E:\\TPM for reads.
  if (hh == INVALID_HANDLE_VALUE && !(a[1] & 0x40000000u) && !_strnicmp(fp, "D:\\", 3)) { const char* leaf = strrchr(fp, '\\'); static char alt[260]; snprintf(alt, sizeof alt, "E:\\TPM\\%s", leaf + 1); hh = CreateFileA(alt, a[1], share, NULL, a[4], a[5], NULL); if (hh != INVALID_HANDLE_VALUE) fp = alt; }
  // Transient kernel resource errors (1450 / sharing) must not end the game: its own error path is an endless loop. Retry for up to ~3 s.
  for (int retry = 0; hh == INVALID_HANDLE_VALUE && retry < 120; retry++) { DWORD e = GetLastError(); if (e == 2 || e == 3 || e == 5 || e == 123 || e == 206 || (e == 32 && HeldPath(fp))) break; if (retry == 0) HleLog("openretry e%u %s", (unsigned)e, fp); Sleep(25); hh = CreateFileA(fp, a[1], share, NULL, a[4], a[5], NULL); }
  if (hh == INVALID_HANDLE_VALUE && GetLastError() == 32) { static unsigned nd; if (++nd <= 3) HeldDump("refused"); if (!(a[1] & 0x40000000u)) hh = HeldReuse(fp); if (hh == INVALID_HANDLE_VALUE) SetLastError(32); }
  if (hh != INVALID_HANDLE_VALUE) { for (int i = 0; i < OPENMAX; i++) if (held[i].h && !_stricmp(held[i].path, fp)) { static unsigned n; if (++n <= 20) HleLog("open: second open of held %s (a%x s%x, asked a%x s%x)", fp, held[i].access, held[i].share, a[1], a[2]); break; } HeldAdd(hh, fp, a[1], share); }
  if (hh != INVALID_HANDLE_VALUE && ++resOpen % 50 == 0) HleLog("res: open %u close %u threads %u events %u", resOpen, resClose, resThread, resEvent); if (hh == INVALID_HANDLE_VALUE) { unsigned le = (unsigned)GetLastError(); size_t L = strlen(fp); HleLog("openfail e%u a%x d%u %s", le, a[1], a[4], L > 24 ? fp + L - 24 : fp); if (le != 2 && le != 3) { MM_STATISTICS ms; ms.Length = sizeof ms; unsigned av = MmQueryStatistics(&ms) >= 0 ? ms.AvailablePages * 4 : 0; HleLog("res: open %u close %u threads %u events %u avail %u KB heap %u KB", resOpen, resClose, resThread, resEvent, av, gfxHeapBytes / 1024); } } return (uint32_t)hh; }
H(ReadFile) { int i = PosEnter(P(0, HANDLE)); BOOL r = ReadFile(P(0, HANDLE), P(1, void*), a[2], P(3, DWORD*), NULL); PosLeave(i); return r; }
H(WriteFile) {
  if (a[0] <= 3) { if (P(3, DWORD*)) *P(3, DWORD*) = a[2]; return 1; }
  return WriteFile(P(0, HANDLE), P(1, void*), a[2], P(3, DWORD*), NULL);
}
H(SetFilePointer) { int i = PosEnter(P(0, HANDLE)); DWORD r = SetFilePointer(P(0, HANDLE), a[1], P(2, LONG*), a[3]); PosLeave(i); return r; }
H(SetEndOfFile) { return SetEndOfFile(P(0, HANDLE)); }
H(FlushFileBuffers) { return 1; }
H(DeleteFileA) { char b[260]; fixWrite = 1; const char* fp = FixPath(P(0, const char*), b, sizeof b); fixWrite = 0; return DeleteFileA(fp); }
H(CreateDirectoryA) { char b[260]; fixWrite = 1; const char* fp = FixPath(P(0, const char*), b, sizeof b); fixWrite = 0; return CreateDirectoryA(fp, NULL); }
H(RemoveDirectoryA) { char b[260]; return RemoveDirectoryA(FixPath(P(0, const char*), b, sizeof b)); }
H(SetFileAttributesA) { return 1; }
H(FindFirstFileA) { char b[260]; return (uint32_t)FindFirstFileA(FixPath(P(0, const char*), b, sizeof b), P(1, WIN32_FIND_DATAA*)); }
H(FindNextFileA) { return FindNextFileA(P(0, HANDLE), P(1, WIN32_FIND_DATAA*)); }
H(FindClose) { return FindClose(P(0, HANDLE)); }

// ---------- kernel32: strings/locale ----------
H(WideCharToMultiByte) {
  const uint16_t* w = P(2, const uint16_t*); int n = (int)a[3]; char* o = P(4, char*); int cap = a[5];
  if (n < 0) { n = 0; while (w[n]) n++; n++; }
  if (!cap) return n;
  if (n > cap) return 0;
  for (int i = 0; i < n; i++) o[i] = w[i] < 256 ? (char)w[i] : '?';
  return n;
}
H(MultiByteToWideChar) {
  const uint8_t* s = P(2, const uint8_t*); int n = (int)a[3]; uint16_t* o = P(4, uint16_t*); int cap = a[5];
  if (n < 0) n = strlen((const char*)s) + 1;
  if (!cap) return n;
  if (n > cap) return 0;
  for (int i = 0; i < n; i++) o[i] = s[i];
  return n;
}
static uint16_t ctype1(unsigned c) {
  uint16_t f = 0;
  if (c > 255) return 0;
  if (isupper(c)) f |= 1 | 0x100;
  if (islower(c)) f |= 2 | 0x100;
  if (isdigit(c)) f |= 4;
  if (isspace(c)) f |= 8;
  if (ispunct(c)) f |= 0x10;
  if (iscntrl(c)) f |= 0x20;
  if (c == ' ' || c == '\t') f |= 0x40;
  if (isxdigit(c)) f |= 0x80;
  return f;
}
H(GetStringTypeA) { const uint8_t* s = P(2, const uint8_t*); int n = a[3]; if (n < 0) n = strlen((const char*)s) + 1; for (int i = 0; i < n; i++) P(4, uint16_t*)[i] = ctype1(s[i]); return 1; }
H(GetStringTypeW) { const uint16_t* s = P(1, const uint16_t*); int n = a[2]; if (n < 0) { n = 0; while (s[n]) n++; n++; } for (int i = 0; i < n; i++) P(3, uint16_t*)[i] = ctype1(s[i]); return 1; }
H(GetLocaleInfoA) { return 0; }
H(GetLocaleInfoW) { return 0; }
H(LCMapStringA) {
  const uint8_t* s = P(2, const uint8_t*); int n = a[3]; uint8_t* o = P(4, uint8_t*); int cap = a[5];
  if (n < 0) n = strlen((const char*)s) + 1;
  if (!cap) return n; if (n > cap) return 0;
  for (int i = 0; i < n; i++) o[i] = (a[1] & 0x200) ? toupper(s[i]) : (a[1] & 0x100) ? tolower(s[i]) : s[i];
  return n;
}
H(LCMapStringW) {
  const uint16_t* s = P(2, const uint16_t*); int n = a[3]; uint16_t* o = P(4, uint16_t*); int cap = a[5];
  if (n < 0) { n = 0; while (s[n]) n++; n++; }
  if (!cap) return n; if (n > cap) return 0;
  for (int i = 0; i < n; i++) o[i] = s[i] < 128 ? ((a[1] & 0x200) ? toupper(s[i]) : (a[1] & 0x100) ? tolower(s[i]) : s[i]) : s[i];
  return n;
}
H(CompareStringA) {
  const uint8_t *x = P(2, const uint8_t*), *y = P(4, const uint8_t*); int nx = a[3], ny = a[5];
  if (nx < 0) nx = strlen((const char*)x); if (ny < 0) ny = strlen((const char*)y);
  for (int i = 0; i < nx && i < ny; i++) { int c = x[i], d = y[i]; if (a[1] & 1) { c = tolower(c); d = tolower(d); } if (c != d) return c < d ? 1 : 3; }
  return nx == ny ? 2 : nx < ny ? 1 : 3;
}
H(CompareStringW) {
  const uint16_t *x = P(2, const uint16_t*), *y = P(4, const uint16_t*); int nx = a[3], ny = a[5];
  if (nx < 0) { nx = 0; while (x[nx]) nx++; } if (ny < 0) { ny = 0; while (y[ny]) ny++; }
  for (int i = 0; i < nx && i < ny; i++) { int c = x[i], d = y[i]; if (a[1] & 1) { c = c < 128 ? tolower(c) : c; d = d < 128 ? tolower(d) : d; } if (c != d) return c < d ? 1 : 3; }
  return nx == ny ? 2 : nx < ny ? 1 : 3;
}

// ---------- advapi32 registry: report "not found" so the game uses defaults ----------
H(RegCreateKeyExA) { *P(8, uint32_t*) = 222; return 1; }
H(RegSetValueExA) { return 5; }
H(RegCloseKey) { return 0; }

// ---------- user32/gdi32: window system (no real windows on Xbox) ----------
H(GetSystemMetrics) { return a[0] == 0 ? 640 : a[0] == 1 ? 480 : 0; }
H(GetDesktopWindow) { return 0x1001; }
H(CreateWindowExA) { HleLog("CreateWindowExA(%s)", a[2] ? P(2, const char*) : "?"); return 0x1002; }
H(RegisterClassExA) { return 0xC001; }
H(LoadIconA) { return 0x2001; }
H(LoadCursorA) { return 0x2002; }
H(GetClientRect) { uint32_t* r = P(1, uint32_t*); r[0] = 0; r[1] = 0; r[2] = 640; r[3] = 480; return 1; }
H(GetWindowRect) { return h_GetClientRect(a); }
int gfxCurX = 320, gfxCurY = 240, gfxPadDX, gfxPadDY;
H(GetCursorPos) { P(0, int32_t*)[0] = gfxCurX + gfxPadDX; P(0, int32_t*)[1] = gfxCurY + gfxPadDY; return 1; }
H(ShowCursor) { return 0; }
H(ShowWindow) { return 1; } H(UpdateWindow) { return 1; } H(SetWindowPos) { return 1; } H(MoveWindow) { return 1; }
H(SetCursorPos) { gfxCurX = (int)a[0]; gfxCurY = (int)a[1]; return 1; } H(ClientToScreen) { return 1; } H(PostQuitMessage) { return 0; }
H(PeekMessageA) { return 0; }
H(GetMessageA) { Sleep(16); return 1; }
H(TranslateMessage) { return 0; } H(DispatchMessageA) { return 0; }
H(DefWindowProcA) { return 0; }
H(GetWindowLongA) { return 0; } H(SetWindowLongA) { return 0; }
H(FindWindowA) { return 0; }
H(MessageBoxA) { HleLog("MessageBox: %s", P(1, const char*)); return 1; }
H(GetStockObject) { return 0x3001; } H(SelectObject) { return 0; } H(DeleteObject) { return 1; }
H(SetBkMode) { return 0; } H(SetTextColor) { return 0; } H(CreateFontA) { return 0x3002; } H(TextOutA) { return 1; }
H(MapVirtualKeyA) { return 0; } H(GetKeyNameTextA) { return 0; }
H(CoInitialize) { return 0; } H(CoUninitialize) { return 0; }
H(CoCreateInstance) { return 0x80040154; } // REGDB_E_CLASSNOTREG
H(StringFromGUID2) { return 0; }
H(InitCommonControls) { return 0; }
H(GetFileVersionInfoSizeA) { if (a[1]) *P(1, uint32_t*) = 0; return 0; }
H(GetFileVersionInfoA) { return 0; } H(VerQueryValueA) { return 0; }

// wsprintfA is cdecl varargs: caller pops args; stub uses "ret 0".
H(wsprintfA) { return 0; }
H(SmushStartup) { return 1; }
H(SmushNop) { return 0; }
#include "tpm.inl"

typedef struct { const char* name; HleFn fn; } Handler;
#define E(n) { #n, h_##n }
static const Handler handlers[] = {
  E(GetVersion),E(GetCurrentProcess),
  TPM_HANDLERS6 TPM_HANDLERS5 TPM_HANDLERS4 TPM_HANDLERS TPM_HANDLERS2 TPM_HANDLERS3
  E(GetCommandLineA),E(GetModuleHandleA),E(GetModuleFileNameA),E(GetStartupInfoA),
  E(GetStdHandle),E(SetStdHandle),E(SetHandleCount),E(GetFileType),E(GetEnvironmentStrings),E(GetEnvironmentStringsW),
  {"FreeEnvironmentStringsA",h_FreeEnvironmentStrings},{"FreeEnvironmentStringsW",h_FreeEnvironmentStrings},
  E(SetEnvironmentVariableA),E(GetACP),E(GetOEMCP),E(GetCPInfo),E(UnhandledExceptionFilter),E(RtlUnwind),E(OutputDebugStringA),
  E(DebugBreak),E(ExitProcess),E(TerminateProcess),E(GetComputerNameA),E(GetDriveTypeA),E(GetVolumeInformationA),
  E(GetTimeZoneInformation),E(FileTimeToLocalFileTime),E(FileTimeToSystemTime),E(SetConsoleTextAttribute),E(WriteConsoleA),
  E(timeGetTime),E(InterlockedIncrement),E(InterlockedDecrement),E(LoadLibraryA),E(GetProcAddress),
  E(HeapCreate),E(HeapDestroy),E(HeapAlloc),E(HeapFree),E(HeapReAlloc),E(VirtualAlloc),E(VirtualFree),
  E(GetLastError),E(SetLastError),E(GetCurrentThreadId),E(TlsAlloc),E(TlsGetValue),E(TlsSetValue),
  E(InitializeCriticalSection),E(EnterCriticalSection),E(LeaveCriticalSection),E(DeleteCriticalSection),
  E(CreateEventA),E(SetEvent),E(WaitForSingleObject),E(CloseHandle),E(CreateThread),E(SuspendThread),E(ResumeThread),E(TerminateThread),
  E(CreateFileA),E(ReadFile),E(WriteFile),E(SetFilePointer),E(SetEndOfFile),E(FlushFileBuffers),E(DeleteFileA),E(CreateDirectoryA),
  E(RemoveDirectoryA),E(SetFileAttributesA),E(FindFirstFileA),E(FindNextFileA),E(FindClose),
  E(WideCharToMultiByte),E(MultiByteToWideChar),E(GetStringTypeA),E(GetStringTypeW),E(GetLocaleInfoA),E(GetLocaleInfoW),
  E(LCMapStringA),E(LCMapStringW),E(CompareStringA),E(CompareStringW),
  E(RegOpenKeyExA),E(RegCreateKeyExA),E(RegQueryValueExA),E(RegSetValueExA),E(RegCloseKey),
  E(GetSystemMetrics),E(GetDesktopWindow),E(CreateWindowExA),E(RegisterClassExA),E(LoadIconA),E(LoadCursorA),E(GetClientRect),
  E(GetWindowRect),E(GetCursorPos),E(ShowCursor),E(ShowWindow),E(UpdateWindow),E(SetWindowPos),E(MoveWindow),E(SetCursorPos),
  E(ClientToScreen),E(PostQuitMessage),E(PeekMessageA),E(GetMessageA),E(TranslateMessage),E(DispatchMessageA),E(DefWindowProcA),
  E(GetWindowLongA),E(SetWindowLongA),E(FindWindowA),E(MessageBoxA),E(GetStockObject),E(SelectObject),E(DeleteObject),
  E(SetBkMode),E(SetTextColor),E(CreateFontA),E(TextOutA),E(MapVirtualKeyA),E(GetKeyNameTextA),
  E(CoInitialize),E(CoUninitialize),E(CoCreateInstance),E(StringFromGUID2),{"#17",h_InitCommonControls},
  E(GetFileVersionInfoSizeA),E(GetFileVersionInfoA),E(VerQueryValueA),E(wsprintfA),E(SmushStartup),{"SmushPlay",h_SmushNop},{"SmushSetVolume",h_SmushNop},{"SmushShutdown",h_SmushNop},{"SmushGetFrameCount",h_SmushNop},
};

#include "imptable.h"
#define X(d, n, c) { d, n, c, NULL },
static HleEntry table[] = { IMP_TABLE };
const HleEntry* HleFind(const char* dll, const char* name) {
  for (unsigned i = 0; i < gfxImportCount; i++) if (!_stricmp(gfxImports[i].dll, dll) && !strcmp(gfxImports[i].name, name)) return &gfxImports[i];
  for (unsigned i = 0; i < sizeof table / sizeof table[0]; i++) {
    if (_stricmp(table[i].dll, dll) || strcmp(table[i].name, name)) continue;
    if (!table[i].fn) for (unsigned j = 0; j < sizeof handlers / sizeof handlers[0]; j++)
      if (!table[i].fn && !strcmp(handlers[j].name, name)) table[i].fn = handlers[j].fn;
    return &table[i];
  }
  return NULL;
}
