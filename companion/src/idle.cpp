#include "idle.h"
#include "display.h"
#include "screens.h"
#include <Arduino_GFX_Library.h>
// Idle screen v1 drawn with GFX primitives (LVGL screens come later).
// Layout: clock top, pixel-pet centre, mood/energy bars, log line.
static const uint16_t BG = 0x10A2, INK = 0xFFFF, DIM = 0xAD75;
static const uint16_t ORANGE = 0xFD20, CREAM = 0xFFDA, DARK = 0x2104;

static void bar(Arduino_GFX* g, int x, int y, int w, int v, uint16_t c) {
  g->drawRoundRect(x, y, w, 14, 7, DIM);
  if (v > 0) g->fillRoundRect(x + 2, y + 2, (w - 4) * v / 5, 10, 5, c);
}

void drawIdle(const PetState& s, bool blink) {
  Arduino_GFX* g = gfx();
  if (!g) return;
  g->fillScreen(BG);
  g->setTextColor(INK);
  g->setTextSize(6);
  g->setCursor(105, 28);
  g->print(s.timeStr);
  g->setTextSize(2);
  g->setTextColor(DIM);
  g->setCursor(150, 88);
  g->print(s.dateStr);
  if (!isnan(s.tempF)) {
    g->setCursor(385, 30);
    g->printf("%.0fF", s.tempF);
  }
  drawPetEx(240,250,14,blink,s.spriteColor,s.spriteEars,s.spriteAcc);
  // name + level, bars, log
  g->setTextColor(INK); g->setTextSize(3);
  g->setCursor(170, 368);
  g->printf("%s Lv.%d", s.name.c_str(), s.level);
  bar(g, 90, 402, 130, s.mood, 0x07E0);
  bar(g, 260, 402, 130, s.energy, 0xFFE0);
  g->setTextSize(2); g->setTextColor(DIM);
  g->setCursor(24, 24); g->print("quiet");
  g->setCursor(40, 432);
  g->print(s.logLine.substring(0, 38));
  g->setCursor(40,458); g->print("stats");
  g->setCursor(390,458); g->print("notes");
  if (s.nearby.length()) { g->setCursor(150,458); g->print("near: " + s.nearby.substring(0,16)); }
  if (s.notes > 0) {
    g->fillCircle(438, 42, 20, 0xF800);
    g->setTextColor(INK); g->setTextSize(3);
    g->setCursor(430, 32);
    g->print(s.notes);
  }
  if (!s.online) {
    g->setTextColor(0xF800); g->setTextSize(2);
    g->setCursor(175, 120);
    g->print("brain offline");
  }
}
