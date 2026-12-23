// The Phantom Menace on Xbox: loader spike. Logs to the screen and to E:\tpm-loader.log.
#include <hal/debug.h>
#include <hal/video.h>
#include <nxdk/mount.h>
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "hle.h"
static FILE* logf;
void HleLog(const char* fmt, ...) {
  char buf[256]; va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
  DbgPrint("%s\n", buf); { extern int pbActive; if (!pbActive) debugPrint("%.78s\n", buf); }
  if (logf) { fprintf(logf, "%s\n", buf); fflush(logf); }
}
int PeLoadModule(const char* path); void PeRun(void);
// hooks the shared graphics layer expects from its host
volatile unsigned long long gProfAudio;
void ProfReport(unsigned long long t) {}
void DbgMark(int n) {}
void DbgFill(unsigned c) {}
static DWORD WINAPI Tramp(LPVOID p) { ((void (*)(void))p)(); return 0; }
void RunAsync(void (*f)(void)) { HANDLE h = CreateThread(NULL, 0, Tramp, (LPVOID)f, 0, NULL); if (h) CloseHandle(h); }
void GfxInputInit(void);
int main(void) {
  XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);
  if (nxMountDrive('E', "\\Device\\Harddisk0\\Partition1\\")) logf = fopen("E:\\tpm-loader.log", "w");
  GfxInputInit();
  HleLog("Phantom Menace native loader spike");
  static const char* const files[] = { "D:\\GAMEDATA\\BIN\\IMUSE.DLL", "D:\\GAMEDATA\\BIN\\MSS32.DLL", "D:\\GAMEDATA\\BIN\\BINKW32.DLL", "D:\\GAMEDATA\\BIN\\WMAIN.EXE" };
  int ok = 1;
  for (int i = 0; i < 4 && ok; i++) ok = PeLoadModule(files[i]) == 0;
  if (ok) PeRun();
  HleLog("done");
  for (;;) Sleep(1000);
}
