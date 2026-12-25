#include "idle.h"
#include "display.h"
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
  // pixel pet: chunky orange cat, blocky on purpose
  int cx = 240, cy = 250, u = 14;  // centre, pixel unit
  auto px = [&](int dx, int dy, int w, int h, uint16_t c) {
    g->fillRect(cx + dx * u, cy + dy * u, w * u, h * u, c);
  };
  px(-4, -6, 2, 2, ORANGE); px(2, -6, 2, 2, ORANGE);   // ears
  px(-5, -4, 10, 8, ORANGE);                            // head
  px(-3, 0, 6, 4, CREAM);                               // muzzle
  if (blink) { px(-3, -2, 2, 1, DARK); px(1, -2, 2, 1, DARK); }
  else { px(-3, -3, 2, 2, DARK); px(1, -3, 2, 2, DARK); }
  px(-1, 1, 2, 1, DARK);                                // nose/mouth
  px(-4, 4, 8, 3, ORANGE);                              // body
  // name + level, bars, log
  g->setTextColor(INK); g->setTextSize(3);
  g->setCursor(170, 368);
  g->printf("%s Lv.%d", s.name.c_str(), s.level);
  bar(g, 90, 402, 130, s.mood, 0x07E0);
  bar(g, 260, 402, 130, s.energy, 0xFFE0);
  g->setTextSize(2); g->setTextColor(DIM);
  g->setCursor(40, 432);
  g->print(s.logLine.substring(0, 38));
  if (s.notes > 0) {
    g->fillCircle(438, 42, 20, 0xF800);
    g->setTextColor(INK); g->setTextSize(3);
    g->setCursor(430, 32);
    g->print(s.notes);
  }
  if (!s.online) {
    g->setTextColor(0xF800); g->setTextSize(2);
    g->setCursor(175, 458);
    g->print("brain offline");
  }
}
