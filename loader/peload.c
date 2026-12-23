// Maps the game EXE and its own DLLs natively; Windows DLL imports become trap stubs.
#include "hle.h"
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void HleLog(const char* fmt, ...);
uint32_t g_imageBase;
#define MAX_IMPORTS 1024
static struct { char name[96]; const HleEntry* e; unsigned calls; } imports[MAX_IMPORTS];
static unsigned nimports, totalCalls; static const char* lastCall = "";
static struct { char name[32]; uint8_t* img; uint32_t entry; } mods[8]; static unsigned nmods;
static uint8_t* stubs;
#define MAX_DYN 4096
static struct { char label[48]; HleFn fn; unsigned calls; } dyn[MAX_DYN]; static unsigned ndyn; static uint8_t* dynStubs;

static uint32_t __attribute__((used)) Dispatch(int idx, uint32_t* a) {
  if (idx >= 0x10000) {   // a COM method
    unsigned i = idx - 0x10000, c = dyn[i].calls++; totalCalls++; lastCall = dyn[i].label;
    uint32_t r = dyn[i].fn(a);
    if (c < 3) HleLog("com %s(%x,%x,%x,%x)=%x", dyn[i].label, a[0], a[1], a[2], a[3], r);
    return r;
  }
  const HleEntry* e = imports[idx].e; unsigned n = imports[idx].calls++; totalCalls++; lastCall = imports[idx].name;
  uint32_t r = e && e->fn ? e->fn(a) : 0;
  if (n < 1) HleLog("%s(%x,%x)=%x%s", imports[idx].name, a[0], a[1], r, e && e->fn ? "" : " [STUB]");
  return r;
}
static void EmitStub(uint8_t* s, uint32_t idx, int nargs);
uint32_t MakeStub(const char* label, HleFn fn, int nargs) {
  if (!dynStubs) dynStubs = VirtualAlloc(NULL, MAX_DYN * 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
  for (unsigned i = 0; i < ndyn; i++) if (!strcmp(dyn[i].label, label)) return (uint32_t)(dynStubs + i * 32);
  if (ndyn >= MAX_DYN) return 0;
  snprintf(dyn[ndyn].label, sizeof dyn[ndyn].label, "%s", label); dyn[ndyn].fn = fn;
  EmitStub(dynStubs + ndyn * 32, 0x10000 + ndyn, nargs); ndyn++;
  return (uint32_t)(dynStubs + (ndyn - 1) * 32);
}
static void EmitStub(uint8_t* s, uint32_t idx, int nargs) {
  uint8_t code[] = {0x8D,0x44,0x24,0x04, 0x50, 0x68,0,0,0,0, 0xB8,0,0,0,0, 0xFF,0xD0, 0x83,0xC4,0x08, 0xC2,0,0};
  *(uint32_t*)(code + 6) = idx; *(uint32_t*)(code + 11) = (uint32_t)Dispatch; *(uint16_t*)(code + 21) = nargs * 4;
  memcpy(s, code, sizeof code);
}
static uint32_t rd32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t rd16(const uint8_t* p) { uint16_t v; memcpy(&v, p, 2); return v; }

uint32_t PeModule(const char* name) {
  const char* s = strrchr(name, '\\'); s = s ? s + 1 : name; size_t n = strcspn(s, ".");
  for (unsigned i = 0; i < nmods; i++) if (!_strnicmp(mods[i].name, s, n) && mods[i].name[n] == '.') return (uint32_t)mods[i].img;
  return 0;
}
uint32_t PeExport(uint32_t mod, const char* name) {
  uint8_t* img = (uint8_t*)mod; if (!img) return 0;
  uint8_t* opt = img + rd32(img + 0x3c) + 24; uint32_t rva = rd32(opt + 96); if (!rva) return 0;
  uint8_t* x = img + rva;
  uint32_t nn = rd32(x + 24), funcs = rd32(x + 28), names = rd32(x + 32), ords = rd32(x + 36);
  for (uint32_t i = 0; i < nn; i++) if (!strcmp((char*)img + rd32(img + names + 4 * i), name)) return (uint32_t)img + rd32(img + funcs + 4 * rd16(img + ords + 2 * i));
  return 0;
}

int PeLoadModule(const char* path) {
  HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
  if (f == INVALID_HANDLE_VALUE) { HleLog("cannot open %s (%lu)", path, GetLastError()); return -1; }
  DWORD fsz = GetFileSize(f, NULL), got = 0; uint8_t* file = malloc(fsz);
  if (file) ReadFile(f, file, fsz, &got, NULL);
  CloseHandle(f);
  if (got != fsz || fsz < 0x200) { HleLog("cannot read %s", path); return -1; }
  uint32_t pe = rd32(file + 0x3c); uint16_t nsec = rd16(file + pe + 6), optsz = rd16(file + pe + 20);
  const uint8_t* opt = file + pe + 24;
  uint32_t entry = rd32(opt + 16), base = rd32(opt + 28), size = rd32(opt + 56), hsz = rd32(opt + 60);
  int isExe = !(rd16(file + pe + 22) & 0x2000);
  PVOID addr = isExe ? (PVOID)base : NULL; SIZE_T sz = size;
  NTSTATUS st = NtAllocateVirtualMemory(&addr, 0, &sz, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
  if (!NT_SUCCESS(st)) { HleLog("map %s failed %08x", path, st); return -1; }
  uint8_t* img = addr; memset(img, 0, size); memcpy(img, file, hsz);
  const uint8_t* sh = opt + optsz;
  for (unsigned i = 0; i < nsec; i++, sh += 40) {
    uint32_t va = rd32(sh + 12), rawsz = rd32(sh + 16), raw = rd32(sh + 20);
    if (raw + rawsz <= fsz && va < size) memcpy(img + va, file + raw, va + rawsz <= size ? rawsz : size - va);
  }
  uint32_t delta = (uint32_t)img - base, rrva = rd32(img + pe + 24 + 136), rsz = rd32(img + pe + 24 + 140);
  if (delta) {
    if (!rrva) { HleLog("%s needs relocation and has none", path); return -1; }
    for (uint8_t *r = img + rrva, *end = r + rsz; r < end && rd32(r + 4); r += rd32(r + 4))
      for (uint8_t* e = r + 8; e < r + rd32(r + 4); e += 2) if ((rd16(e) >> 12) == 3) *(uint32_t*)(img + rd32(r) + (rd16(e) & 0xfff)) += delta;
  }
  if (!stubs) stubs = VirtualAlloc(NULL, MAX_IMPORTS * 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
  uint32_t imp = rd32(opt + 104); unsigned missing = 0;
  for (const uint8_t* d = img + imp; imp && rd32(d + 12); d += 20) {
    const char* dll = (const char*)img + rd32(d + 12); uint32_t mod = PeModule(dll);
    uint32_t oft = rd32(d) ? rd32(d) : rd32(d + 16), ft = rd32(d + 16);
    for (;; oft += 4, ft += 4) {
      uint32_t th = rd32(img + oft); if (!th) break;
      char nm[96]; if (th & 0x80000000) snprintf(nm, sizeof nm, "#%u", th & 0xffff); else snprintf(nm, sizeof nm, "%s", (const char*)img + th + 2);
      if (mod) { uint32_t x = PeExport(mod, nm); if (!x) { HleLog("export missing: %s!%s", dll, nm); missing++; } *(uint32_t*)(img + ft) = x; continue; }
      if (nimports >= MAX_IMPORTS) return -1;
      const HleEntry* e = HleFind(dll, nm);
      if (!e) { HleLog("no table entry for %s!%s", dll, nm); missing++; }
      snprintf(imports[nimports].name, 96, "%s", nm); imports[nimports].e = e;
      uint8_t* s = stubs + nimports * 32; EmitStub(s, nimports, e ? e->nargs : 0); *(uint32_t*)(img + ft) = (uint32_t)s; nimports++;
    }
  }
  const char* leaf = strrchr(path, '\\'); leaf = leaf ? leaf + 1 : path;
  snprintf(mods[nmods].name, sizeof mods[0].name, "%s", leaf); mods[nmods].img = img; mods[nmods].entry = entry ? (uint32_t)img + entry : 0; nmods++;
  if (isExe) g_imageBase = (uint32_t)img;
  HleLog("mapped %s at %08x size %x missing %u", leaf, (uint32_t)img, size, missing);
  free(file);
  return 0;
}

static DWORD WINAPI Guest(LPVOID u) {
  for (unsigned i = 0; i + 1 < nmods; i++) if (mods[i].entry) {
    int ok = ((int (__stdcall*)(void*, DWORD, void*))mods[i].entry)(mods[i].img, 1, NULL);
    HleLog("DllMain %s -> %d", mods[i].name, ok);
  }
  HleLog("starting WMAIN entry");
  ((void (*)(void))mods[nmods - 1].entry)();
  HleLog("WMAIN returned");
  return 0;
}
void PeRun(void) {   // the EXE must be the last module loaded
  HANDLE t = CreateThread(NULL, 1024 * 1024, Guest, NULL, 0, NULL);
  unsigned last = 0, quiet = 0;
  while (WaitForSingleObject(t, 2000) == WAIT_TIMEOUT) {
    { extern void NvLogGpuErrors(void); NvLogGpuErrors(); }
    { static unsigned tick, lastI[MAX_IMPORTS], lastD[MAX_DYN];
      if (++tick % 8 == 0) { char line[240]; int n = 0; line[0] = 0;
        for (unsigned i = 0; i < nimports; i++) if (imports[i].calls != lastI[i]) { if (n < 200) n += snprintf(line + n, sizeof line - n, "%s:%u ", imports[i].name, imports[i].calls - lastI[i]); lastI[i] = imports[i].calls; if (n > 180) { HleLog("hb %s", line); n = 0; } }
        for (unsigned i = 0; i < ndyn; i++) if (dyn[i].calls != lastD[i]) { n += snprintf(line + n, sizeof line - n, "%s:%u ", dyn[i].label, dyn[i].calls - lastD[i]); lastD[i] = dyn[i].calls; if (n > 180) { HleLog("hb %s", line); n = 0; } }
        HleLog("hb %s", line); } }
    if (totalCalls != last) { last = totalCalls; quiet = 0; } else if (++quiet == 3) HleLog("quiet: %u calls, last %s", totalCalls, lastCall);
  }
  HleLog("guest ended, %u calls", totalCalls);
}
