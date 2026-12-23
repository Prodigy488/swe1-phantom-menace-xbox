// On-screen cheat menu for the Xbox loader. Opened from the main menu with Y (pad) / TAB or F1 (keyboard).
// Cheats poke the game's own debug/cheat variables (found in SWEP1RCR.EXE): invincibility 0x50ca28, mirrored mode
// bit 0x4000 of 0xe996dc, and the "unlock all pods and tracks" stores from the game's built-in cheat routine (0x43d9a0).
#include <stdint.h>
#include <string.h>
#include <stdio.h>

int gfxCheatOpen; unsigned gfxMenuFrame = 0xFFFFFF00u, gfxCursorFrame = 0xFFFFFF00u, gfxBackFrame = 0xFFFFFF00u;
static int sel, cheatInvinc, cheatMirror, unlockedMsg;
static unsigned lastFrame = 0xFFFFFFFFu; static uint8_t prevKeys[8];

static const struct { char c; uint8_t g[5]; } font[] = {
  {' ',{0,0,0,0,0}},{'!',{0,0,0x5F,0,0}},{'-',{8,8,8,8,8}},{':',{0,0x36,0x36,0,0}},{'/',{0x20,0x10,8,4,2}},{'.',{0,0x60,0x60,0,0}},{'>',{0x41,0x22,0x14,8,0}},{'[',{0,0x7F,0x41,0x41,0}},{']',{0,0x41,0x41,0x7F,0}},
  {'0',{0x3E,0x51,0x49,0x45,0x3E}},{'1',{0,0x42,0x7F,0x40,0}},{'2',{0x42,0x61,0x51,0x49,0x46}},{'3',{0x21,0x41,0x45,0x4B,0x31}},{'4',{0x18,0x14,0x12,0x7F,0x10}},{'5',{0x27,0x45,0x45,0x45,0x39}},{'6',{0x3C,0x4A,0x49,0x49,0x30}},{'7',{1,0x71,9,5,3}},{'8',{0x36,0x49,0x49,0x49,0x36}},{'9',{6,0x49,0x49,0x29,0x1E}},
  {'A',{0x7E,0x11,0x11,0x11,0x7E}},{'B',{0x7F,0x49,0x49,0x49,0x36}},{'C',{0x3E,0x41,0x41,0x41,0x22}},{'D',{0x7F,0x41,0x41,0x22,0x1C}},{'E',{0x7F,0x49,0x49,0x49,0x41}},{'F',{0x7F,9,9,9,1}},{'G',{0x3E,0x41,0x49,0x49,0x7A}},{'H',{0x7F,8,8,8,0x7F}},{'I',{0,0x41,0x7F,0x41,0}},{'J',{0x20,0x40,0x41,0x3F,1}},{'K',{0x7F,8,0x14,0x22,0x41}},{'L',{0x7F,0x40,0x40,0x40,0x40}},{'M',{0x7F,2,0xC,2,0x7F}},
  {'N',{0x7F,4,8,0x10,0x7F}},{'O',{0x3E,0x41,0x41,0x41,0x3E}},{'P',{0x7F,9,9,9,6}},{'Q',{0x3E,0x41,0x51,0x21,0x5E}},{'R',{0x7F,9,0x19,0x29,0x46}},{'S',{0x46,0x49,0x49,0x49,0x31}},{'T',{1,1,0x7F,1,1}},{'U',{0x3F,0x40,0x40,0x40,0x3F}},{'V',{0x1F,0x20,0x40,0x20,0x1F}},{'W',{0x3F,0x40,0x38,0x40,0x3F}},{'X',{0x63,0x14,8,0x14,0x63}},{'Y',{7,8,0x70,8,7}},{'Z',{0x61,0x51,0x49,0x45,0x43}},
};
static void Glyph(uint32_t* fb, int sw, int sh, int x, int y, char ch, uint32_t col, int sc) {
  const uint8_t* g = 0; for (unsigned i = 0; i < sizeof font / sizeof font[0]; i++) if (font[i].c == ch) { g = font[i].g; break; }
  if (!g) return;
  for (int cx = 0; cx < 5; cx++) for (int cy = 0; cy < 7; cy++) if (g[cx] & (1 << cy))
    for (int dx = 0; dx < sc; dx++) for (int dy = 0; dy < sc; dy++) { int px = x + cx * sc + dx, py = y + cy * sc + dy; if (px >= 0 && px < sw && py >= 0 && py < sh) fb[py * sw + px] = col; }
}
static void Text(uint32_t* fb, int sw, int sh, int x, int y, const char* s, uint32_t col, int sc) { for (; *s; s++, x += 6 * sc) Glyph(fb, sw, sh, x, y, *s, col, sc); }
static void Box(uint32_t* fb, int sw, int sh, int x0, int y0, int x1, int y1, uint32_t col, int alpha) {
  for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { if (x < 0 || y < 0 || x >= sw || y >= sh) continue; uint32_t d = fb[y * sw + x];
    uint32_t r = (((col >> 16) & 255) * alpha + ((d >> 16) & 255) * (255 - alpha)) / 255, g = (((col >> 8) & 255) * alpha + ((d >> 8) & 255) * (255 - alpha)) / 255, b = ((col & 255) * alpha + (d & 255) * (255 - alpha)) / 255;
    fb[y * sw + x] = 0xFF000000u | (r << 16) | (g << 8) | b; }
}

static void UnlockAll(void) {
  // same stores as the game's own "All Pods, tracks unlocked" routine at 0x43d9c4..0x43da01
  *(volatile uint32_t*)0xe364a8 |= 0x20; *(volatile uint8_t*)0xe364af = 0x0f;
  *(volatile uint32_t*)0xe364b0 = 0xfffffff; *(volatile uint32_t*)0xe35a94 = 0xfffffff; *(volatile uint32_t*)0xe364e8 = 0xfffffff;
  *(volatile uint8_t*)0xe364ac = 0xff; *(volatile uint8_t*)0xe364ad = 0xff; *(volatile uint8_t*)0xe364ae = 0xff;
  unlockedMsg = 180;
}

extern int gfxCurX, gfxCurY, gfxPadDX, gfxPadDY;
static int OnCheatsButton(void) { int cx = gfxCurX + gfxPadDX, cy = gfxCurY + gfxPadDY; return cx >= 150 && cx <= 490 && cy >= 262 && cy <= 302; }
static int OnDashButton(void) { int cx = gfxCurX + gfxPadDX, cy = gfxCurY + gfxPadDY; return cx >= 150 && cx <= 490 && cy > 302 && cy <= 342; }
// called from the keyboard poll with the DirectInput key array; may clear keys while the panel is open
void CheatInput(uint8_t* k, unsigned frame) {
  #define EAT() do { k[0xC8] = k[0xD0] = k[0x1C] = k[0x01] = k[0x39] = k[0x0F] = k[0x3B] = k[0xCB] = k[0xCD] = 0; } while (0)
  if (frame == lastFrame) { if (gfxCheatOpen) EAT(); return; }
  lastFrame = frame;
  int up = k[0xC8] & 0x80, dn = k[0xD0] & 0x80, ok = (k[0x1C] | k[0x39]) & 0x80, esc = k[0x01] & 0x80, trig = (k[0x0F] | k[0x3B]) & 0x80;
  int e_up = up && !prevKeys[0], e_dn = dn && !prevKeys[1], e_ok = ok && !prevKeys[2], e_esc = esc && !prevKeys[3], e_trig = trig && !prevKeys[4];
  prevKeys[0] = up; prevKeys[1] = dn; prevKeys[2] = ok; prevKeys[3] = esc; prevKeys[4] = trig;
  int inMenu = frame - gfxMenuFrame <= 2;
  if (!gfxCheatOpen && inMenu && e_ok && OnDashButton()) { extern void GoDashboard(void); GoDashboard(); }
  if (!gfxCheatOpen) { if (inMenu && (e_trig || (e_ok && OnCheatsButton()))) { gfxCheatOpen = 1; sel = 0; prevKeys[2] = 1; } else return; }
  else {
    if (e_up) sel = (sel + 3) % 4; if (e_dn) sel = (sel + 1) % 4;
    if (e_ok) { if (sel == 0) UnlockAll(); else if (sel == 1) cheatInvinc ^= 1; else if (sel == 2) { cheatMirror ^= 1; if (!cheatMirror) *(volatile uint32_t*)0xe996dc &= ~0x4000u; } else gfxCheatOpen = 0; }
    if (e_esc || e_trig) gfxCheatOpen = 0;
  }
  if (gfxCheatOpen) EAT();
}
// every presented frame: keep the toggled cheats applied
void CheatApply(void) {
  if (cheatInvinc) *(volatile uint32_t*)0x50ca28 = 1;
  if (cheatMirror) *(volatile uint32_t*)0xe996dc |= 0x4000u;
}
extern void StockPanel(int, const char*, const char*, const char*);
void CheatDraw(uint32_t* fb, int sw, int sh, unsigned frame) {
  if (!gfxCheatOpen) return;
  if (fb) Box(fb, sw, sh, 0, 0, sw, sh, 0x00000000u, 225); else { extern void GfxDimScreen(void); GfxDimScreen(); }
  StockPanel(sel, unlockedMsg > 0 ? "ALL UNLOCKED" : "UNLOCK ALL", cheatInvinc ? "INVINCIBLE ON" : "INVINCIBLE OFF", cheatMirror ? "MIRRORED ON" : "MIRRORED OFF");
  if (unlockedMsg > 0) unlockedMsg--;
}
