
HACKY_IMPORT_BEGIN(DirectDrawCreate)
  hacky_printf("lpGUID 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("lplpDD 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("pUnkOuter 0x%" PRIX32 "\n", stack[3]);
  *(Address*)Memory(stack[2]) = CreateInterface("IDirectDraw4", 30);
  eax = 0; // DD_OK
  esp += 3 * 4;
HACKY_IMPORT_END()

// Smush

HACKY_IMPORT_BEGIN(SmushGetFrameCount)
  eax = 0; // int
  // cdecl
HACKY_IMPORT_END()

HACKY_IMPORT_BEGIN(SmushPlay)
  hacky_printf("filename 0x%" PRIX32 " ('%s')\n", stack[1], (char*)Memory(stack[1]));
  hacky_printf("arg2 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("arg3 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("arg4 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("arg5 0x%" PRIX32 "\n", stack[5]);
  hacky_printf("width %" PRIu32 "\n", stack[6]);
  hacky_printf("height %" PRIu32 "\n", stack[7]);
  hacky_printf("arg8 0x%" PRIX32 "\n", stack[8]);
  hacky_printf("arg9 0x%" PRIX32 "\n", stack[9]);
  hacky_printf("frameRenderCallback 0x%" PRIX32 "\n", stack[10]);
  hacky_printf("arg11 0x%" PRIX32 "\n", stack[11]);
  hacky_printf("arg12 0x%" PRIX32 "\n", stack[12]);
  hacky_printf("arg13 0x%" PRIX32 "\n", stack[13]);

  eax = 0; // int
  // cdecl
HACKY_IMPORT_END()

HACKY_IMPORT_BEGIN(SmushSetVolume)
  hacky_printf("volume 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // void
  // cdecl
HACKY_IMPORT_END()


HACKY_IMPORT_BEGIN(SmushShutdown)
  eax = 0; // void
  // cdecl
HACKY_IMPORT_END()

HACKY_IMPORT_BEGIN(SmushStartup)
  hacky_printf("hwnd 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("directSound 0x%" PRIX32 "\n", stack[2]);
  eax = 1; // int
  // cdecl
HACKY_IMPORT_END()




// IDirectPlayLobby3A 


// IDirectPlayLobby3A -> STDMETHOD_(ULONG,Release)       (THIS) PURE; //2
HACKY_COM_BEGIN(IDirectPlayLobby3A, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirectPlayLobby3A -> STDMETHOD(GetConnectionSettings)(THIS_ DWORD, LPVOID, LPDWORD) PURE; //8
HACKY_COM_BEGIN(IDirectPlayLobby3A, 8)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);
  *(uint32_t*)Memory(stack[4]) = 1000; //FIXME: Return proper size (revolt.exe assumes this is a certain minimum size and operates on it directly without checking)
  //      eax = 0; // HRESULT -> non-negative means success
  //HACK: Return NOTLOBBIED (?) which revolt thinks is fine = lobby already created?!
  eax = 0x8877042e;
  esp += 4 * 4;
HACKY_COM_END()

// IDirectPlayLobby3A -> STDMETHOD(RegisterApplication)  (THIS_ DWORD, LPVOID) PURE; //16
HACKY_COM_BEGIN(IDirectPlayLobby3A, 16)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  eax = 0; // HRESULT -> non-negative means success
  esp += 3 * 4;
HACKY_COM_END()








// IID_IDirectDraw4


// IID_IDirectDraw4 -> STDMETHOD(QueryInterface) (THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE; // 0
HACKY_COM_BEGIN(IDirectDraw4, 0)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("riid 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("ppvObj 0x%" PRIX32 "\n", stack[3]);
  const API(IID)* iid = (const API(IID)*)Memory(stack[2]);

  char iidString[1024];
  sprintf(iidString, "%08" PRIX32 "-%04" PRIX16 "-%04" PRIX16 "-%02" PRIX8 "%02" PRIX8 "-%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8,
          iid->Data1, iid->Data2, iid->Data3,
          iid->Data4[0], iid->Data4[1], iid->Data4[2], iid->Data4[3],
          iid->Data4[4], iid->Data4[5], iid->Data4[6], iid->Data4[7]);
  printf("  (read iid: {%s})\n", iidString);

  char name[32];  

  if (!strcmp(iidString, "B3A6F3E0-2B43-11CF-A2DE-00AA00B93356")) {   // DirectDraw2: the same leading slots
    strcpy(name, "IDirectDraw4");
  } else if (!strcmp(iidString, "9C59509A-39BD-11D1-8C4A-00C04FD930C5")) {
    strcpy(name, "IDirectDraw4");
  } else if (!strcmp(iidString, "BB223240-E72B-11D0-A9B4-00AA00C0993E")) {
    strcpy(name, "IDirect3D3");
  } else {
    HleLog("QueryInterface: unknown iid %s", iidString); name[0] = 0;
  }

  *(Address*)Memory(stack[3]) = name[0] ? CreateInterface(name, 30) : 0;
  eax = name[0] ? 0 : 0x80004002; // E_NOINTERFACE
  esp += 3 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD_(ULONG,Release) (THIS) PURE; // 2
HACKY_COM_BEGIN(IDirectDraw4, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(CreatePalette)(THIS_ DWORD, LPPALETTEENTRY, LPDIRECTDRAWPALETTE FAR*, IUnknown FAR * ) PURE; // 5
HACKY_COM_BEGIN(IDirectDraw4, 5)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("d 0x%" PRIX32 "\n", stack[5]);
  *(Address*)Memory(stack[4]) = CreateInterface("IDirectDrawPalette", 10);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 5 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(CreateSurface)(THIS_  LPDDSURFACEDESC2, LPDIRECTDRAWSURFACE4 FAR *, IUnknown FAR *) PURE; // 6

// ---- 2D surfaces: what the game writes with the CPU or blits (movies, menus) is kept in memory and drawn at the flip
static Address backSurf; static int fbDirty;
#define IS_TEX(su) ((su)->desc.ddsCaps.dwCaps & API(DDSCAPS_TEXTURE))
#define IS_Z(su) ((su)->desc.ddsCaps.dwCaps & API(DDSCAPS_ZBUFFER))
static void Fmt565(API(DDPIXELFORMAT)* f) { memset(f, 0, sizeof *f); f->dwSize = sizeof *f; f->dwFlags = 0x40; f->dwRGBBitCount = 16; f->dwRBitMask = 0xF800; f->dwGBitMask = 0x07E0; f->dwBBitMask = 0x001F; }
static void Screenish(API(DirectDrawSurface4)* su, unsigned w, unsigned h) {
  su->desc.dwSize = sizeof su->desc; su->desc.dwWidth = w; su->desc.dwHeight = h; su->desc.lPitch = w * 2; su->desc.dwFlags |= 0x100f; Fmt565(&su->desc.ddpfPixelFormat);
}
static uint16_t* Pixels(API(DirectDrawSurface4)* su) {
  if (!su->desc.lpSurface) su->desc.lpSurface = Allocate(su->desc.dwHeight * su->desc.lPitch);
  return (uint16_t*)Memory(su->desc.lpSurface);
}
extern int tpmInGame, tpmSceneDraws; static int tpm2D;
static int lastFlipDraws = 1000, colourCleared;
static void Draw2D(void) {
  if (!backSurf) return;
  tpm2D = 1;
  API(DirectDrawSurface4)* b = Memory(backSurf); extern void Gfx2D(const void*, int, int, int, const short*, int);
  extern unsigned gfxPaintSerial;
  // Menus draw their small text with the 3D chip over the CPU-drawn art. Only the first paste of a picture covers the whole
  // screen; later ones repaint just the blocks the CPU changed since, so that text survives.
  static uint16_t* shadow; static unsigned serial; static short rects[40 * 30 * 4];
  int w = b->desc.dwWidth, h = b->desc.dwHeight, pitch = b->desc.lPitch; const uint8_t* px = (const uint8_t*)Pixels(b);
  fbDirty = 0;
  if (w <= 0 || h <= 0 || w > 640 || h > 480) return;
  if (!shadow) shadow = malloc(640 * 480 * 2);
  int full = !shadow || serial != gfxPaintSerial, n = 0;
  if (!full) for (int ty = 0; ty < h; ty += 16) for (int tx = 0; tx < w; tx += 16) {
    int tw = w - tx < 16 ? w - tx : 16, th = h - ty < 16 ? h - ty : 16, changed = 0;
    for (int y = ty; y < ty + th && !changed; y++) changed = memcmp(px + y * pitch + tx * 2, shadow + y * w + tx, tw * 2) != 0;
    if (!changed) continue;
    if (n && rects[n * 4 - 3] == ty && rects[n * 4 - 2] == tx) rects[n * 4 - 2] = (short)(tx + tw);
    else { short* r = rects + n * 4; r[0] = (short)tx; r[1] = (short)ty; r[2] = (short)(tx + tw); r[3] = (short)(ty + th); n++; }
  }
  if (full) { rects[0] = rects[1] = 0; rects[2] = (short)w; rects[3] = (short)h; n = 1; }
  if (!n) return;
  Gfx2D(px, w, h, pitch, rects, n); serial = gfxPaintSerial;
  if (shadow) for (int y = 0; y < h; y++) memcpy(shadow + y * w, px + y * pitch, w * 2);
}
// nearest-neighbour 16-bit copy between surfaces; NULL rectangles mean the whole surface
static void Copy2D(Address dst, const int32_t* dr, Address src, const int32_t* sr, int keyed) {
  API(DirectDrawSurface4)* d = Memory(dst); API(DirectDrawSurface4)* q = Memory(src);
  if (IS_TEX(d) || IS_TEX(q) || IS_Z(d) || IS_Z(q) || d->desc.lPitch < 2 || q->desc.lPitch < 2) return;
  int dx = 0, dy = 0, dw = d->desc.dwWidth, dh = d->desc.dwHeight, sx = 0, sy = 0, sw = q->desc.dwWidth, sh = q->desc.dwHeight;
  if (dr) { dx = dr[0]; dy = dr[1]; dw = dr[2] - dr[0]; dh = dr[3] - dr[1]; }
  if (sr) { sx = sr[0]; sy = sr[1]; sw = sr[2] - sr[0]; sh = sr[3] - sr[1]; }
  if (dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0) return;
  uint8_t* dp = (uint8_t*)Pixels(d); const uint8_t* qp = (const uint8_t*)Pixels(q);
  for (int y = 0; y < dh; y++) {
    int ty = dy + y, fy = sy + y * sh / dh; if (ty < 0 || ty >= (int)d->desc.dwHeight || fy < 0 || fy >= (int)q->desc.dwHeight) continue;
    uint16_t* o = (uint16_t*)(dp + ty * d->desc.lPitch); const uint16_t* i = (const uint16_t*)(qp + fy * q->desc.lPitch);
    if (!keyed && sw == dw && dx >= 0 && sx >= 0 && dx + dw <= (int)d->desc.dwWidth && sx + sw <= (int)q->desc.dwWidth) { memcpy(o + dx, i + sx, dw * 2); continue; }
    for (int x = 0; x < dw; x++) { int tx = dx + x, fx = sx + x * sw / dw; if (tx >= 0 && tx < (int)d->desc.dwWidth && fx >= 0 && fx < (int)q->desc.dwWidth && (!keyed || i[fx])) o[tx] = i[fx]; }
  }
}
static void Show(Address dst) {   // a blit or unlock that lands on the screen itself
  API(DirectDrawSurface4)* d = Memory(dst);
  if (d->desc.ddsCaps.dwCaps & 0x200) { if (backSurf && dst != backSurf) { API(DirectDrawSurface4)* b = Memory(backSurf); Copy2D(backSurf, 0, dst, 0, 0); } Draw2D(); SDL_GL_SwapWindow(sdlWindow); }
  else if (dst == backSurf) Draw2D();   // paste it where it happens in the frame, so later 3D draws stay on top
}

// ---- surface reference tracking (frees GPU textures when the game has dropped every reference)
static struct { Address s; int r; } sref[16384]; static int nsref;
static int SrefFind(Address s) { for (int i = nsref - 1; i >= 0; i--) if (sref[i].s == s) return i; return -1; }
void SrefStats(void) { int c[4] = {0,0,0,0}; for (int i = 0; i < nsref; i++) c[sref[i].r <= 1 ? 1 : sref[i].r == 2 ? 2 : 3]++; HleLog("sref: live %d r1 %d r2 %d r3+ %d", nsref, c[1], c[2], c[3]); }
static void SrefAdd(Address s) { if (nsref < 16384) { sref[nsref].s = s; sref[nsref].r = 1; nsref++; } }
static void SrefRef(Address s, int d) {
  int i = SrefFind(s); if (i < 0) return; sref[i].r += d;
  if (sref[i].r <= 0) {
    API(DirectDrawSurface4)* su = (API(DirectDrawSurface4)*)Memory(s);
    sref[i] = sref[--nsref];
    if (su->texture) { API(Direct3DTexture2)* tx = (API(Direct3DTexture2)*)Memory(su->texture); unsigned h = tx->handle; if (GfxOwn(h, -1) == 0) GfxQueueFree(h); }
    // The surface and texture objects themselves go too (they used to leak, a few MB per race). Freed late, through a ring,
    // so a stray late touch by the game still finds valid memory.
    { static Address ring[4096]; static unsigned rp; Address old[3] = { su->texture, s, 0 };
      if (su->desc.lpSurface && su->desc.lpSurface != 0x01010101) { old[2] = su->desc.lpSurface; su->desc.lpSurface = 0; }
      for (int k = 0; k < 3; k++) if (old[k]) { if (ring[rp]) Free(ring[rp]); ring[rp] = old[k]; rp = (rp + 1) & 4095; } }
  }
}
HACKY_COM_BEGIN(IDirectDraw4, 6)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);

  { API(DDSURFACEDESC2)* d0 = (API(DDSURFACEDESC2)*)Memory(stack[2]); extern int GfxVidMemFull(void);
    if ((d0->ddsCaps.dwCaps & API(DDSCAPS_TEXTURE)) && (d0->ddsCaps.dwCaps & 0x4000) && GfxVidMemFull()) {   // video-memory texture while over budget
      *(Address*)Memory(stack[3]) = 0; eax = 0x8876017C; esp += 4 * 4; goto cs_done; } }
  Address surfaceAddress = CreateInterface("IDirectDrawSurface4", 50);
  API(DirectDrawSurface4)* surface = (API(DirectDrawSurface4)*)Memory(surfaceAddress);

  *(Address*)Memory(stack[3]) = surfaceAddress;

  API(DDSURFACEDESC2)* desc = (API(DDSURFACEDESC2)*)Memory(stack[2]);

  printf("dwSize = %" PRIu32 "\n", desc->dwSize);
  printf("dwFlags = 0x%08" PRIX32 "\n", desc->dwFlags);
  printf("ddsCaps.dwCaps = 0x%08" PRIX32 "\n", desc->ddsCaps.dwCaps);
  printf("dwWidth = %" PRIu32 "\n", desc->dwWidth);
  printf("dwHeight = %" PRIu32 "\n", desc->dwHeight);

  printf("ddpfPixelFormat.dwSize = %" PRIu32 "\n", desc->ddpfPixelFormat.dwSize);
  printf("ddpfPixelFormat.dwFlags = 0x%08" PRIX32 "\n", desc->ddpfPixelFormat.dwFlags);

  printf("ddpfPixelFormat.dwRGBBitCount = %" PRIu32 "\n", desc->ddpfPixelFormat.dwRGBBitCount);
  printf("ddpfPixelFormat.dwRBitMask =        0x%08" PRIX32 "\n", desc->ddpfPixelFormat.dwRBitMask);
  printf("ddpfPixelFormat.dwGBitMask =        0x%08" PRIX32 "\n", desc->ddpfPixelFormat.dwGBitMask);
  printf("ddpfPixelFormat.dwBBitMask =        0x%08" PRIX32 "\n", desc->ddpfPixelFormat.dwBBitMask);
  printf("ddpfPixelFormat.dwRGBAlphaBitMask = 0x%08" PRIX32 "\n", desc->ddpfPixelFormat.dwRGBAlphaBitMask);


  memcpy(&surface->desc, desc, sizeof(API(DDSURFACEDESC2)));

enum {
  API(DDSD_PITCH) = 0x00000008l
};

  surface->desc.dwFlags = API(DDSD_PITCH);
  surface->desc.lPitch = surface->desc.dwWidth * desc->ddpfPixelFormat.dwRGBBitCount / 8;
  surface->desc.lpSurface = 0;
  if (desc->ddsCaps.dwCaps & 0x200) Screenish(surface, 640, 480);                                   // primary
  else if (!(desc->ddsCaps.dwCaps & (API(DDSCAPS_TEXTURE) | API(DDSCAPS_ZBUFFER))) && !desc->ddpfPixelFormat.dwRGBBitCount) Screenish(surface, surface->desc.dwWidth, surface->desc.dwHeight);

  if (desc->ddsCaps.dwCaps & API(DDSCAPS_TEXTURE)) {
    // FIXME: Delay this until the interface is queried the first time?!
    surface->texture = CreateInterface("IDirect3DTexture2", 20);
    API(Direct3DTexture2)* texture = (API(Direct3DTexture2)*)Memory(surface->texture);
    texture->surface = surfaceAddress;
    glGenTextures(1, &texture->handle);
    printf("GL handle is %d\n", texture->handle);
    GfxOwn(texture->handle, 1); SrefAdd(surfaceAddress);
  } else {
    //FIXME: only added to catch bugs, null pointer should work
    surface->texture = CreateInterface("invalid", 50);

    //FIXME: WTF is this shit?!
    API(Direct3DTexture2)* texture = (API(Direct3DTexture2)*)Memory(surface->texture);
    glGenTextures(1, &texture->handle);
    //assert(false);
  }

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 4 * 4;
cs_done: ;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(EnumDisplayModes)( THIS_ DWORD, LPDDSURFACEDESC2, LPVOID, LPDDENUMMODESCALLBACK2 ) PURE; // 8
HACKY_COM_BEGIN(IDirectDraw4, 8)
  hacky_printf("EnumDisplayModes\n");
  uint32_t a = stack[2];
  uint32_t b = stack[3];
  uint32_t c = stack[4];
  Address d = stack[5];
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("d 0x%" PRIX32 "\n", d);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 5 * 4;
  // Push a call to the callback onto the stack.. this is some ugly hack..

  // Convention is PASCAL

  esp -= 4;
  *(uint32_t*)Memory(esp) = returnAddress;

  {
    esp -= 4;
    *(uint32_t*)Memory(esp) = c; // user pointer

    esp -= 4;
    Address descAddress = Allocate(sizeof(API(DDSURFACEDESC2)));
    API(DDSURFACEDESC2)* desc = Memory(descAddress);
    desc->ddpfPixelFormat.dwFlags = API(DDPF_RGB);
    desc->dwSize = sizeof(API(DDSURFACEDESC2));
    desc->dwFlags = 0x1 | 0x2 | 0x4 | 0x1000; // DDSD_CAPS|HEIGHT|WIDTH|PIXELFORMAT
    desc->ddpfPixelFormat.dwSize = sizeof(API(DDPIXELFORMAT));
    desc->ddpfPixelFormat.dwRGBBitCount = 16;
    desc->ddpfPixelFormat.dwRBitMask = 0xF800; // RGB565
    desc->ddpfPixelFormat.dwGBitMask = 0x07E0;
    desc->ddpfPixelFormat.dwBBitMask = 0x001F;
    desc->dwWidth = 640;
    desc->dwHeight = 480;
    desc->lpSurface = 0x01010101;
    *(uint32_t*)Memory(esp) = descAddress; // API(DDSURFACEDESC2)*

    // Emulate the call
    esp -= 4;
    *(uint32_t*)Memory(esp) = clearEax; // Return to clear eax
    eip = d;
    printf("  Callback at 0x%" PRIX32 "\n", eip);
    //FIXME: Add a hook which returns 0
  }
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(FlipToGDISurface)(THIS) PURE; // 10
HACKY_COM_BEGIN(IDirectDraw4, 10)
  hacky_printf("FlipToGDISurface\n");
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);

  SDL_GL_SwapWindow(sdlWindow);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(GetCaps)( THIS_ LPDDCAPS, LPDDCAPS) PURE; // 11
HACKY_COM_BEGIN(IDirectDraw4, 11)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]); // HAL
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]); // SW

//FIXME: !!!!!!!!! Set some caps?!

// (+8) & 0x80000 ? 0 : 1; // #define DDCAPS2_CANRENDERWINDOWED 0x00080000
// (+4) & 1 ? 1 : 0; // #define DDCAPS_3D 0x00000001
// (+64)
// (+60)

#if 1
  API(DDCAPS)* halCaps = Memory(stack[2]);
  API(DDCAPS)* swCaps = Memory(stack[3]);

  printf("halCaps is %d bytes (known: %d bytes)\n", halCaps->dwSize, sizeof(API(DDCAPS)));

  halCaps->dwCaps = API(DDCAPS_3D) | API(DDCAPS_BLTDEPTHFILL) | 0x40 /* BLT */ | 0x40000 /* stretch */ | 0x4000000 /* colour fill */;
  halCaps->dwCaps2 = API(DDCAPS2_CANRENDERWINDOWED);

  halCaps->dwVidMemTotal = 16*1024*1024; // 16MiB VRAM free :)
  halCaps->dwVidMemFree = 12*1024*1024; // 12MiB VRAM free :(
  
#endif

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(Initialize)(THIS_ GUID FAR *) PURE; // 18
HACKY_COM_BEGIN(IDirectDraw4, 18)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 ->    STDMETHOD(RestoreDisplayMode)(THIS) PURE; // 19
HACKY_COM_BEGIN(IDirectDraw4, 19)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(SetCooperativeLevel)(THIS_ HWND, DWORD) PURE; // 20
HACKY_COM_BEGIN(IDirectDraw4, 20)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(SetDisplayMode)(THIS_ DWORD, DWORD,DWORD, DWORD, DWORD) PURE; // 21
HACKY_COM_BEGIN(IDirectDraw4, 21)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("d 0x%" PRIX32 "\n", stack[5]);
  hacky_printf("e 0x%" PRIX32 "\n", stack[6]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 6 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(GetAvailableVidMem)(THIS_ LPDDSCAPS2, LPDWORD, LPDWORD) PURE; // 23
HACKY_COM_BEGIN(IDirectDraw4, 23)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);
  { extern unsigned nvTexBytes, nvTexBudget; unsigned tot = nvTexBudget ? nvTexBudget : 12u << 20, fr = nvTexBytes < tot ? tot - nvTexBytes : 0;
    static unsigned n; if (++n <= 12 || n % 500 == 0) HleLog("vidmem query #%u: total %u KB free %u KB", n, tot / 1024, fr / 1024);
    if (stack[3]) *(uint32_t*)Memory(stack[3]) = tot;
    if (stack[4]) *(uint32_t*)Memory(stack[4]) = fr; }
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 4 * 4;
HACKY_COM_END()

// IID_IDirectDraw4 -> STDMETHOD(GetDeviceIdentifier)(THIS_ LPDDDEVICEIDENTIFIER, DWORD ) PURE; // 27
HACKY_COM_BEGIN(IDirectDraw4, 27)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()








// IDirectDrawSurface4

// IDirectDrawSurface4 -> STDMETHOD(QueryInterface) (THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE; // 0
HACKY_COM_BEGIN(IDirectDrawSurface4, 0)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  API(DirectDrawSurface4)* this = (API(DirectDrawSurface4)*)Memory(stack[1]);
  const API(IID)* iid = (const API(IID)*)Memory(stack[2]);
  printf("  (read iid: {%08" PRIX32 "-%04" PRIX16 "-%04" PRIX16 "-%02" PRIX8 "%02" PRIX8 "-%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "})\n",
         iid->Data1, iid->Data2, iid->Data3,
         iid->Data4[0], iid->Data4[1], iid->Data4[2], iid->Data4[3],
         iid->Data4[4], iid->Data4[5], iid->Data4[6], iid->Data4[7]);
  if (iid->Data1 == 0x93281502) { //FIXME: Check for full GUID (Direct3DTexture2)
    printf("Returning texture 0x%" PRIX32 "\n", this->texture);
    *(Address*)Memory(stack[3]) = this->texture; SrefRef(stack[1], 1);
  } else {
    assert(false);
  }
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD_(ULONG,AddRef) (THIS)  PURE; // 1
HACKY_COM_BEGIN(IDirectDrawSurface4, 1)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  SrefRef(stack[1], 1);
  eax = 1; // New reference count
  esp += 1 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD_(ULONG,Release)       (THIS) PURE; //2
HACKY_COM_BEGIN(IDirectDrawSurface4, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  SrefRef(stack[1], -1);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(AddAttachedSurface)(THIS_ LPDIRECTDRAWSURFACE4) PURE; // 3
HACKY_COM_BEGIN(IDirectDrawSurface4, 3)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(Blt)(THIS_ LPRECT,LPDIRECTDRAWSURFACE4, LPRECT,DWORD, LPDDBLTFX) PURE; // 5
HACKY_COM_BEGIN(IDirectDrawSurface4, 5)
  API(DirectDrawSurface4)* this = (API(DirectDrawSurface4)*)Memory(stack[1]);
  uint32_t src = stack[3], flags = stack[5]; API(DDBLTFX)* bltfx = Memory(stack[6]);
  if (flags & API(DDBLT_COLORFILL)) {
    if (!IS_TEX(this) && !IS_Z(this) && this->desc.lPitch >= 2 && (this->desc.lpSurface || stack[1] == backSurf)) {
      uint16_t* p = Pixels(this); for (unsigned n = this->desc.dwHeight * this->desc.lPitch / 2; n--;) *p++ = (uint16_t)bltfx->dwFillColor; }
    if (stack[1] == backSurf || (this->desc.ddsCaps.dwCaps & 0x200)) {
      glClearColor(((bltfx->dwFillColor >> 11) & 0x1F) / 31.0f, ((bltfx->dwFillColor >> 5) & 0x3F) / 63.0f, (bltfx->dwFillColor & 0x1F) / 31.0f, 255.0f);
      glClear(GL_COLOR_BUFFER_BIT); fbDirty = 0; }
  } else if (flags & API(DDBLT_DEPTHFILL)) {
    glDepthMask(GL_TRUE); glClearDepth(1.0f); glClear(GL_DEPTH_BUFFER_BIT);
  } else if (src) {
    Copy2D(stack[1], Memory(stack[2]), src, Memory(stack[4]), (flags & 0x8000) != 0); Show(stack[1]);
  }
  eax = 0;
  esp += 6 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(DeleteAttachedSurface)(THIS_ DWORD,LPDIRECTDRAWSURFACE4) PURE; // 8
HACKY_COM_BEGIN(IDirectDrawSurface4, 8)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(Flip)(THIS_ LPDIRECTDRAWSURFACE4, DWORD) PURE; // 11
HACKY_COM_BEGIN(IDirectDrawSurface4, 7)
  if (stack[4]) {
    API(DirectDrawSurface4)* q = Memory(stack[4]); const int32_t* sr = Memory(stack[5]);
    int w = sr ? sr[2] - sr[0] : (int)q->desc.dwWidth, h = sr ? sr[3] - sr[1] : (int)q->desc.dwHeight;
    int32_t dr[4] = { (int)stack[2], (int)stack[3], (int)stack[2] + w, (int)stack[3] + h };
    Copy2D(stack[1], dr, stack[4], sr, (stack[6] & 1) != 0); Show(stack[1]);
  }
  eax = 0;
  esp += 6 * 4;
HACKY_COM_END()

HACKY_COM_BEGIN(IDirectDrawSurface4, 21)
  Fmt565((API(DDPIXELFORMAT)*)Memory(stack[2])); eax = 0; esp += 2 * 4;
HACKY_COM_END()

HACKY_COM_BEGIN(IDirectDrawSurface4, 29)
  eax = 0; esp += 3 * 4;
HACKY_COM_END()

HACKY_COM_BEGIN(IDirectDrawSurface4, 11)
  { extern int tpmInGame, tpmSceneDraws; if (fbDirty) Draw2D(); tpmInGame = !tpm2D && tpmSceneDraws > 40; lastFlipDraws = tpmSceneDraws; colourCleared = 0; tpm2D = 0; tpmSceneDraws = 0; }
  if (fbDirty) Draw2D();
  hacky_printf("Flip\n");
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);

  SDL_GL_SwapWindow(sdlWindow);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(GetAttachedSurface)(THIS_ LPDDSCAPS2, LPDIRECTDRAWSURFACE4 FAR *) PURE; // 12
HACKY_COM_BEGIN(IDirectDrawSurface4, 12)
  //FIXME: Don't allow this to run unlimited times, it wastes memory like crazy.
  //       Instead, do it properly..
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  API(DDSCAPS2)* caps = (API(DDSCAPS2)*)Memory(stack[2]);

  printf("dwCaps = 0x%08" PRIX32 "\n", caps->dwCaps);

  if (caps->dwCaps & API(DDSCAPS_MIPMAP)) {
    //FIXME: This is probably BAD!
    printf("Redirecting to itself\n");
    *(Address*)Memory(stack[3]) = stack[1];
  } else {
    printf("Creating new dummy surface\n");
    Address surfaceAddress = CreateInterface("IDirectDrawSurface4", 50);
    API(DirectDrawSurface4)* surface = (API(DirectDrawSurface4)*)Memory(surfaceAddress);
    memset(&surface->desc, 0x00, sizeof(surface->desc));

    Screenish(surface, 640, 480); surface->desc.ddsCaps.dwCaps = 0x4 | 0x2000; backSurf = surfaceAddress;   // back buffer

    surface->texture = 0;
    *(Address*)Memory(stack[3]) = surfaceAddress;
  }
  //FIXME: Used to retrieve surface for mipmaps?!
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(GetDC)(THIS_ HDC FAR *) PURE; // 17
HACKY_COM_BEGIN(IDirectDrawSurface4, 17)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);

  API(DirectDrawSurface4)* this = (API(DirectDrawSurface4)*)Memory(stack[1]);
  if (this->texture != 0) {
    API(Direct3DTexture2)* texture = (API(Direct3DTexture2)*)Memory(this->texture);
    printf("Returning GL tex handle %d\n", texture->handle);
    *(Address*)Memory(stack[2]) = texture->handle;
  } else {
    printf("Invalid GL tex handle\n");
    *(Address*)Memory(stack[2]) = 0;
  }

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(GetSurfaceDesc)(THIS_ LPDDSURFACEDESC2) PURE; // 22
HACKY_COM_BEGIN(IDirectDrawSurface4, 22)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);

  API(DDSURFACEDESC2)* desc = (API(DDSURFACEDESC2)*)Memory(stack[2]);
  { API(DirectDrawSurface4)* su = (API(DirectDrawSurface4)*)Memory(stack[1]); memcpy(desc, &su->desc, sizeof *desc); desc->dwSize = sizeof *desc; }
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(Lock)(THIS_ LPRECT,LPDDSURFACEDESC2,DWORD,HANDLE) PURE; // 25
HACKY_COM_BEGIN(IDirectDrawSurface4, 25)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("d 0x%" PRIX32 "\n", stack[5]);

  API(DirectDrawSurface4)* this = (API(DirectDrawSurface4)*)Memory(stack[1]);

  assert(stack[2] == 0);
  assert(stack[5] == 0);

  //Hack: Part 1: check if we already have this surface in RAM
  if (this->desc.lpSurface == 0) {
    this->desc.lpSurface = Allocate(this->desc.dwHeight * this->desc.lPitch);
    memset(Memory(this->desc.lpSurface), IS_TEX(this) ? 0x77 : 0, this->desc.dwHeight * this->desc.lPitch);
    // The game read-modify-writes textures (e.g. sets alpha bits), so restore the pixels we kept in the renderer.
    if (this->texture != 0) { API(Direct3DTexture2)* tx = (API(Direct3DTexture2)*)Memory(this->texture); if (!GfxGetTexture(tx->handle, (uint8_t*)Memory(this->desc.lpSurface), this->desc.lPitch, this->desc.dwWidth, this->desc.dwHeight, this->desc.ddpfPixelFormat.dwRGBBitCount)) { } }
  }


  if (this->desc.ddsCaps.dwCaps & API(DDSCAPS_ZBUFFER)) {
    assert(this->desc.lPitch == 2 * this->desc.dwWidth);

    uint8_t* pixel_buffer = Memory(this->desc.lpSurface);
    glReadPixels(0, 0, this->desc.dwWidth, this->desc.dwHeight, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, pixel_buffer);

    // Reserve a buffer for swapping lines during image flipping
    static size_t line_buffer_size = 0;
    static uint8_t* line_buffer = NULL;
    size_t line_size = this->desc.dwWidth * 2;
    if (line_size > line_buffer_size) {
      line_buffer = realloc(line_buffer, line_size);
      line_buffer_size = line_size;
    }

    // Do the vertical flip
    for(unsigned int i = 0; i < this->desc.dwHeight / 2; i++) {
      uint8_t* line_a = &pixel_buffer[this->desc.lPitch * i];
      uint8_t* line_b = &pixel_buffer[this->desc.lPitch * (this->desc.dwHeight - 1 - i)];
      memcpy(line_buffer, line_a, line_size);
      memcpy(line_a, line_b, line_size);
      memcpy(line_b, line_buffer, line_size);
    }

  }


  API(DDSURFACEDESC2)* desc = Memory(stack[3]);
  memcpy(desc, &this->desc, sizeof(API(DDSURFACEDESC2)));
  
  printf("%d x %d (pitch: %d); bpp = %d; at 0x%08X\n", desc->dwWidth, desc->dwHeight, desc->lPitch, desc->ddpfPixelFormat.dwRGBBitCount, desc->lpSurface);
#if 0
  desc->dwWidth = 16;
  desc->dwHeight = 16;
  desc->lPitch = desc->dwWidth * 4; // 2 = number of bytes per pixel
#endif



  eax = 0; // FIXME: No idea what this expects to return..
  esp += 5 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(ReleaseDC)(THIS_ HDC) PURE; // 26
HACKY_COM_BEGIN(IDirectDrawSurface4, 26)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()

// IDirectDrawSurface4 -> STDMETHOD(Unlock)(THIS_ LPRECT) PURE; // 32
HACKY_COM_BEGIN(IDirectDrawSurface4, 32)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);

  assert(stack[2] == 0);

  API(DirectDrawSurface4)* this = (API(DirectDrawSurface4)*)Memory(stack[1]);

  API(DDSURFACEDESC2)* desc = &this->desc;

  API(Direct3DTexture2)* texture = (API(Direct3DTexture2)*)Memory(this->texture);

  if (!IS_TEX(this)) {   // plain memory: keep the pixels, and show them if this is the screen
    if (!IS_Z(this)) Show(stack[1]);
    eax = 0; esp += 2 * 4; goto unlock_done; }

  // Depth locks are readbacks. Never convert their contents into a color texture.
  if (!(desc->ddsCaps.dwCaps & API(DDSCAPS_ZBUFFER)) && this->texture && texture && desc->lpSurface && desc->lpSurface != 0x01010101) {
    GfxSetTexture(texture->handle, desc->dwWidth, desc->dwHeight, desc->lPitch, desc->ddpfPixelFormat.dwRGBBitCount, desc->ddpfPixelFormat.dwRGBAlphaBitMask, (const uint8_t*)(uintptr_t)desc->lpSurface);
    Free(desc->lpSurface);
    desc->lpSurface = 0;
  }

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
unlock_done: ;
HACKY_COM_END()



// IDirectDrawPalette -> STDMETHOD_(ULONG,Release)(THIS) PURE; // 2
HACKY_COM_BEGIN(IDirectDrawPalette, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()










// IDirect3D3 -> STDMETHOD_(ULONG,Release)(THIS) PURE; // 2
HACKY_COM_BEGIN(IDirect3D3, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirect3D3 -> STDMETHOD(EnumDevices)(THIS_ LPD3DENUMDEVICESCALLBACK,LPVOID) PURE; // 3
HACKY_COM_BEGIN(IDirect3D3, 3)
  hacky_printf("EnumDevices\n");
  uint32_t a = stack[2];
  uint32_t b = stack[3];
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", a);
  hacky_printf("b 0x%" PRIX32 "\n", b);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
  // Push a call to the callback onto the stack.. this is some ugly hack..

  // Convention not specified -> stdcall?!

  esp -= 4;
  *(uint32_t*)Memory(esp) = returnAddress;

  {
    esp -= 4;
    *(uint32_t*)Memory(esp) = b; // lpContext

    Address desc_addr = Allocate(sizeof(API(D3DDEVICEDESC)));
    API(D3DDEVICEDESC)* desc = (API(D3DDEVICEDESC)*)Memory(desc_addr);
    memset(desc, 0x00, sizeof(API(D3DDEVICEDESC)));
    desc->dwSize = sizeof(API(D3DDEVICEDESC));
    desc->dwFlags = 0xFFFFFFFF;

    desc->dwDeviceZBufferBitDepth = 16;

enum {
  API(D3DPTEXTURECAPS_PERSPECTIVE) =   0x00000001L,
  API(D3DPTEXTURECAPS_ALPHA) =         0x00000004L,
  API(D3DPTEXTURECAPS_TRANSPARENCY) =  0x00000008L
};


    desc->dpcTriCaps.dwTextureCaps = 0;
    desc->dpcTriCaps.dwTextureCaps |= API(D3DPTEXTURECAPS_PERSPECTIVE);
    desc->dpcTriCaps.dwTextureCaps |= API(D3DPTEXTURECAPS_ALPHA);
    desc->dpcTriCaps.dwTextureCaps |= API(D3DPTEXTURECAPS_TRANSPARENCY);

enum {
  API(D3DPSHADECAPS_ALPHAGOURAUDBLEND) = 0x00004000L
};

    desc->dpcTriCaps.dwShadeCaps = 0;
    desc->dpcTriCaps.dwShadeCaps |= API(D3DPSHADECAPS_ALPHAGOURAUDBLEND);

enum {
  API(D3DPTBLENDCAPS_MODULATEALPHA) = 0x00000008L
};

    desc->dpcTriCaps.dwTextureBlendCaps = 0;    
    desc->dpcTriCaps.dwTextureBlendCaps |= API(D3DPTBLENDCAPS_MODULATEALPHA);

    desc->dwMaxVertexCount = 0xFFFF;

    desc->dwMinTextureWidth = 1;
    desc->dwMinTextureHeight = 1;
    desc->dwMaxTextureWidth = 2048;
    desc->dwMaxTextureHeight = 2048;

    // Sith-engine std3D also checks colour model, render depth and the rest of the triangle caps
    desc->dcmColorModel = 2;                       // D3DCOLOR_RGB
    desc->dwDevCaps = 0x80000 | 0x400 | 0x200 | 0x100 | 0x40 | 0x10 | 0x1;
    desc->dwDeviceRenderBitDepth = 0x400;          // DDBD_16
    desc->dwDeviceZBufferBitDepth = 0x400;
    { API(D3DPRIMCAPS)* t = &desc->dpcTriCaps; t->dwSize = sizeof *t;
      t->dwMiscCaps = t->dwRasterCaps = t->dwZCmpCaps = t->dwSrcBlendCaps = t->dwDestBlendCaps = t->dwAlphaCmpCaps = 0xFFFF;
      t->dwShadeCaps = 0xFFFFF; t->dwTextureCaps = 0x1 | 0x2 | 0x4 | 0x8; t->dwTextureFilterCaps = 0x3F; t->dwTextureBlendCaps = 0xFF; t->dwTextureAddressCaps = 0x1F; }

    esp -= 4;
    *(uint32_t*)Memory(esp) = desc_addr; // LPD3DDEVICEDESC

    esp -= 4;
    *(uint32_t*)Memory(esp) = desc_addr; // LPD3DDEVICEDESC

    esp -= 4;
    Address lpDeviceName = Allocate(200);
    sprintf((char*)Memory(lpDeviceName), "%s", "OpenSWE1R D3D");
    *(uint32_t*)Memory(esp) = lpDeviceName;

    // Used to identifty drawing device
    esp -= 4;
    Address lpDeviceDescription = Allocate(200);
    sprintf((char*)Memory(lpDeviceDescription), "%s", "OpenSWE1R D3D");
    *(uint32_t*)Memory(esp) = lpDeviceDescription;

    // Used as parameter in Direct Draw `Initialize`
    esp -= 4;
    Address guid_addr = Allocate(sizeof(API(IID)));
    API(IID)* guid = (API(IID)*)Memory(guid_addr);
API(IID)* iid = guid;

// IDirect3DHALDevice
iid->Data1 = 0x84E63DE0;
iid->Data2 = 0x46AA;
iid->Data3 = 0x11CF;
iid->Data4[0] = 0x81;
iid->Data4[1] = 0x6F;
iid->Data4[2] = 0x00;
iid->Data4[3] = 0x00;
iid->Data4[4] = 0xC0;
iid->Data4[5] = 0x20;
iid->Data4[6] = 0x15;
iid->Data4[7] = 0x6E;
  printf("\n\n\n\n\n\n\n  (planned iid: {%08" PRIX32 "-%04" PRIX16 "-%04" PRIX16 "-%02" PRIX8 "%02" PRIX8 "-%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "})\n\n\n\n\n\n",
     iid->Data1, iid->Data2, iid->Data3,
     iid->Data4[0], iid->Data4[1], iid->Data4[2], iid->Data4[3],
     iid->Data4[4], iid->Data4[5], iid->Data4[6], iid->Data4[7]);
    *(uint32_t*)Memory(esp) = guid_addr; // lpGUID

    // Emulate the call
    esp -= 4;
    *(uint32_t*)Memory(esp) = clearEax; // Return to clear eax
    eip = a;
    printf("  Callback at 0x%" PRIX32 "\n", eip);
    //FIXME: Add a hook which returns 0
  }
HACKY_COM_END()


// IDirect3D3 -> STDMETHOD(CreateViewport)(THIS_ LPDIRECT3DVIEWPORT3*,LPUNKNOWN) PURE; // 6
HACKY_COM_BEGIN(IDirect3D3, 6)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  *(Address*)Memory(stack[2]) = CreateInterface("IDirect3DViewport3", 200);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirect3D3 -> STDMETHOD(CreateDevice)(THIS_ REFCLSID,LPDIRECTDRAWSURFACE4,LPDIRECT3DDEVICE3*,LPUNKNOWN) PURE; // 8
HACKY_COM_BEGIN(IDirect3D3, 8)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("d 0x%" PRIX32 "\n", stack[5]);
  *(Address*)Memory(stack[4]) = CreateInterface("IDirect3DDevice3", 200);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 5 * 4;
HACKY_COM_END()

// IDirect3D3 -> STDMETHOD(EnumZBufferFormats)(THIS_ REFCLSID,LPD3DENUMPIXELFORMATSCALLBACK,LPVOID) PURE; // 10
HACKY_COM_BEGIN(IDirect3D3, 10)
  hacky_printf("EnumZBufferFormats\n");
  uint32_t b = stack[3];
  uint32_t c = stack[4];
  printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", b);
  hacky_printf("c 0x%" PRIX32 "\n", c);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 4 * 4;
  // Push a call to the callback onto the stack.. this is some ugly hack..

  // Convention not specified -> stdcall?!

  esp -= 4;
  *(uint32_t*)Memory(esp) = returnAddress;

  {
    Address formatAddress = Allocate(sizeof(API(DDPIXELFORMAT)));
    API(DDPIXELFORMAT)* format = (API(DDPIXELFORMAT)*)Memory(formatAddress);
    format->dwSize = sizeof(API(DDPIXELFORMAT));
    format->dwFlags = 0x400; // DDPF_ZBUFFER;
    format->dwZBufferBitDepth = 16;

    esp -= 4;
    *(uint32_t*)Memory(esp) = c; // user pointer
    esp -= 4;
    *(uint32_t*)Memory(esp) = formatAddress; // API(DDPIXELFORMAT)*

    // Emulate the call
    esp -= 4;
    *(uint32_t*)Memory(esp) = clearEax; // Return to clear eax
    eip = b;
    printf("  Callback at 0x%" PRIX32 "\n", eip);
    //FIXME: Add a hook which returns 0
  }
HACKY_COM_END()















// IDirect3DDevice3 -> STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID * ppvObj) PURE; // 0
HACKY_COM_BEGIN(IDirect3DDevice3, 0)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  API(DirectDrawSurface4)* this = (API(DirectDrawSurface4)*)Memory(stack[1]);
  const API(IID)* iid = (const API(IID)*)Memory(stack[2]);
  printf("  (read iid: {%08" PRIX32 "-%04" PRIX16 "-%04" PRIX16 "-%02" PRIX8 "%02" PRIX8 "-%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "})\n",
     iid->Data1, iid->Data2, iid->Data3,
     iid->Data4[0], iid->Data4[1], iid->Data4[2], iid->Data4[3],
     iid->Data4[4], iid->Data4[5], iid->Data4[6], iid->Data4[7]);
  #if 0
  if (iid->Data1 == 0x93281502) { //FIXME: Check for full GUID (Direct3DTexture2)
  printf("Returning texture 0x%" PRIX32 "\n", this->texture);
  *(Address*)Memory(stack[3]) = this->texture;
  } else {
  assert(false);
  }
  #endif
  assert(false);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD_(ULONG,Release)       (THIS) PURE; //2
HACKY_COM_BEGIN(IDirect3DDevice3, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(GetCaps)(THIS_ LPD3DDEVICEDESC,LPD3DDEVICEDESC) PURE; // 3
HACKY_COM_BEGIN(IDirect3DDevice3, 3)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);

  API(D3DDEVICEDESC)* desc = (API(D3DDEVICEDESC)*)Memory(stack[2]);
  uint32_t size = desc->dwSize;
  memset(desc, 0x00, size);
  desc->dwSize = size;
  desc->dpcTriCaps.dwTextureBlendCaps = 0;
  desc->dpcTriCaps.dwTextureBlendCaps |= API(D3DPTBLENDCAPS_MODULATEALPHA);

  desc->dpcTriCaps.dwTextureBlendCaps = 0;
  desc->dpcTriCaps.dwRasterCaps |= API(D3DPRASTERCAPS_FOGTABLE);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(AddViewport)(THIS_ LPDIRECT3DVIEWPORT3) PURE; // 5
HACKY_COM_BEGIN(IDirect3DDevice3, 5)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(EnumTextureFormats)(THIS_ LPD3DENUMPIXELFORMATSCALLBACK,LPVOID) PURE; // 8
HACKY_COM_BEGIN(IDirect3DDevice3, 8)
  // EnumTextureFormats(this, callback, ctx): call callback(DDPIXELFORMAT*, ctx) natively for each format.
  {
    typedef uint32_t (__attribute__((stdcall)) *EnumFmtCb)(void*, void*);
    EnumFmtCb cb = (EnumFmtCb)(uintptr_t)stack[2]; void* ctx = (void*)(uintptr_t)stack[3];
    // RGB565 matters: the game converts its palette textures (the characters among them) to the display's kind of format,
    // plain 16-bit RGB. Without it, it settled on 32-bit, never built its colour table and drew them blank.
    static API(DDPIXELFORMAT) fmts[4];
    memset(fmts, 0, sizeof fmts);
    for (int i = 0; i < 4; i++) { fmts[i].dwSize = sizeof(API(DDPIXELFORMAT)); fmts[i].dwFlags = API(DDPF_RGB) | API(DDPF_ALPHAPIXELS); fmts[i].dwRGBBitCount = 16; }
    fmts[0].dwRBitMask = 0x00FF0000; fmts[0].dwGBitMask = 0x0000FF00; fmts[0].dwBBitMask = 0x000000FF; fmts[0].dwRGBAlphaBitMask = 0xFF000000; fmts[0].dwRGBBitCount = 32;
    fmts[1].dwRBitMask = 0x7C00; fmts[1].dwGBitMask = 0x03E0; fmts[1].dwBBitMask = 0x001F; fmts[1].dwRGBAlphaBitMask = 0x8000;
    fmts[2].dwRBitMask = 0x0F00; fmts[2].dwGBitMask = 0x00F0; fmts[2].dwBBitMask = 0x000F; fmts[2].dwRGBAlphaBitMask = 0xF000;
    fmts[3].dwRBitMask = 0xF800; fmts[3].dwGBitMask = 0x07E0; fmts[3].dwBBitMask = 0x001F; fmts[3].dwFlags = API(DDPF_RGB);
    for (int i = 0; i < 4; i++) cb(&fmts[i], ctx);
  }
  eax = 0;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(BeginScene)(THIS) PURE; // 9
HACKY_COM_BEGIN(IDirect3DDevice3, 9)
  if (fbDirty) Draw2D();   // CPU-drawn background goes underneath the 3D scene
  // The loading screen draws only its text and bar, expecting the art to still be on screen. Our buffers each hold a different
  // old picture (flicker), so put the art back under any such small frame the game did not clear.
  else if (!colourCleared && lastFlipDraws <= 40) Draw2D();
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(EndScene)(THIS) PURE; // 10
HACKY_COM_BEGIN(IDirect3DDevice3, 10)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(SetCurrentViewport)(THIS_ LPDIRECT3DVIEWPORT3) PURE; // 12
HACKY_COM_BEGIN(IDirect3DDevice3, 12)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()

static void glSet(GLenum state, bool set) {
  if (set) {
    glEnable(state);
  } else {
    glDisable(state);
  }
}

GLenum mapBlend(API(D3DBLEND) blend) {   // D3DBLEND_ZERO(1)..SRCALPHASAT(11) -> GL/NV2A factor codes
  static const unsigned short f[] = { 0, 0, 1, 0x300, 0x301, 0x302, 0x303, 0x304, 0x305, 0x306, 0x307, 0x308 };
  { static unsigned seen; if ((unsigned)blend < 32 && !(seen >> blend & 1)) { seen |= 1u << blend; HleLog("blend factor %u used", (unsigned)blend); } }
  return (unsigned)blend < 12 ? f[blend] : 1;
}

// IDirect3DDevice3 -> STDMETHOD(SetRenderState)(THIS_ D3DRENDERSTATETYPE,DWORD) PURE; // 22
HACKY_COM_BEGIN(IDirect3DDevice3, 22)
  silent = false;
  if (!silent) {
    hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
    hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
    hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  }
  uint32_t a = stack[2];
  uint32_t b = stack[3];
  switch(a) {
    case API(D3DRENDERSTATE_TEXTUREHANDLE):
      assert(b == 0); // Texture handle for legacy interfaces (Texture,Texture2)
      // FIXME
      break;

    case API(D3DRENDERSTATE_ANTIALIAS):
      assert(b == API(D3DANTIALIAS_NONE)); // D3DANTIALIASMODE
      // FIXME
      break;

    case API(D3DRENDERSTATE_TEXTUREPERSPECTIVE):
      assert(b == 1); // TRUE for perspective correction
      // FIXME
      break;

    case API(D3DRENDERSTATE_ZENABLE):
      assert(b <= 1); // D3DZB_FALSE/TRUE
      glSet(GL_DEPTH_TEST, b);
      break;

    case API(D3DRENDERSTATE_FILLMODE):
      assert(b == API(D3DFILL_SOLID)); // D3DFILLMODE
      // FIXME
      break;

    case API(D3DRENDERSTATE_SHADEMODE):
      assert(b == API(D3DSHADE_GOURAUD)); // D3DSHADEMODE
      // FIXME
      break;

    case API(D3DRENDERSTATE_MONOENABLE):
      assert(b == 0); // TRUE to enable mono rasterization
      // FIXME
      break;

    case API(D3DRENDERSTATE_ZWRITEENABLE):
      assert((b == 0) || (b == 1)); // TRUE to enable z writes
      depthMask = b;
      break;

    case API(D3DRENDERSTATE_ALPHATESTENABLE):
      assert(b == 1); // TRUE to enable alpha tests
      alphaTest = b;
      break;

    case API(D3DRENDERSTATE_TEXTUREMIN):
      // FIXME
      break;

    case API(D3DRENDERSTATE_SRCBLEND):
      srcBlend = mapBlend(b);
      break;

    case API(D3DRENDERSTATE_DESTBLEND):
      destBlend = mapBlend(b);
      break;

    case API(D3DRENDERSTATE_TEXTUREMAPBLEND):
      assert((b == API(D3DTBLEND_MODULATE)) || (b == API(D3DTBLEND_MODULATEALPHA))); // D3DTEXTUREBLEND
      tex0Blend = b;
      break;

    case API(D3DRENDERSTATE_CULLMODE):
      assert(b == API(D3DCULL_NONE)); // D3DCULL
      // FIXME
      break;

    case API(D3DRENDERSTATE_ZFUNC):
      { extern unsigned gfxZFunc; if (b >= 1 && b <= 8) gfxZFunc = 0x1ffu + b; }
      glDepthFunc(GL_LEQUAL);
      break;

    case API(D3DRENDERSTATE_ALPHAFUNC):
      assert(b == API(D3DCMP_NOTEQUAL)); // D3DCMPFUNC
      // FIXME
      break;

    case API(D3DRENDERSTATE_DITHERENABLE):
      assert(b == 1); // TRUE to enable dithering
      glSet(GL_DITHER, b);
      break;

    case API(D3DRENDERSTATE_ALPHABLENDENABLE):
      assert((b == 0) || (b == 1)); // TRUE to enable alpha blending
      glSet(GL_BLEND, b);
      break;

    case API(D3DRENDERSTATE_FOGENABLE):
      assert((b == 0) || (b == 1)); // TRUE to enable fog blending
      fogEnable = b;
      break;

    case API(D3DRENDERSTATE_SPECULARENABLE):
      assert(b == 0); // TRUE to enable specular
      // FIXME
      break;

    case API(D3DRENDERSTATE_SUBPIXEL):
      assert(b == 1); // TRUE to enable subpixel correction
      // FIXME
      break;

    case API(D3DRENDERSTATE_STIPPLEDALPHA):
      assert((b == 0) || (b == 1)); // TRUE to enable stippled alpha (RGB device only)
      // FIXME
      break;

    case API(D3DRENDERSTATE_FOGCOLOR):
      // D3DCOLOR
      fogColor = b;
      break;

    case API(D3DRENDERSTATE_FOGTABLEMODE):
      assert((b == API(D3DFOG_NONE)) || (b == API(D3DFOG_LINEAR))); // D3DFOGMODE
      fogMode = b;
      break;

    case API(D3DRENDERSTATE_FOGTABLESTART):
      // Fog start (for both vertex and pixel fog)
      fogStart = *(float*)&b;
      break;

    case API(D3DRENDERSTATE_FOGTABLEEND):
      // Fog end
      fogEnd = *(float*)&b;
      break;

    case API(D3DRENDERSTATE_COLORKEYENABLE):
      assert(b == 1); // TRUE to enable source colorkeyed textures
      // FIXME
      break;

    case 3: case 44: case 45: {   // old-style texture addressing (both, U, V): shadow blobs need clamping
      extern int gfxClampU, gfxClampV; if (a != 45) gfxClampU = (b == 3); if (a != 44) gfxClampV = (b == 3); }
      break;

    default:
      { static uint32_t seen[8]; if (a < 256 && !(seen[a >> 5] >> (a & 31) & 1)) { seen[a >> 5] |= 1u << (a & 31); HleLog("render state %u = %x (not handled)", a, b); } }
      break;
  }
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(SetTransform)(THIS_ D3DTRANSFORMSTATETYPE,LPD3DMATRIX) PURE; // 25
HACKY_COM_BEGIN(IDirect3DDevice3, 25)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  uint32_t a = stack[2];
  float* m = Memory(stack[3]);
  switch(a) {
    case 3: // Projection
      memcpy(projectionMatrix, m, 4 * 4 * sizeof(float));
      break;
    default:
      printf("Unknown matrix %d\n", a);
      //FIXME: assert(false) once this runs faster
      break;
  }
  printf("Matrix %d:\n", a);
  printf("  %f\t%f\t%f\t%f\n", m[ 0], m[ 1], m[ 2], m[ 3]);
  printf("  %f\t%f\t%f\t%f\n", m[ 4], m[ 5], m[ 6], m[ 7]);
  printf("  %f\t%f\t%f\t%f\n", m[ 8], m[ 9], m[10], m[11]);
  printf("  %f\t%f\t%f\t%f\n", m[12], m[13], m[14], m[15]);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()


// IDirect3DDevice3 -> STDMETHOD(DrawPrimitive)(THIS_ D3DPRIMITIVETYPE,DWORD,LPVOID,DWORD,DWORD) PURE; // 28
HACKY_COM_BEGIN(IDirect3DDevice3, 28)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a (primitive type) 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b (vertex format = fvf) 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c (buffer) 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("d (vertex-count) 0x%" PRIX32 "\n", stack[5]);
  hacky_printf("e (flags) 0x%" PRIX32 "\n", stack[6]);

  { extern int tpmSceneDraws; tpmSceneDraws++; }
  GfxDraw(stack[2], stack[3], stack[4], stack[5], 0, 0);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 6 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(DrawIndexedPrimitive)(THIS_ D3DPRIMITIVETYPE,DWORD,LPVOID,DWORD,LPWORD,DWORD,DWORD) PURE; // 29
HACKY_COM_BEGIN(IDirect3DDevice3, 29)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("d3dptPrimitiveType 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("dwVertexTypeDesc 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("lpvVertices 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("dwVertexCount 0x%" PRIX32 "\n", stack[5]);
  hacky_printf("lpwIndices 0x%" PRIX32 "\n", stack[6]);
  hacky_printf("dwIndexCount 0x%" PRIX32 "\n", stack[7]);
  hacky_printf("dwFlags 0x%" PRIX32 "\n", stack[8]);

  GfxDraw(stack[2], stack[3], stack[4], stack[5], stack[6], stack[7]);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 8 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(SetTexture)(THIS_ DWORD,LPDIRECT3DTEXTURE2) PURE; // 38
HACKY_COM_BEGIN(IDirect3DDevice3, 38)
  uint32_t a = stack[2];
  uint32_t b = stack[3];
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", a);
  hacky_printf("b 0x%" PRIX32 "\n", b);

  if (b != 0) {
    API(Direct3DTexture2)* texture = Memory(b);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->handle);
  } else {
    glBindTexture(GL_TEXTURE_2D, 0);   // untextured
  }

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirect3DDevice3 -> STDMETHOD(SetTextureStageState)(THIS_ DWORD,D3DTEXTURESTAGESTATETYPE,DWORD) PURE; // 40
HACKY_COM_BEGIN(IDirect3DDevice3, 40)

  uint32_t a = stack[2];
  uint32_t b = stack[3];
  uint32_t c = stack[4];

  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", a);
  hacky_printf("b 0x%" PRIX32 "\n", b);
  hacky_printf("c 0x%" PRIX32 "\n", c);

  assert(a == 0);

  switch(b) {

  case API(D3DTSS_ADDRESSU):
    assert((c == API(D3DTADDRESS_WRAP)) || (c == API(D3DTADDRESS_CLAMP))); // D3DTEXTUREADDRESS
    gfxClampU = (c == API(D3DTADDRESS_CLAMP));
    break;
  case API(D3DTSS_ADDRESSV):
    assert((c == API(D3DTADDRESS_WRAP)) || (c == API(D3DTADDRESS_CLAMP))); // D3DTEXTUREADDRESS
    gfxClampV = (c == API(D3DTADDRESS_CLAMP));
    break;
  case API(D3DTSS_MAGFILTER): // D3DTEXTUREMAGFILTER
    assert(c == API(D3DTFG_LINEAR));
    //FIXME
    break;
  case API(D3DTSS_MINFILTER): // D3DTEXTUREMINFILTER
    assert(c == API(D3DTFN_LINEAR));
    //FIXME
    break;
  case API(D3DTSS_MIPFILTER): // D3DTEXTUREMIPFILTER
    assert(c == API(D3DTFP_NONE));
    //FIXME
    break;
  default:
    assert(false);
    break;
  }

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 4 * 4;
HACKY_COM_END()










// IDirect3DTexture2

// IDirect3DTexture2 -> STDMETHOD(QueryInterface)       (THIS_ REFIID, LPVOID FAR *) PURE; // 0
HACKY_COM_BEGIN(IDirect3DTexture2, 0)
  hacky_printf("QueryInterface\n");
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);

  const API(IID)* iid = (const API(IID)*)Memory(stack[2]);

  char iidString[1024];
  sprintf(iidString, "%08" PRIX32 "-%04" PRIX16 "-%04" PRIX16 "-%02" PRIX8 "%02" PRIX8 "-%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8 "%02" PRIX8,
          iid->Data1, iid->Data2, iid->Data3,
          iid->Data4[0], iid->Data4[1], iid->Data4[2], iid->Data4[3],
          iid->Data4[4], iid->Data4[5], iid->Data4[6], iid->Data4[7]);
  printf("  (read iid: {%s})\n", iidString);

  char name[32];
  //FIXME: Add more classed / interfaces

  if (!strcmp(iidString, "0B2B8630-AD35-11D0-8EA6-00609797EA5B")) {
    API(Direct3DTexture2)* this = Memory(stack[1]);
    *(Address*)Memory(stack[3]) = this->surface; SrefRef(this->surface, 1);
  } else {
    assert(false);
  }
 
  eax = 0;
  esp += 3 * 4;
HACKY_COM_END()


// IDirect3DTexture2 -> STDMETHOD_(ULONG,AddRef)(THIS) PURE; //1
HACKY_COM_BEGIN(IDirect3DTexture2, 1)
  { API(Direct3DTexture2)* tx = (API(Direct3DTexture2)*)Memory(stack[1]); SrefRef(tx->surface, 1); }
  eax = 1;
  esp += 1 * 4;
HACKY_COM_END()

// IDirect3DTexture2 -> STDMETHOD_(ULONG,Release)       (THIS) PURE; //2
HACKY_COM_BEGIN(IDirect3DTexture2, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  { API(Direct3DTexture2)* tx = (API(Direct3DTexture2)*)Memory(stack[1]); SrefRef(tx->surface, -1); }
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirect3DTexture2 -> STDMETHOD(GetHandle)(THIS_ LPDIRECT3DDEVICE2,LPD3DTEXTUREHANDLE) PURE; // 3
HACKY_COM_BEGIN(IDirect3DTexture2, 3)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  *(uint32_t*)Memory(stack[3]) = 1248;
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirect3DTexture2 -> STDMETHOD(Load)(THIS_ LPDIRECT3DTEXTURE2) PURE; // 5
HACKY_COM_BEGIN(IDirect3DTexture2, 5)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);

  API(Direct3DTexture2)* this = Memory(stack[1]);
  API(Direct3DTexture2)* a = Memory(stack[2]);
  //FIXME: Dirty hack..
  GfxNoteLoad(a->handle);
  { unsigned old = this->handle; this->handle = a->handle; if (old != a->handle) { GfxOwn(a->handle, 1); if (GfxOwn(old, -1) == 0) GfxQueueFree(old); } }
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()






// IDirect3DViewport3 

// IDirect3DViewport3 -> STDMETHOD_(ULONG,Release)       (THIS) PURE; //2
HACKY_COM_BEGIN(IDirect3DViewport3, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirect3DViewport3 -> STDMETHOD(SetViewport2)(THIS_ LPD3DVIEWPORT2) PURE; // 17
HACKY_COM_BEGIN(IDirect3DViewport3, 17)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  API(D3DVIEWPORT2)* vp = (API(D3DVIEWPORT2)*)Memory(stack[2]);
  assert(vp->dwSize == sizeof(API(D3DVIEWPORT2)));

  clipScale[0] = 2.0f / vp->dvClipWidth;
  clipScale[1] = 2.0f / vp->dvClipHeight;
  clipScale[2] = 2.0f / (vp->dvMaxZ - vp->dvMinZ);
  clipOffset[0] = -vp->dvClipX * clipScale[0] - 1.0f;
  clipOffset[1] = -vp->dvClipY * clipScale[1] - 1.0f;
  clipOffset[2] = -vp->dvMinZ * clipScale[2] - 1.0f;
  glViewport(vp->dwX, vp->dwY, vp->dwWidth, vp->dwHeight);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()

// IDirect3DViewport3 -> STDMETHOD(Clear2)(THIS_ DWORD,LPD3DRECT,DWORD,D3DCOLOR,D3DVALUE,DWORD) PURE; // 20
HACKY_COM_BEGIN(IDirect3DViewport3, 20)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("d 0x%" PRIX32 "\n", stack[5]);
  hacky_printf("e 0x%" PRIX32 "\n", stack[6]);
  hacky_printf("f 0x%" PRIX32 "\n", stack[7]);

  unsigned int rectCount = stack[2];
  API(D3DRECT)* rects = Memory(stack[3]);

  glEnable(GL_SCISSOR_TEST);
  GLint viewport[4];
  glGetIntegerv(GL_VIEWPORT, viewport);
  for(unsigned int i = 0; i < rectCount; i++) {
    API(D3DRECT)* rect = &rects[i];
    //FIXME: Clip to viewport..
    int width = rect->x2 - rect->x1;
    int height = rect->y2 -  rect->y1;
    glScissor(rect->x1, viewport[3] - rect->y2, width, height);

    unsigned int flags = stack[4];
    uint32_t clearColor = stack[5];
    float zValue = *(float*)&stack[6];
    uint32_t stencilValue = stack[7];

    float a = (clearColor >> 24) / 255.0f;
    float r = ((clearColor >> 16) & 0xFF) / 255.0f;
    float g = ((clearColor >> 8) & 0xFF) / 255.0f;
    float b = (clearColor & 0xFF) / 255.0f;

    glClearStencil(stencilValue);
    glClearDepth(zValue);
    { static uint32_t lc; static int n; if (clearColor != lc && n++ < 20) { lc = clearColor; HleLog("clear colour %x flags %x z %d rect %d,%d %dx%d", clearColor, flags, (int)(zValue * 1000), rect->x1, rect->y1, width, height); } }
    glClearColor(r, g, b, a);
    if (flags & API(D3DCLEAR_TARGET)) colourCleared = 1;
    glClear(((flags & API(D3DCLEAR_TARGET)) ? GL_COLOR_BUFFER_BIT : 0) |
            ((flags & API(D3DCLEAR_ZBUFFER)) ? GL_DEPTH_BUFFER_BIT : 0) |
            ((flags & API(D3DCLEAR_STENCIL)) ? GL_STENCIL_BUFFER_BIT : 0));
  }
  glDisable(GL_SCISSOR_TEST);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 7 * 4;
HACKY_COM_END()








// IDirectInputDeviceA

// IDirectInputDeviceA -> STDMETHOD_(ULONG,Release)       (THIS) PURE; //2
static Address mouseDev;
HACKY_COM_BEGIN(IDirectInputDeviceA, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirectInputDeviceA -> STDMETHOD(GetCapabilities)(THIS_ LPDIDEVCAPS) PURE; // 3
HACKY_COM_BEGIN(IDirectInputDeviceA, 3)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);

  //FIXME!

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 2 * 4;
HACKY_COM_END()

// IDirectInputDeviceA -> STDMETHOD(SetProperty)(THIS_ REFGUID,LPCDIPROPHEADER) PURE; // 6
HACKY_COM_BEGIN(IDirectInputDeviceA, 6)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);

  //FIXME!

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirectInputDeviceA -> STDMETHOD(Acquire)(THIS) PURE; // 7
HACKY_COM_BEGIN(IDirectInputDeviceA, 7)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirectInputDeviceA -> STDMETHOD(Unacquire)(THIS) PURE; // 8
HACKY_COM_BEGIN(IDirectInputDeviceA, 8)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // HRESULT -> non-negative means success
  esp += 1 * 4;
HACKY_COM_END()

// ---- gamepad -> DirectInput keyboard (Xbox pad natively; xbased maps modern/PlayStation pads onto it) ----
extern int gfxPadDX, gfxPadDY;
static SDL_GameController* padCtl[4];
int classicLayout;
unsigned padBannerEnd;
static int swapHeld[5];
static void PadSwitch(int slot, int both) {
  if (both && !swapHeld[slot]) {
    extern unsigned GfxFrames(void);
    classicLayout ^= 1;
    padBannerEnd = GfxFrames() + 100;
    HleLog("pad: layout %s", classicLayout ? "classic" : "modern");
  }
  swapHeld[slot] = both;
}
static volatile int padReady;
static void PadInitThread(void);
void GfxInputInit(void) {
  FILE* padFile = fopen("E:\\racer-pad.txt", "r");
  if (padFile) {
    char buf[16] = {0}; fgets(buf, sizeof buf, padFile); fclose(padFile);
    classicLayout = !strncmp(buf, "classic", 7);
  }
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
  { FILE* nf = fopen("D:\\nosdl.txt", "r"); if (nf) { fclose(nf); return; } }
  extern void RunAsync(void (*f)(void)); RunAsync(PadInitThread);
}
static void PadInitThread(void) {
  int r = SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK);
  HleLog("SDL_Init pad -> %d (%s), joysticks=%d", r, r ? SDL_GetError() : "ok", r ? 0 : SDL_NumJoysticks());
  if (!r) padReady = 1;
}
// Test masks use SDL_CONTROLLER_BUTTON_* bit positions and optional left axes.
static unsigned qaButtons, qaPoll;
static int qaX, qaY;
static int PadBound(int v,int max) { return v<0 ? 0 : v>max ? max : v; }
static void PadOverlay(uint8_t* k) {
  extern int gfx3dFrame, gfxCheatOpen, gfxCurX, gfxCurY; extern unsigned gfxMenuFrame; extern unsigned GfxFrames(void);
  static unsigned poll = 0;
  if (padReady && (poll++ % 30) == 0) {
    SDL_PumpEvents();
    for (int j = 0; j < 4; ++j) {
      if (padCtl[j] && !SDL_GameControllerGetAttached(padCtl[j])) {
        SDL_GameControllerClose(padCtl[j]); padCtl[j] = NULL; swapHeld[j] = 0;
      }
    }
    SDL_GameControllerUpdate();
    for (int i = 0, n = SDL_NumJoysticks(); i < n && i < 4; i++)
      if (!padCtl[i] && SDL_IsGameController(i)) { padCtl[i] = SDL_GameControllerOpen(i); if (padCtl[i]) HleLog("pad %d opened: %s", i, SDL_GameControllerName(padCtl[i])); }
  }
  if (padReady) SDL_GameControllerUpdate();
  const uint8_t on = 0x80;
  unsigned fr = GfxFrames();
  extern unsigned gfxCursorFrame; extern unsigned gfxBackFrame; int race = (int)fr - gfx3dFrame <= 4 && fr - gfxCursorFrame > 6 && fr - gfxBackFrame > 6;   // the pre-race menus have a 3D background and Back/OK art          // 3D scene on screen: gameplay controls, otherwise menu navigation
  int mainMenu = fr - gfxMenuFrame <= 2;
  race = fr > 8 && race && !mainMenu && !gfxCheatOpen;
  static int wasRace = -1;
  if (race != wasRace) {
    HleLog("pad: %s frame %u layout %s", race ? "race" : "menu", fr, classicLayout ? "classic" : "modern");
    wasRace = race;
  }
  gfxPadDX = gfxPadDY = 0;
  int navDir=-1;
  static unsigned prevMove;
  int moveNow = prevMove != fr;
  prevMove=fr;
  static int wasAccept, wasBack;
  int accept=0, back=0, anyA=0, anyB=0;
  for (int i = 0; i <= 4; i++) {
    int replay=i==4;
    SDL_GameController* c = replay ? NULL : padCtl[i];
    if (replay ? !(qaButtons || qaX || qaY) : (!c || !SDL_GameControllerGetAttached(c))) continue;
    if (!race && !replay && moveNow) { int rx = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTX), ry = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTY);
      if (abs(rx) > 8000) gfxCurX = PadBound(gfxCurX + rx/3500,639);
      if (abs(ry) > 8000) gfxCurY = PadBound(gfxCurY + ry/3500,479); }
    #define BTN(b) (replay ? !!(qaButtons & (1u<<SDL_CONTROLLER_BUTTON_##b)) : SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_##b))
    #define AX(a) (replay ? (SDL_CONTROLLER_AXIS_##a==SDL_CONTROLLER_AXIS_LEFTX ? qaX : SDL_CONTROLLER_AXIS_##a==SDL_CONTROLLER_AXIS_LEFTY ? qaY : 0) : SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_##a))
    int lx = AX(LEFTX), ly = AX(LEFTY);
    const int dz = 12000;
    int dl = BTN(DPAD_LEFT) || lx < -dz, dr = BTN(DPAD_RIGHT) || lx > dz, du = BTN(DPAD_UP) || ly < -dz, dd = BTN(DPAD_DOWN) || ly > dz;
    if (race || gfxCheatOpen) {
      if (dl) k[API(DIK_LEFT)] = on; if (dr) k[API(DIK_RIGHT)] = on; if (du) k[API(DIK_UP)] = on; if (dd) k[API(DIK_DOWN)] = on;
    } else if (dl || dr || du || dd) navDir = du ? 0 : dd ? 1 : dl ? 2 : 3;
    int both = BTN(LEFTSTICK) && BTN(RIGHTSTICK);
    PadSwitch(i, both);
    if (both) continue;
    if (!replay && BTN(BACK) && BTN(START) && AX(TRIGGERLEFT) > 8000 && AX(TRIGGERRIGHT) > 8000) { extern void GoDashboard(void); GoDashboard(); }
    if (BTN(A)) anyA = 1; if (BTN(B)) anyB = 1;
    if (!race) {
      if (BTN(A) || BTN(START)) accept=1;
      if (BTN(B)) back=1;
      if (BTN(X)) k[API(DIK_SPACE)] = on;
      if (BTN(Y)) k[API(DIK_TAB)] = on;
      continue;
    }
    int rt = AX(TRIGGERRIGHT) > 8000, lt = AX(TRIGGERLEFT) > 8000;
    if (classicLayout ? BTN(A) : rt) k[API(DIK_W)] = on;
    if (classicLayout ? BTN(B) : lt) k[API(DIK_S)] = on;
    if ((classicLayout ? rt : BTN(A)) || BTN(RIGHTSTICK)) k[API(DIK_LSHIFT)] = on;
    if (classicLayout ? lt : BTN(B)) k[API(DIK_SPACE)] = on;
    if (BTN(X) || BTN(LEFTSTICK)) k[API(DIK_R)] = on;
    if (BTN(Y)) k[API(DIK_Q)] = on;
    if (BTN(START)) k[API(DIK_ESCAPE)] = on;
    if (BTN(BACK)) k[API(DIK_LCONTROL)] = on;
    if (BTN(LEFTSHOULDER) || AX(RIGHTX) < -12000) k[API(DIK_A)] = on;   // right stick left/right also tilts
    if (BTN(RIGHTSHOULDER) || AX(RIGHTX) > 12000) k[API(DIK_D)] = on;
    #undef BTN
    #undef AX
  }
  { // race pause menu: the 3D scene is still up, so the pad is in race mode (B = Space = select). Make A select and B go back.
    extern unsigned gfxPauseFrame; static int pSel, wasPaused, pUp, pDn;
    int paused = fr - gfxPauseFrame <= 3;
    if (paused) {
      if (!wasPaused) { pSel = 0; pUp = pDn = 1; }
      k[API(DIK_SPACE)] = 0; k[API(DIK_S)] = 0; k[API(DIK_W)] = 0; k[API(DIK_LSHIFT)] = 0;
      if (anyA) k[API(DIK_SPACE)] = on;
      if (anyB) k[API(DIK_ESCAPE)] = on;
      // entries: Continue, Restart Race, Quit Race, (Quit Game: hidden). Never let the selection reach the fourth.
      int up = k[API(DIK_UP)] != 0, dn = k[API(DIK_DOWN)] != 0;
      if (dn && pSel >= 2) { k[API(DIK_DOWN)] = 0; dn = 0; }
      if (up && pSel <= 0) { k[API(DIK_UP)] = 0; up = 0; }
      if (dn && !pDn) pSel++; if (up && !pUp) pSel--;
      pDn = dn; pUp = up;
    }
    wasPaused = paused;
  }
  if (accept) k[API(DIK_RETURN)] = on;
  if (back) k[API(DIK_ESCAPE)] = on;
  if ((accept && !wasAccept) || (back && !wasBack))
    HleLog("menu: poll %u frame %u %s at %d,%d main %d",qaPoll,fr,back?"B":"A",gfxCurX,gfxCurY,mainMenu);
  wasAccept=accept; wasBack=back;
  // menu navigation: snap the pointer between buttons with the d-pad / left stick (edge triggered with repeat)
  static int prevDir = -1; static unsigned navNext;
  if (navDir >= 0 && (navDir != prevDir || fr >= navNext)) {
    static const int mm[5][2] = { { 320, 162 }, { 320, 202 }, { 320, 242 }, { 320, 282 }, { 320, 322 } };
    int cx = gfxCurX, cy = gfxCurY;
    if (mainMenu) {
      int cur = 0, best = 1 << 30; for (int j = 0; j < 5; j++) { int d = abs(cx - mm[j][0]) + abs(cy - mm[j][1]); if (d < best) { best = d; cur = j; } }
      int nx = cur;
      if (navDir == 0) nx = cur > 0 ? cur - 1 : 0; else if (navDir == 1) nx = cur < 4 ? cur + 1 : 4;   // the fifth is the Dashboard button
      gfxCurX = mm[nx][0]; gfxCurY = mm[nx][1];
    } else {
      // Native arrows handle list/cycling screens. Also move the cursor for hit-tested menus.
      static const unsigned key[4]={API(DIK_UP),API(DIK_DOWN),API(DIK_LEFT),API(DIK_RIGHT)};
      k[key[navDir]]=on;
      int st = navDir <= 1 ? 20 : navDir != prevDir ? 12 : 9;   // one tap up/down = one text row (rows are ~20px apart)
      if (navDir == 0) gfxCurY -= st; else if (navDir == 1) gfxCurY += st; else if (navDir == 2) gfxCurX -= st; else gfxCurX += st;
      if (gfxCurX < 0) gfxCurX = 0; if (gfxCurX > 639) gfxCurX = 639; if (gfxCurY < 0) gfxCurY = 0; if (gfxCurY > 479) gfxCurY = 479;
    }
    if(navDir != prevDir) HleLog("menu: poll %u dir %d at %d,%d main %d",qaPoll,navDir,gfxCurX,gfxCurY,mainMenu);
    navNext = fr + (mainMenu ? (navDir != prevDir ? 15 : 6) : (navDir <= 1 ? (navDir != prevDir ? 8 : 6) : (navDir != prevDir ? 7 : 2)));
  }
  prevDir = navDir;
}

// debug input script: E:\tpm-script.txt. "<fromPoll> <toPoll> <dik-hex>" holds a key; "M <fromPoll> <x> <y>" moves the pointer.
extern int gfxCurX, gfxCurY;
static void ScriptOverlay(uint8_t* k) {
  static struct { unsigned begin,end,mask; int x,y; } pad[64];
  static int np;
  static int loaded = 0, n = 0, nm = 0; static unsigned s[64][3], m[64][3]; static unsigned poll = 0;
  if (!loaded) { loaded = 1; FILE* f = fopen("E:\\tpm-script.txt", "r"); if (!f) f = fopen("D:\\tpm-script.txt", "r"); if (f) { char line[96];
      while (fgets(line, sizeof line, f)) { if (line[0] == 'P') {
          if (np<64 && sscanf(line+1,"%u %u %x %d %d",&pad[np].begin,&pad[np].end,&pad[np].mask,&pad[np].x,&pad[np].y)>=3) np++;
        } else if (line[0] == 'M') { if (nm < 64 && sscanf(line + 1, "%u %u %u", &m[nm][0], &m[nm][1], &m[nm][2]) == 3) nm++; }
        else if (n < 64 && sscanf(line, "%u %u %x", &s[n][0], &s[n][1], &s[n][2]) == 3) n++; }
      fclose(f); HleLog("input script: %d keys, %d moves", n, nm); } }
  poll++; qaPoll=poll;
  qaButtons=0; qaX=qaY=0;
  for(int i=0;i<np;i++) if(poll>=pad[i].begin && poll<pad[i].end) {
    qaButtons |= pad[i].mask;
    if (pad[i].x) qaX=pad[i].x;
    if (pad[i].y) qaY=pad[i].y;
  }
  for (int i = 0; i < n; i++) if (poll >= s[i][0] && poll < s[i][1]) k[s[i][2] & 255] = 0x80;
  for (int i = 0; i < nm; i++) if (poll == m[i][0]) { gfxCurX = m[i][1]; gfxCurY = m[i][2]; }
}
uint8_t keyboardState[256];
// The Phantom Menace controls. Movement is the arrow keys (D-pad or left stick); actions are presented as a joystick so the
// game's own default button assignments apply:  1 attack, 2 jump, 3 use, 4 Force push, 5 roll, 6 run, 7/8 roll left/right,
// 9 select weapon, 10 attack.
//   X attack   A jump   B use   Y Force push   RT attack   LT roll   White/Black roll left/right   Back weapon   Start menu
// Running: push the stick all the way (or use the D-pad); a gentle push walks. In menus A accepts, B backs out.
int tpmInGame, tpmSceneDraws; unsigned tpmJoyButtons;
// Menu pointer speed from the pad, in pixels per 16 ms step: the stick is proportional, the D-pad starts fine and speeds up.
int tpmCurDX, tpmCurDY, tpmClick;   // always zero now: no mouse pointer on a console
static int tpmAccX, tpmAccY;
// Menus take two inputs. The D-pad sends arrow keys, which jump the game's highlight from button to button, and A is Enter.
static void TpmPad(uint8_t* k) {
  if (padReady) { SDL_GameControllerUpdate(); static unsigned poll;
    if (poll++ % 30 == 0) for (int i = 0, n = SDL_NumJoysticks(); i < n && i < 4; i++) if (!padCtl[i] && SDL_IsGameController(i)) padCtl[i] = SDL_GameControllerOpen(i); }
  unsigned joy = 0; int camButton = 0;
  for (int i = 0; i <= 4; i++) {
    int replay = i == 4; SDL_GameController* c = replay ? NULL : padCtl[i];
    if (replay ? !qaButtons : (!c || !SDL_GameControllerGetAttached(c))) continue;
    #define BTN(b) (replay ? !!(qaButtons & (1u << SDL_CONTROLLER_BUTTON_##b)) : SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_##b))
    #define AX(a) (replay ? 0 : SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_##a))
    if (!replay && BTN(BACK) && BTN(START) && AX(TRIGGERLEFT) > 8000 && AX(TRIGGERRIGHT) > 8000) { extern void GoDashboard(void); GoDashboard(); }
    if (BTN(RIGHTSTICK)) camButton = 1;
    int lx = AX(LEFTX), ly = AX(LEFTY);
    int pad = BTN(DPAD_UP) || BTN(DPAD_DOWN) || BTN(DPAD_LEFT) || BTN(DPAD_RIGHT);
    if (BTN(DPAD_UP) || ly < (tpmInGame ? -12000 : -20000)) k[API(DIK_UP)] = 0x80;
    if (BTN(DPAD_DOWN) || ly > (tpmInGame ? 12000 : 20000)) k[API(DIK_DOWN)] = 0x80;
    if (BTN(DPAD_LEFT) || lx < (tpmInGame ? -12000 : -20000)) k[API(DIK_LEFT)] = 0x80;
    if (BTN(DPAD_RIGHT) || lx > (tpmInGame ? 12000 : 20000)) k[API(DIK_RIGHT)] = 0x80;
    if (BTN(START)) k[API(DIK_ESCAPE)] = 0x80;
    if (tpmInGame) {
      long long mag = (long long)lx * lx + (long long)ly * ly;
      if (pad || mag > 27000LL * 27000LL) joy |= 1u << 5;
      if (BTN(X)) joy |= 1u << 0;
      if (BTN(A)) joy |= 1u << 1;
      if (BTN(B)) { joy |= 1u << 2; k[API(DIK_RETURN)] = 0x80; }
      if (BTN(Y)) joy |= 1u << 3;
      if (AX(TRIGGERLEFT) > 8000) joy |= 1u << 4;
      if (BTN(LEFTSHOULDER)) joy |= 1u << 6;
      if (BTN(RIGHTSHOULDER)) joy |= 1u << 7;
      if (BTN(BACK)) joy |= 1u << 8;
      if (AX(TRIGGERRIGHT) > 8000) joy |= 1u << 9;
    } else {
      if (BTN(A)) k[API(DIK_RETURN)] = 0x80;
      if (BTN(B)) k[API(DIK_ESCAPE)] = 0x80;
      if (BTN(X)) k[API(DIK_SPACE)] = 0x80;
    }
    #undef BTN
    #undef AX
  }
  if (!tpmInGame) {   // the menus read keys slowly; keep a quick tap down long enough to be seen
    static const uint8_t dik[6] = { API(DIK_UP), API(DIK_DOWN), API(DIK_LEFT), API(DIK_RIGHT), API(DIK_RETURN), API(DIK_ESCAPE) }; static unsigned until[6];
    unsigned now = SDL_GetTicks();
    for (int i = 0; i < 6; i++) { if (k[dik[i]] && !until[i]) until[i] = now + 130; if (until[i]) { if ((int)(until[i] - now) > 0) k[dik[i]] = 0x80; else if (!k[dik[i]]) until[i] = 0; } }
  }
  // Right stick click: third-person view on/off. It is the game's own "naughty naughty" cheat camera; off until asked for.
  // One toggle per click: the button must have been up for a quarter of a second before it counts again.
  { static unsigned lastDown; unsigned now = SDL_GetTicks(); if (camButton) { if (now - lastDown > 250 && tpmInGame) { *(volatile int*)0x88229c ^= 1; HleLog("camera: third person %s", *(volatile int*)0x88229c ? "on" : "off"); } lastDown = now; } }
  tpmJoyButtons = joy;
}
void UpdateKeyboardState() {
  { static unsigned last; unsigned now = SDL_GetTicks(); if (now - last < 16) return; last = now; }   // polled from a busy loop too
  static const Uint8 noKeys[512];
  const Uint8 *sdlState = padReady ? SDL_GetKeyboardState(NULL) : noKeys;
  const uint8_t pressed = 0x80; // This is the only requirement for pressed keys
  const uint8_t unpressed = 0x00;
  memset(keyboardState, 0x00, 256);
  keyboardState[API(DIK_ESCAPE)] = sdlState[SDL_SCANCODE_ESCAPE] ? pressed : unpressed;
  keyboardState[API(DIK_RETURN)] = sdlState[SDL_SCANCODE_RETURN] ? pressed : unpressed;
  keyboardState[API(DIK_SPACE)] = sdlState[SDL_SCANCODE_SPACE] ? pressed : unpressed;
  keyboardState[API(DIK_UP)] = sdlState[SDL_SCANCODE_UP] ? pressed : unpressed;
  keyboardState[API(DIK_DOWN)] = sdlState[SDL_SCANCODE_DOWN] ? pressed : unpressed;
  keyboardState[API(DIK_LEFT)] = sdlState[SDL_SCANCODE_LEFT] ? pressed : unpressed;
  keyboardState[API(DIK_RIGHT)] = sdlState[SDL_SCANCODE_RIGHT] ? pressed : unpressed;
  keyboardState[API(DIK_Q)] = sdlState[SDL_SCANCODE_Q] ? pressed : unpressed;
  keyboardState[API(DIK_W)] = sdlState[SDL_SCANCODE_W] ? pressed : unpressed;
  keyboardState[API(DIK_E)] = sdlState[SDL_SCANCODE_E] ? pressed : unpressed;
  keyboardState[API(DIK_R)] = sdlState[SDL_SCANCODE_R] ? pressed : unpressed;
  keyboardState[API(DIK_I)] = sdlState[SDL_SCANCODE_I] ? pressed : unpressed;
  keyboardState[API(DIK_A)] = sdlState[SDL_SCANCODE_A] ? pressed : unpressed;
  keyboardState[API(DIK_S)] = sdlState[SDL_SCANCODE_S] ? pressed : unpressed;
  keyboardState[API(DIK_D)] = sdlState[SDL_SCANCODE_D] ? pressed : unpressed;
  keyboardState[API(DIK_F)] = sdlState[SDL_SCANCODE_F] ? pressed : unpressed;
  keyboardState[API(DIK_J)] = sdlState[SDL_SCANCODE_J] ? pressed : unpressed;
  keyboardState[API(DIK_K)] = sdlState[SDL_SCANCODE_K] ? pressed : unpressed;
  keyboardState[API(DIK_L)] = sdlState[SDL_SCANCODE_L] ? pressed : unpressed;
  keyboardState[API(DIK_M)] = sdlState[SDL_SCANCODE_M] ? pressed : unpressed;
  keyboardState[API(DIK_F1)] = sdlState[SDL_SCANCODE_F1] ? pressed : unpressed;
  keyboardState[API(DIK_F2)] = sdlState[SDL_SCANCODE_F2] ? pressed : unpressed;
  keyboardState[API(DIK_F3)] = sdlState[SDL_SCANCODE_F3] ? pressed : unpressed;
  keyboardState[API(DIK_F4)] = sdlState[SDL_SCANCODE_F4] ? pressed : unpressed;
  keyboardState[API(DIK_F5)] = sdlState[SDL_SCANCODE_F5] ? pressed : unpressed;
  keyboardState[API(DIK_F6)] = sdlState[SDL_SCANCODE_F6] ? pressed : unpressed;
  keyboardState[API(DIK_F7)] = sdlState[SDL_SCANCODE_F7] ? pressed : unpressed;
  keyboardState[API(DIK_F12)] = sdlState[SDL_SCANCODE_F12] ? pressed : unpressed;
  keyboardState[API(DIK_GRAVE)] = sdlState[SDL_SCANCODE_GRAVE] ? pressed : unpressed;
  keyboardState[API(DIK_EQUALS )] = sdlState[SDL_SCANCODE_EQUALS] ? pressed : unpressed;
  keyboardState[API(DIK_MINUS)] = sdlState[SDL_SCANCODE_MINUS] ? pressed : unpressed;
  keyboardState[API(DIK_TAB)] = sdlState[SDL_SCANCODE_TAB] ? pressed : unpressed;
  keyboardState[API(DIK_CAPSLOCK)] = sdlState[SDL_SCANCODE_CAPSLOCK] ? pressed : unpressed;
  keyboardState[API(DIK_LSHIFT)] = sdlState[SDL_SCANCODE_LSHIFT] ? pressed : unpressed;
  keyboardState[API(DIK_RSHIFT)] = sdlState[SDL_SCANCODE_RSHIFT] ? pressed : unpressed;
  keyboardState[API(DIK_LCONTROL)] = sdlState[SDL_SCANCODE_LCTRL] ? pressed : unpressed;
  keyboardState[API(DIK_RCONTROL)] = sdlState[SDL_SCANCODE_RCTRL] ? pressed : unpressed;
  keyboardState[API(DIK_LALT)] = sdlState[SDL_SCANCODE_LALT] ? pressed : unpressed;
  keyboardState[API(DIK_RALT)] = sdlState[SDL_SCANCODE_RALT] ? pressed : unpressed;
#ifndef RACER_MANUAL_PAD
  ScriptOverlay(keyboardState);
#endif
  TpmPad(keyboardState);
}

// IDirectInputDeviceA -> STDMETHOD(GetDeviceState)(THIS_ DWORD,LPVOID) PURE; // 9
HACKY_COM_BEGIN(IDirectInputDeviceA, 9)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  if (stack[1] == mouseDev) memset(Memory(stack[3]), 0, stack[2]);
  else { UpdateKeyboardState(); memcpy(Memory(stack[3]), keyboardState, stack[2] < 256 ? stack[2] : 256); }
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 3 * 4;
HACKY_COM_END()

// IDirectInputDeviceA -> STDMETHOD(GetDeviceData)(THIS_ DWORD,LPDIDEVICEOBJECTDATA,LPDWORD,DWORD) PURE; // 10
HACKY_COM_BEGIN(IDirectInputDeviceA, 10)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("c 0x%" PRIX32 "\n", stack[4]);
  hacky_printf("d 0x%" PRIX32 "\n", stack[5]);

  // Don't allow PEEK flag
  assert(stack[5] == 0);

  // Diff the keyboard input between calls
  static uint8_t previousState[256] = {0};
  assert(sizeof(previousState) == sizeof(keyboardState));
  UpdateKeyboardState();
  uint32_t* count = (uint32_t*)Memory(stack[4]);
  unsigned int max_count = *count;
  printf("max count is %d\n", max_count);
  *count = 0;
  unsigned int objectSize = stack[2];
  if (stack[1] == mouseDev) {   // pad as mouse: D-pad / left stick move, A is the left button
    static int down, last; unsigned now = SDL_GetTicks(); uint32_t* cnt = (uint32_t*)Memory(stack[4]); uint32_t max = *cnt, n = 0; static unsigned seq;
    UpdateKeyboardState();
    int step = (int)(now - last) >= 16; if (step) last = now;
    extern int tpmInGame;
    int val[3] = { tpmAccX, tpmAccY, tpmClick ? 0x80 : 0 };
    tpmAccX = tpmAccY = 0;
    if (tpmInGame) val[0] = val[1] = val[2] = 0;
    static const int ofs[3] = { 0, 4, 12 };
    for (int k = 0; k < 3; k++) {
      if (k < 2 ? !val[k] : val[k] == down) continue;
      if (n >= max) break;
      if (k == 2) down = val[k];
      if (stack[3]) { uint32_t* e = (uint32_t*)Memory(stack[3] + n * stack[2]); e[0] = ofs[k]; e[1] = val[k]; e[2] = now; e[3] = ++seq; }
      n++;
    }
    *cnt = n; eax = 0; esp += 5 * 4; goto data_done;
  }
  if (!stack[3]) { eax = 0; esp += 5 * 4; goto data_done; }
  assert(objectSize == sizeof(API(DIDEVICEOBJECTDATA)));
  for(unsigned int i = 0; i < 256; i++) {
    if (keyboardState[i] != previousState[i]) {
      if (*count < max_count) {
        API(DIDEVICEOBJECTDATA) objectData;
        memset(&objectData, 0x00, sizeof(objectData));
        objectData.dwOfs = i;
        objectData.dwData = keyboardState[i];
        { static unsigned seq; objectData.dwTimeStamp = SDL_GetTicks(); objectData.dwSequence = ++seq; }
        printf("Adding %d: %d\n", objectData.dwOfs, objectData.dwData);
        memcpy(Memory(stack[3] + *count * objectSize), &objectData, objectSize);
        *count = *count + 1;
      }
    }
  }
  memcpy(previousState, keyboardState, sizeof(keyboardState));
  printf("returning %d entries\n", *count);

  eax = 0; // FIXME: No idea what this expects to return..
  esp += 5 * 4;
data_done: ;
HACKY_COM_END()

// IDirectInputDeviceA -> STDMETHOD(SetDataFormat)(THIS_ LPCDIDATAFORMAT) PURE;
HACKY_COM_BEGIN(IDirectInputDeviceA, 11)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  eax = 0; // HRESULT -> non-negative means success
  esp += 2 * 4;
HACKY_COM_END()

// IDirectInputDeviceA -> STDMETHOD(SetCooperativeLevel)(THIS_ HWND,DWORD) PURE;
HACKY_COM_BEGIN(IDirectInputDeviceA, 13)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("a 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("b 0x%" PRIX32 "\n", stack[3]);
  eax = 0; // HRESULT -> non-negative means success
  esp += 3 * 4;
HACKY_COM_END()







// DirectDraw

HACKY_IMPORT_BEGIN(DirectDrawEnumerateA)
  Address lpCallback = stack[1];
  Address lpContext = stack[2];
  hacky_printf("lpCallback 0x%" PRIX32 "\n", lpCallback); // LPDDENUMCALLBACKA
  hacky_printf("lpContext 0x%" PRIX32 "\n", lpContext);
  eax = 0; // HRESULT -> non-negative means success
  esp += 2 * 4;
#if 1
  // Push a call to the callback onto the stack.. this is some ugly hack..

  // Convention is PASCAL

  esp -= 4;
  *(uint32_t*)Memory(esp) = returnAddress;

  {
    esp -= 4;
    *(uint32_t*)Memory(esp) = lpContext; // lpContext

    esp -= 4;
    *(uint32_t*)Memory(esp) = Allocate(200); // lpDriverName

    // Used to identifty drawing device
    esp -= 4;
    Address lpDriverDescription = Allocate(200);
    sprintf((char*)Memory(lpDriverDescription), "%s", "OpenSWE1R D3D");
    *(uint32_t*)Memory(esp) = lpDriverDescription;

    // Used as parameter in Direct Draw `Initialize`
    esp -= 4;
    *(uint32_t*)Memory(esp) = Allocate(200); // lpGUID

    // Emulate the call
    esp -= 4;
    *(uint32_t*)Memory(esp) = clearEax;
    eip = lpCallback;

    printf("  Callback at 0x%" PRIX32 "\n", eip);
    //FIXME: Add a hook which returns 0
  }
#endif
HACKY_IMPORT_END()










// DirectInput

HACKY_IMPORT_BEGIN(DirectInputCreateA)
  hacky_printf("hinst 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("dwVersion 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("lplpDirectInput 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("punkOuter 0x%" PRIX32 "\n", stack[4]);
  //FIXME: Unsure about most terminology / inner workings here
  *(Address*)Memory(stack[3]) = CreateInterface("IDirectInputA", 200);
  eax = 0; // HRESULT -> non-negative means success
  esp += 4 * 4;
HACKY_IMPORT_END()




// IDirectInputA

// IDirectInputA -> STDMETHOD_(ULONG,Release)       (THIS) PURE; //2
HACKY_COM_BEGIN(IDirectInputA, 2)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  eax = 0; // FIXME: No idea what this expects to return..
  esp += 1 * 4;
HACKY_COM_END()

// IDirectInputA -> STDMETHOD(CreateDevice)(THIS_ REFGUID,LPDIRECTINPUTDEVICEA *,LPUNKNOWN) PURE;
HACKY_COM_BEGIN(IDirectInputA, 3)
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  hacky_printf("rguid 0x%" PRIX32 "\n", stack[2]);
  hacky_printf("lpIDD 0x%" PRIX32 "\n", stack[3]);
  hacky_printf("pUnkOuter 0x%" PRIX32 "\n", stack[4]);
  *(Address*)Memory(stack[3]) = CreateInterface("IDirectInputDeviceA", 20);
  if (*(uint32_t*)Memory(stack[2]) == 0x6F1D2B60) mouseDev = *(Address*)Memory(stack[3]);   // GUID_SysMouse
  eax = 0; // HRESULT -> non-negative means success
  esp += 4 * 4;
HACKY_COM_END()

// IDirectInputA -> STDMETHOD(EnumDevices)(THIS_ DWORD,LPDIENUMDEVICESCALLBACKA,LPVOID,DWORD) PURE;
HACKY_COM_BEGIN(IDirectInputA, 4)
  hacky_printf("EnumDevices\n");
  hacky_printf("p 0x%" PRIX32 "\n", stack[1]);
  uint32_t a = stack[2];
  uint32_t b = stack[3];
  uint32_t c = stack[4];
  uint32_t d = stack[5];
  hacky_printf("a 0x%" PRIX32 "\n", a);
  hacky_printf("b 0x%" PRIX32 "\n", b);
  hacky_printf("c 0x%" PRIX32 "\n", c);
  hacky_printf("d 0x%" PRIX32 "\n", d);
  //FIXME: Do some callback stuff
  eax = 0; // HRESULT -> non-negative means success
  esp += 5 * 4;
  // Push a call to the callback onto the stack.. this is some ugly hack..

  // Convention is PASCAL

  esp -= 4;
  *(uint32_t*)Memory(esp) = returnAddress;

  {
    esp -= 4;
    *(uint32_t*)Memory(esp) = c; // pvRef

    Address ddiAddress = Allocate(sizeof(API(DIDEVICEINSTANCEA)));
    API(DIDEVICEINSTANCEA)* ddi = Memory(ddiAddress);
    memset(ddi, 0x00, sizeof(API(DIDEVICEINSTANCEA)));

    ddi->dwSize = sizeof(API(DIDEVICEINSTANCEA));
    //FIXME:    GUID guidInstance;
    //FIXME:    GUID guidProduct;
    enum {
      API(DIDEVTYPE_KEYBOARD) = 3
    };
    ddi->dwDevType = API(DIDEVTYPE_KEYBOARD); // or something
    sprintf(ddi->tszInstanceName, "OpenSWE1R Keyboard 1"); // TCHAR tszInstanceName[MAX_PATH];
    sprintf(ddi->tszProductName, "OpenSWE1R Keyboard"); // TCHAR tszProductName[MAX_PATH];
    //FIXME:    GUID guidFFDriver;
    ddi->wUsagePage = 0; //FIXME look at usb spec?
    ddi->wUsage = 0; //FIXME look at usb spec?
    HleLog("DI ddi built at %x", ddiAddress);

    esp -= 4;
    *(uint32_t*)Memory(esp) = ddiAddress; // LPCDIDEVICEINSTANCEA

    // Emulate the call
    esp -= 4;
    *(uint32_t*)Memory(esp) = clearEax; // Return to clear eax
    eip = b;

    printf("  Callback at 0x%" PRIX32 "\n", eip);
    //FIXME: Add a hook which returns 0
  }
HACKY_COM_END()


// Teardown calls The Phantom Menace makes when leaving a screen
HACKY_COM_BEGIN(IDirect3D3, 11)   // EvictManagedTextures
  eax = 0; esp += 1 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirect3DDevice3, 6)   // DeleteViewport
  eax = 0; esp += 2 * 4;
HACKY_COM_END()

