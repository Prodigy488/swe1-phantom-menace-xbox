// DirectDraw / Direct3D6 / DirectInput COM layer, ported from OpenSWE1R (GPLv2+, see gfx/LICENSE-OpenSWE1R.txt).
// The original handlers (gfx_port_body.inc, extracted mechanically from OpenSWE1R main.c) are compiled
// against a shim: guest memory == host memory, handler args come from the native stdcall frame, and the
// "push a callback call onto the emulated stack" trick is replayed as a real native stdcall call.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <inttypes.h>
#include <assert.h>
typedef unsigned int GLenum; typedef unsigned int GLuint; typedef int GLint; typedef int GLsizei; typedef float GLfloat; typedef float GLclampf;
#include "gfx/emulation.h"
#include "gfx/windows.h"
#include "gfx/d3d.h"
#include "gfx/ddraw.h"
#include "gfx/dinput.h"
#include "hle.h"
extern void HleLog(const char* fmt, ...);
#undef assert
#define assert(x) ((x) ? (void)0 : HleLog("ASSERT failed (line %d): %s", __LINE__, #x))
#define SDL_MAIN_HANDLED
#include <SDL.h>

extern void HleLog(const char* fmt, ...);
extern uint32_t MakeStub(const char* label, HleFn fn, int nargs);

// ---- GL-like shim over the software renderer (gfx_render.c) ----
enum { GL_ZERO = 0, GL_ONE = 1, GL_SRC_ALPHA = 0x302, GL_ONE_MINUS_SRC_ALPHA = 0x303, GL_BLEND = 0xBE2, GL_DEPTH_TEST = 0xB71,
  GL_SCISSOR_TEST = 0xC11, GL_DITHER = 0xBD0, GL_LEQUAL = 0x203, GL_TEXTURE0 = 0x84C0, GL_TEXTURE_2D = 0xDE1, GL_VIEWPORT = 0xBA2,
  GL_COLOR_BUFFER_BIT = 0x4000, GL_DEPTH_BUFFER_BIT = 0x100, GL_STENCIL_BUFFER_BIT = 0x400, GL_DEPTH_COMPONENT = 0x1902, GL_UNSIGNED_SHORT = 0x1403, GL_TRUE = 1 };
extern bool gfxBlend, gfxDepthTest, gfxScissor; extern int gfxVp[4], gfxScissorRect[4]; extern float gfxClearColor[4], gfxClearDepth;
unsigned GfxNewTex(void); void GfxBindTex(unsigned); void GfxClear(bool, bool); void GfxReadDepth(unsigned, unsigned, uint16_t*);
void GfxNoteLoad(unsigned src);
int GfxOwn(unsigned h, int d); void GfxQueueFree(unsigned h);
extern int gfxClampU, gfxClampV;
int GfxGetTexture(unsigned handle, uint8_t* dst, int pitch, int w, int h, int bpp);
void GfxSetTexture(unsigned handle, int w, int h, int pitch, int bpp, uint32_t amask, const uint8_t* src);
void GfxPresent(void);
void GfxDraw(unsigned primType, unsigned vertexFormat, uint32_t verts, unsigned vcount, uint32_t indices, unsigned icount);
static void glEnable(GLenum s) { if (s == GL_BLEND) gfxBlend = true; else if (s == GL_DEPTH_TEST) gfxDepthTest = true; else if (s == GL_SCISSOR_TEST) gfxScissor = true; }
static void glDisable(GLenum s) { if (s == GL_BLEND) gfxBlend = false; else if (s == GL_DEPTH_TEST) gfxDepthTest = false; else if (s == GL_SCISSOR_TEST) gfxScissor = false; }
#define glDepthFunc(x) ((void)0)
#define glDepthMask(x) ((void)0)
#define glClearStencil(x) ((void)0)
#define glActiveTexture(x) ((void)0)
#define glBindTexture(t, h) GfxBindTex(h)
static void glGenTextures(int n, GLuint* o) { for (int i = 0; i < n; i++) o[i] = GfxNewTex(); }
static void glClearColor(float r, float g, float b, float a) { gfxClearColor[0] = r; gfxClearColor[1] = g; gfxClearColor[2] = b; gfxClearColor[3] = a; }
static void glClearDepth(float z) { gfxClearDepth = z; }
static void glClear(unsigned m) { GfxClear(m & GL_COLOR_BUFFER_BIT, m & GL_DEPTH_BUFFER_BIT); }
static void glViewport(int x, int y, int w, int h) { gfxVp[0] = x; gfxVp[1] = y; gfxVp[2] = w; gfxVp[3] = h; }
static void glScissor(int x, int y, int w, int h) { gfxScissorRect[0] = x; gfxScissorRect[1] = 480 - (y + h); gfxScissorRect[2] = w; gfxScissorRect[3] = h; }
static void glGetIntegerv(GLenum p, GLint* o) { if (p == GL_VIEWPORT) for (int i = 0; i < 4; i++) o[i] = gfxVp[i]; }
#define glReadPixels(x, y, w, h, f, t, buf) GfxReadDepth(w, h, (uint16_t*)(buf))
#define sdlWindow 0
#define SDL_GL_SwapWindow(w) GfxPresent()

// ---- shim for the OpenSWE1R handler macros ----
static uint32_t clearEax = 0;
#define MAGIC_RET 0xFEEDF00Du
#define hacky_printf(...) ((void)0)
#define printf(...) ((void)0)
#define HACKY_IMPORT_BEGIN(_name) \
  static uint32_t Hook_ ## _name(uint32_t* a_) { \
    uint32_t* stack = a_ - 1; (void)stack; uint32_t eax = 0; uint32_t eip = 0; \
    uint32_t vbuf[48]; uint32_t esp = (uint32_t)(uintptr_t)(vbuf + 24); \
    uint32_t returnAddress = MAGIC_RET; (void)returnAddress; (void)esp; bool silent = false; (void)silent;
#define HACKY_IMPORT_END() \
    if (eip) { \
      uint32_t* w = (uint32_t*)(uintptr_t)esp; int n = 0; \
      while (w[1 + n] != MAGIC_RET && n < 12) n++; \
      uint32_t* g = w + 1; \
      typedef uint32_t (__attribute__((stdcall)) *F0)(void); \
      typedef uint32_t (__attribute__((stdcall)) *F1)(uint32_t); \
      typedef uint32_t (__attribute__((stdcall)) *F2)(uint32_t, uint32_t); \
      typedef uint32_t (__attribute__((stdcall)) *F3)(uint32_t, uint32_t, uint32_t); \
      typedef uint32_t (__attribute__((stdcall)) *F4)(uint32_t, uint32_t, uint32_t, uint32_t); \
      typedef uint32_t (__attribute__((stdcall)) *F5)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t); \
      typedef uint32_t (__attribute__((stdcall)) *F6)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t); \
      typedef uint32_t (__attribute__((stdcall)) *F7)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t); \
      switch (n) { \
        case 0: ((F0)(uintptr_t)eip)(); break; \
        case 1: ((F1)(uintptr_t)eip)(g[0]); break; \
        case 2: ((F2)(uintptr_t)eip)(g[0], g[1]); break; \
        case 3: ((F3)(uintptr_t)eip)(g[0], g[1], g[2]); break; \
        case 4: ((F4)(uintptr_t)eip)(g[0], g[1], g[2], g[3]); break; \
        case 5: ((F5)(uintptr_t)eip)(g[0], g[1], g[2], g[3], g[4]); break; \
        case 6: ((F6)(uintptr_t)eip)(g[0], g[1], g[2], g[3], g[4], g[5]); break; \
        case 7: ((F7)(uintptr_t)eip)(g[0], g[1], g[2], g[3], g[4], g[5], g[6]); break; \
        default: HleLog("callback with %d args unsupported", n); } \
    } \
    return eax; }
#define HACKY_COM_BEGIN(interface, slot) HACKY_IMPORT_BEGIN(interface ## __ ## slot)
#define HACKY_COM_END() HACKY_IMPORT_END()

// ---- interface creation: vtable of native stubs ----
typedef struct { const char* name; HleFn fn; int nargs; } GfxReg;
#define GFX_REG(n, c) { #n, Hook_ ## n, c },
// Hooks are declared below via the body; forward-declare through the table after the body.

static uint32_t UnknownSlot(uint32_t* a) { static int n; if (n++ < 60) HleLog("unhandled method (this %x), see the com line that follows", a[0]); return 0; }
static const GfxReg* GfxFind(const char* label);

Address CreateInterface(const char* name, unsigned int slotCount) {
  // vtables are shared per interface name: building one per object leaked thousands of stubs
  static struct { char name[48]; unsigned n; uint32_t* vt; } cache[32]; static int ncache;
  uint32_t* vt = NULL;
  for (int c = 0; c < ncache; c++) if (cache[c].n == slotCount && !strcmp(cache[c].name, name)) { vt = cache[c].vt; break; }
  if (!vt) {
    vt = (uint32_t*)calloc(slotCount, 4);
    for (unsigned i = 0; i < slotCount; i++) {
      char label[96]; snprintf(label, sizeof label, "%s__%u", name, i);
      const GfxReg* r = GfxFind(label);
      vt[i] = r ? MakeStub(label, r->fn, r->nargs) : MakeStub(label, UnknownSlot, 1);
    }
    if (ncache < 32) { strncpy(cache[ncache].name, name, 47); cache[ncache].n = slotCount; cache[ncache].vt = vt; ncache++; }
  }
  // thousands of surfaces and textures exist at once: size those to their structs (the rest keep the generous default)
  Address obj = Allocate(!strcmp(name, "IA3dSource") ? 64 : !strcmp(name, "IDirectDrawSurface4") ? 192 : (!strcmp(name, "IDirect3DTexture2") || !strcmp(name, "invalid")) ? 48 : 1000);
  *(uint32_t*)(uintptr_t)obj = (uint32_t)(uintptr_t)vt;
  return obj;
}

// render state mirrored from OpenSWE1R (stage 1: recorded only, no drawing yet)
int tex0Blend; bool depthMask = true; GLenum destBlend = GL_ONE_MINUS_SRC_ALPHA; GLenum srcBlend = GL_SRC_ALPHA; bool alphaTest; uint32_t fogColor; bool fogEnable;
int fogMode; float fogStart; float fogEnd; float projectionMatrix[16]; float clipScale[3]; float clipOffset[3];
unsigned long gfxDrawCalls, gfxVertices;
extern void GfxSetupState(unsigned primType);
static void PrintVertices(unsigned int f, Address a, unsigned int c) {}
#include "gfx_port_body.inc"
#include "a3d_body.inc"
#include "dplay_body.inc"

static void GuidStr(const uint8_t* g, char* s) {
  const uint32_t* d = (const uint32_t*)g; const uint16_t* w = (const uint16_t*)(g + 4);
  sprintf(s, "%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X", (unsigned)d[0], w[0], w[1], g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
}
HACKY_IMPORT_BEGIN(CoCreateInstance)
  char clsid[64], iid[64]; GuidStr((const uint8_t*)(uintptr_t)stack[1], clsid); GuidStr((const uint8_t*)(uintptr_t)stack[4], iid);
  const char* name = NULL;
  if (!strcmp(clsid, "2FE8F810-B2A5-11D0-A787-0000F803ABFC")) name = "IDirectPlayLobby3A";
  else if (!strcmp(clsid, "D7B70EE0-4340-11CF-B063-0020AFC2CD35")) name = "IDirectDraw4";
  else if (!strcmp(clsid, "92FA2C24-253C-11D2-90FB-006008A1F441")) name = "IA3d4";
  else if (!strcmp(clsid, "D1EB6D20-8923-11D0-9D97-00A0C90A43CB")) name = "IDirectPlay4";
  if (name) { *(Address*)Memory(stack[5]) = CreateInterface(name, 200); eax = 0; }
  else { HleLog("CoCreateInstance: unknown clsid %s", clsid); eax = 0x80040154; }
  esp += 5 * 4;
HACKY_IMPORT_END()

// Smush movie player: cdecl, stubs only
#undef printf
static const GfxReg gfxTable[] = {
#include "gfx_reg.inc"
#include "a3d_reg.inc"
#include "dplay_reg.inc"
};
static const GfxReg* GfxFind(const char* label) {
  for (unsigned i = 0; i < sizeof gfxTable / sizeof gfxTable[0]; i++) if (!strcmp(gfxTable[i].name, label)) return &gfxTable[i];
  return NULL;
}
const HleEntry gfxImports[] = {
  { "ole32.dll", "CoCreateInstance", 5, Hook_CoCreateInstance },
  { "DDRAW.dll", "DirectDrawCreate", 3, Hook_DirectDrawCreate },
  { "DDRAW.dll", "DirectDrawEnumerateA", 2, Hook_DirectDrawEnumerateA },
  { "DINPUT.dll", "DirectInputCreateA", 4, Hook_DirectInputCreateA },
};
const unsigned gfxImportCount = sizeof gfxImports / sizeof gfxImports[0];
