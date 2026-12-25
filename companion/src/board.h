#pragma once
// Waveshare ESP32-S3-Touch-LCD-4 (480x480)
// Display: ST7701 RGB parallel + 3-wire SPI init. Touch: GT911 I2C.
// WARNING: board revisions differ (V1-V3 TCA9554 expander @0x20,
// V4 CH32V003 helper @0x24, touch INT pin moved). Verify revision
// silkscreen before trusting expander/backlight handling.
#define LCD_DE 40
#define LCD_VSYNC 39
#define LCD_HSYNC 38
#define LCD_PCLK 41
// R0-R4: 46,3,8,18,17  G0-G5: 14,13,12,11,10,9  B0-B4: 5,45,48,47,21
#define LCD_CS 42
#define LCD_SCK 2
#define LCD_MOSI 1
#define TOUCH_SDA 15
#define TOUCH_SCL 7
// Free GPIO is scarce, which is fine: design decision 2026-12-25
// is one board + USB power. Optional LD2410 presence upgrade
// needs a spare UART - check revision pinout first.
