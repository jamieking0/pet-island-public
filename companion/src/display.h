#pragma once
#include <Arduino.h>
// ST7701 480x480 RGB panel + GT911 touch, revision auto-detect.
// Rev<=3: TCA9554 expander @0x20. Rev4: CH32V003 helper @0x24.
bool displayBegin();              // expander, resets, panel, backlight
void displaySetBrightness(uint8_t pct);
struct TouchPoint { bool down; int x, y; };
TouchPoint touchRead();           // GT911 poll, 0x5D
class Arduino_GFX;
Arduino_GFX* gfx();
