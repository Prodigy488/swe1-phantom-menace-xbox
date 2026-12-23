// Stock-look extras for the main menu: a fourth "CHEATS" button cloned from the game's own button art and font,
// and the cheat panel built from the same pieces. Nothing is hard-coded from the game's data except layout positions
// and the content hashes of its menu textures; glyph rectangles are measured from the font atlases at run time.
typedef struct { uint32_t hash; int x0; V q[4]; } PillT;
static PillT pillT[16]; static int npillT;
typedef struct { bool blend; unsigned src, dst; bool dt, dm, at; int t0, cu, cv; } StSnap;
static StSnap pillSt, textSt; static int pillStOk, textStOk;
static V txtTpl[2][4]; static int txtTplOk;
static void StSave(StSnap* s) { s->blend = gfxBlend; s->src = srcBlend; s->dst = destBlend; s->dt = gfxDepthTest; s->dm = depthMask; s->at = alphaTest; s->t0 = tex0Blend; s->cu = gfxClampU; s->cv = gfxClampV; }
static void StSet(const StSnap* s) { gfxBlend = s->blend; srcBlend = s->src; destBlend = s->dst; gfxDepthTest = s->dt; depthMask = s->dm; alphaTest = s->at; tex0Blend = s->t0; gfxClampU = s->cu; gfxClampV = s->cv; }
static struct { uint32_t h; unsigned t; } hcache[8]; static int nhcache;
static void NoteHandle(uint32_t h, unsigned t) { for (int i = 0; i < nhcache; i++) if (hcache[i].h == h) { hcache[i].t = t; return; } if (nhcache < 8) { hcache[nhcache].h = h; hcache[nhcache++].t = t; } }
static unsigned TexByHash(uint32_t h) { for (int i = 0; i < nhcache; i++) if (hcache[i].h == h && hcache[i].t < texCount && texs[hcache[i].t].hash == h) return hcache[i].t; for (unsigned i = 1; i < texCount; i++) if (texs[i].hash == h && (texs[i].p16 || texs[i].px)) return i; return 0; }
static void DrawQuad(const V* q) {
  if (nv) {
    float tvq[6 * 10]; static const int ord[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 6; i++) { const V* v = &q[ord[i]]; float* d = tvq + i * 10; d[0]=v->x; d[1]=v->y; d[2]=v->z; d[3]=v->rw; d[4]=v->u; d[5]=v->v; d[6]=v->r; d[7]=v->g; d[8]=v->b; d[9]=v->a; }
    NvState st = { gfxBlend, (int)srcBlend, (int)destBlend, gfxDepthTest, depthMask, alphaTest };
    NvBind(curTex); NvDraw(tvq, 6, &st); return;
  }
  Tri(&q[0], &q[1], &q[2]); Tri(&q[0], &q[2], &q[3]);
}

// ---- glyphs
typedef struct { uint32_t page; float u0, v0, u1, v1; int w; int ok; } Glyph;
static float dtR = -1, dtG, dtB;   // optional text tint (negative R = off)
static Glyph glyphs[128]; static int glyphInit;
static void MeasureRow(uint32_t page, int row, const char* letters) {
  unsigned ti = TexByHash(page); if (!ti || !texs[ti].p16 || texs[ti].w != 64) return;
  const uint16_t* p = texs[ti].p16; int x = 0, li = 0;
  while (x < 64 && letters[li]) {
    int any = 0; for (int y = 1 + 23 * row; y < 24 + 23 * row; y++) if (((p[y * 64 + x] >> 12) & 15) >= 3) { any = 1; break; }
    if (!any) { x++; continue; }
    int a = x; for (; x < 64; x++) { int c = 0; for (int y = 1 + 23 * row; y < 24 + 23 * row; y++) if (((p[y * 64 + x] >> 12) & 15) >= 3) { c = 1; break; } if (!c) break; }
    int b = x - 1; Glyph* g = &glyphs[(int)letters[li++]]; int l = a - 1, r = b + 2; if (l < 0) l = 0; if (r > 64) r = 64;
    g->page = page; g->u0 = l / 64.0f; g->u1 = r / 64.0f; g->v0 = (1 + 23 * row) / 128.0f; g->v1 = (23 + 23 * row) / 128.0f; g->w = r - l; g->ok = 1;
  }
}
static void InitGlyphs(void) {
  if (glyphInit || !TexByHash(0x81223f1au) || !TexByHash(0x03cd539au)) return; glyphInit = 1;
  MeasureRow(0x81223f1au, 0, "ABCD"); MeasureRow(0x81223f1au, 1, "EFGH"); MeasureRow(0x81223f1au, 2, "IJKL"); MeasureRow(0x81223f1au, 3, "MNO"); MeasureRow(0x81223f1au, 4, "PQRS");
  MeasureRow(0x03cd539au, 0, "TUVZ"); MeasureRow(0x03cd539au, 1, "WXY"); MeasureRow(0x03cd539au, 1, "WXYZ");
  { unsigned ti = TexByHash(0x03cd539au); if (ti && texs[ti].p16) for (int row = 0; row < 5; row++) { const uint16_t* p = texs[ti].p16; int runs = 0, x = 0; char buf[96]; int n = 0; while (x < 64) { int any = 0; for (int y = 1 + 23 * row; y < 24 + 23 * row; y++) if (((p[y * 64 + x] >> 12) & 15) >= 3) { any = 1; break; } if (!any) { x++; continue; } int a = x; for (; x < 64; x++) { int cc = 0; for (int y = 1 + 23 * row; y < 24 + 23 * row; y++) if (((p[y * 64 + x] >> 12) & 15) >= 3) { cc = 1; break; } if (!cc) break; } runs++; n += snprintf(buf + n, sizeof buf - n, "%d-%d ", a, x - 1); } HleLog("atlas2 row %d runs %d: %s", row, runs, buf); } }
}
static int TextWidth(const char* s) { int w = 0; for (; *s; s++) { if (*s == ' ') w += 8; else { Glyph* g = &glyphs[(int)*s]; w += g->ok ? g->w - 3 : 8; } } return w + 3; }
// draws s centred at cx with its top at topY; pageOnly != 0 restricts to glyphs of that atlas page
static void DrawText(const char* s, int cx, int topY, uint32_t pageOnly, int shadowFirst) {
  if (!txtTplOk) return; InitGlyphs();
  float pen = (float)(cx - TextWidth(s) / 2);
  for (; *s; s++) {
    if (*s == ' ') { pen += 8; continue; }
    Glyph* g = &glyphs[(int)*s]; int asX = 0;    // the font has no X: build one from a V and its mirror image
    if (!g->ok) { pen += 8; continue; }
    if (!pageOnly || pageOnly == g->page) {
      unsigned ti = TexByHash(g->page); if (ti) {
        unsigned save = curTex; curTex = ti;
        for (int pass = 0; pass < 2; pass++) {
          const V* t = txtTpl[pass ^ (shadowFirst ? 0 : 1)]; V q[4]; float off = (pass == 0) ? 1.0f : 0.0f;
          float x0 = pen + off, y0 = (float)topY + off, x1 = x0 + g->w, y1 = y0 + 22.0f;
          float xs[4] = { x0, x1, x1, x0 }, ys[4] = { y0, y0, y1, y1 }, us[4] = { g->u0, g->u1, g->u1, g->u0 }, vs[4] = { g->v0, g->v0, g->v1, g->v1 };
          for (int k = 0; k < 4; k++) { q[k] = t[k]; q[k].x = xs[k]; q[k].y = ys[k]; q[k].u = us[k]; q[k].v = vs[k]; if (dtR >= 0 && pass == 1) { q[k].r = dtR; q[k].g = dtG; q[k].b = dtB; } }
          if (asX) {   // upper half: the whole V squeezed into half the height (arms meeting at the centre), lower half: the same, mirrored
            float ym = y0 + 11.0f; float uy[4] = { y0, y0, ym, ym }, ly[4] = { ym, ym, y1, y1 }, lv[4] = { g->v1, g->v1, g->v0, g->v0 };
            for (int k = 0; k < 4; k++) { q[k].y = uy[k]; } DrawQuad(q);
            for (int k = 0; k < 4; k++) { q[k].y = ly[k]; q[k].v = lv[k]; } DrawQuad(q);
          } else DrawQuad(q);
        }
        curTex = save;
      }
    }
    pen += g->w - 3;
  }
}
// ---- pills
static void NormQuad(V* q) {
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  for (int j = 0; j < 4; j++) { if (q[j].x < x0) x0 = q[j].x; if (q[j].x > x1) x1 = q[j].x; if (q[j].y < y0) y0 = q[j].y; if (q[j].y > y1) y1 = q[j].y; }
  float cx[4] = { x0, x1, x1, x0 }, cy[4] = { y0, y0, y1, y1 }; V o[4];
  for (int c = 0; c < 4; c++) { int best = 0; float bd = 1e18f; for (int j = 0; j < 4; j++) { float d = (q[j].x - cx[c]) * (q[j].x - cx[c]) + (q[j].y - cy[c]) * (q[j].y - cy[c]); if (d < bd) { bd = d; best = j; } } o[c] = q[best]; }
  for (int c = 0; c < 4; c++) q[c] = o[c];
}
static const PillT* FindPill(uint32_t hash, int x0) { for (int i = 0; i < npillT; i++) if (pillT[i].hash == hash && pillT[i].x0 == x0) return &pillT[i]; return 0; }
static void DrawPill(int yTop, int hi) {
  if (gfxCover > 0) return;
  static const int xs[3] = { 150, 214, 426 };
  const uint32_t nh[3] = { 0x007b5526u, 0x912a38b8u, 0x007b5526u }, hh[3] = { 0x672f5d30u, 0xa0d27072u, 0x672f5d30u };
  for (int k = 0; k < 3; k++) {
    const PillT* p = FindPill(hi ? hh[k] : nh[k], xs[k]); if (!p) p = FindPill(nh[k], xs[k]); if (!p) continue;
    unsigned ti = TexByHash(p->hash); if (!ti) continue; unsigned save = curTex; curTex = ti;
    V q[4]; float dy = (float)yTop - p->q[0].y; for (int j = 0; j < 4; j++) { q[j] = p->q[j]; q[j].y += dy; }
    DrawQuad(q); curTex = save;
  }
}
static int CursorOnCheats(void) { int cx = gfxCurX + gfxPadDX, cy = gfxCurY + gfxPadDY; return cx >= 150 && cx <= 490 && cy >= 262 && cy <= 302; }

static int gfxDashHover;
static int CursorOnDash(void) { int cx = gfxCurX + gfxPadDX, cy = gfxCurY + gfxPadDY; return cx >= 150 && cx <= 490 && cy > 302 && cy <= 342; }
// called after every draw in the main menu
static void StockPost(unsigned vcount) {
  if (frames % 300 == 11) HleLog("stock: pills %d st %d tpl %d txtst %d glyph %d", npillT, pillStOk, txtTplOk, textStOk, glyphInit);
  if (!curTex || curTex >= texCount || vcount % 4 || vcount > 1024) return;
  uint32_t h = texs[curTex].hash; NoteHandle(h, curTex);
  int isPill = h == 0x007b5526u || h == 0x912a38b8u || h == 0x672f5d30u || h == 0xa0d27072u;
  if (gfxCover > 0 && isPill) return;
  if (isPill && vcount <= 24) {
    for (unsigned i = 0; i + 3 < vcount; i += 4) {
      int x0 = (int)(fminf(vbuf[i].x, vbuf[i + 2].x) + 0.5f); PillT* slot = 0;
      for (int k = 0; k < npillT; k++) if (pillT[k].hash == h && pillT[k].x0 == x0) slot = &pillT[k];
      if (!slot && npillT < 16) { slot = &pillT[npillT++]; slot->hash = h; slot->x0 = x0; }
      if (slot && fabsf(vbuf[i + 2].y - vbuf[i].y) > 30.0f) { for (int j = 0; j < 4; j++) slot->q[j] = vbuf[i + j]; NormQuad(slot->q); if (!pillStOk) { StSave(&pillSt); pillStOk = 1; } }
    }
    for (unsigned i = 0; i + 3 < vcount; i += 4) {
      float y0 = fminf(vbuf[i].y, vbuf[i + 2].y); float xm = fminf(vbuf[i].x, vbuf[i + 2].x); if (y0 < 209.0f || y0 > 211.0f || xm < 149.0f || xm > 430.0f) continue;
      int x0 = (int)(xm + 0.5f); uint32_t nh = (x0 == 214) ? 0x912a38b8u : 0x007b5526u, hh = (x0 == 214) ? 0xa0d27072u : 0x672f5d30u;
      const PillT* p = FindPill(gfxCheatHover ? hh : nh, x0); if (!p) p = FindPill(nh, x0); if (!p) p = FindPill(h, x0); if (!p) continue;
      unsigned ti = TexByHash(p->hash); if (!ti) continue; unsigned save = curTex; curTex = ti;
      V q[4]; for (int j = 0; j < 4; j++) { q[j] = p->q[j]; q[j].y += 250.0f - p->q[0].y; } DrawQuad(q); curTex = save;
      p = FindPill(gfxDashHover ? hh : nh, x0); if (!p) p = FindPill(nh, x0); if (!p) continue;   // fifth button: DASHBOARD
      ti = TexByHash(p->hash); if (!ti) continue; curTex = ti; for (int j = 0; j < 4; j++) { q[j] = p->q[j]; q[j].y += 290.0f - p->q[0].y; } DrawQuad(q); curTex = save;
    }
    return;
  }
  if (h == 0x81223f1au || h == 0x03cd539au) {
    float mny = 1e9f, mxy = -1e9f, mnx = 1e9f, mxx = -1e9f;
    for (unsigned i = 0; i < vcount; i++) { if (vbuf[i].y < mny) mny = vbuf[i].y; if (vbuf[i].y > mxy) mxy = vbuf[i].y; if (vbuf[i].x < mnx) mnx = vbuf[i].x; if (vbuf[i].x > mxx) mxx = vbuf[i].x; }
    if (vcount >= 8 && !txtTplOk && mxy - mny < 30.0f) { for (int j = 0; j < 4; j++) { txtTpl[0][j] = vbuf[j]; txtTpl[1][j] = vbuf[4 + j]; } txtTplOk = 1; StSave(&textSt); textStOk = 1; }
    if (txtTplOk && mny > 226.0f && mxy < 258.0f && mnx > 240.0f && mxx < 420.0f) { gfxCheatHover = CursorOnCheats(); gfxDashHover = CursorOnDash(); if (vcount >= 8) { for (int j = 0; j < 4; j++) { txtTpl[0][j] = vbuf[j]; txtTpl[1][j] = vbuf[4 + j]; } } if (gfxCover <= 0) DrawText("CHEATS", 320, 270, h, 1); if (gfxCover <= 0) DrawText("DASHBOARD", 320, 310, h, 1); }
    if (txtTplOk && mny > 226.0f && mxy < 258.0f && mnx > 240.0f && mxx < 420.0f) { dtR = 0.62f; dtG = 0.94f; dtB = 0.18f; DrawText("XBOX EDITION", gfxCover > 0 ? 332 : 157, 106.5f, h, 1); dtR = -1; }
  }
}
// the cheat panel, drawn at present time from the same pieces
void StockPanel(int sel, const char* l0, const char* l1, const char* l2) {
  if (!pillStOk || !textStOk) return;
  StSnap keep; StSave(&keep); unsigned kc = curTex;
  const char* lab[4] = { l0, l1, l2, "BACK" };
  for (int i = 0; i < 4; i++) { int y = 150 + 40 * i; StSet(&pillSt); DrawPill(y, i == sel); StSet(&textSt); DrawText(lab[i], 320, y + 21, 0, 1); }
  StSet(&textSt); DrawText("CHEATS", 320, 98, 0, 1);
  StSet(&keep); curTex = kc;
}
