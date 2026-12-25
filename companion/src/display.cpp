#include "display.h"
#include "board.h"
#include <Wire.h>
#include <Arduino_GFX_Library.h>

static Arduino_ESP32RGBPanel* bus = nullptr;
static Arduino_RGB_Display* panel = nullptr;
static uint8_t expanderAddr = 0;   // 0x20 TCA9554 or 0x24 CH32V003
static uint8_t exioState = 0;

Arduino_GFX* gfx() { return panel; }

static bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}
static void i2cWrite(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr); Wire.write(reg); Wire.write(val);
  Wire.endTransmission();
}
// EXIO bit meanings differ by revision:
//  TCA9554 (rev<=3): P0 touch RST, P1 backlight, P2 LCD RST, P5 buzzer
//  CH32V003 (rev4):  EXIO1 touch RST, EXIO3 LCD RST, EXIO5 SYS_EN,
//                    EXIO6 buzzer, backlight via PWM register 0x05
static void exioWrite() {
  if (expanderAddr == 0x20) i2cWrite(0x20, 0x01, exioState);       // output
  else if (expanderAddr == 0x24) i2cWrite(0x24, 0x02, exioState);  // OUTPUT
}
static void exioSet(int bit, bool high) {
  if (high) exioState |= (1 << bit); else exioState &= ~(1 << bit);
  exioWrite();
}

bool displayBegin() {
  Wire.begin(TOUCH_SDA, TOUCH_SCL, 400000);
  if (i2cPresent(0x24)) expanderAddr = 0x24;
  else if (i2cPresent(0x20)) expanderAddr = 0x20;
  Serial.printf("expander: %s\n", expanderAddr == 0x24 ? "CH32V003 rev4" :
                expanderAddr == 0x20 ? "TCA9554 rev<=3" : "NONE FOUND");
  if (!expanderAddr) return false;

  if (expanderAddr == 0x20) {
    i2cWrite(0x20, 0x03, 0xC0);  // config: P0-P5 outputs (0=output)
    exioState = 0x00; exioWrite();
    delay(50);
    exioSet(2, true);            // LCD reset release
    exioSet(0, true);            // touch reset release
    exioSet(1, true);            // backlight on
  } else {
    i2cWrite(0x24, 0x03, 0x3A);  // DIRECTION factory: RST/SDCS/SYS_EN out
    exioState = 0x00; exioWrite();  // buzzer (EXIO6) low = silent
    delay(50);
    exioSet(5, true);            // SYS_EN
    exioSet(3, true);            // LCD reset release
    exioSet(1, true);            // touch reset release
    i2cWrite(0x24, 0x05, 200);   // backlight PWM (safe max 247)
  }
  delay(120);

  bus = new Arduino_ESP32RGBPanel(
      LCD_DE, LCD_VSYNC, LCD_HSYNC, LCD_PCLK,
      46, 3, 8, 18, 17,          // R0-R4
      14, 13, 12, 11, 10, 9,     // G0-G5
      5, 45, 48, 47, 21,         // B0-B4
      0, 10, 8, 50,              // hsync pol/front/pulse/back
      0, 10, 8, 20);             // vsync pol/front/pulse/back
  // ST7701 init over 3-wire SPI, then RGB data
  Arduino_DataBus* initBus = new Arduino_SWSPI(
      GFX_NOT_DEFINED, LCD_CS, LCD_SCK, LCD_MOSI, GFX_NOT_DEFINED);
  panel = new Arduino_RGB_Display(
      480, 480, bus, 0, true, initBus,
      GFX_NOT_DEFINED, st7701_type1_init_operations,
      sizeof(st7701_type1_init_operations));
  if (!panel->begin(12000000)) {  // 12 MHz pixel clock per Waveshare demo
    Serial.println("panel begin FAILED");
    return false;
  }
  panel->fillScreen(0x0000);
  Serial.println("display up: ST7701 480x480");
  return true;
}

void displaySetBrightness(uint8_t pct) {
  if (expanderAddr == 0x24)
    i2cWrite(0x24, 0x05, (uint8_t)min(247, pct * 247 / 100));
  else if (expanderAddr == 0x20)
    exioSet(1, pct > 0);  // rev<=3 backlight is on/off via EXIO1
}

TouchPoint touchRead() {
  TouchPoint tp{false, 0, 0};
  Wire.beginTransmission(0x5D);
  Wire.write(0x81); Wire.write(0x4E);           // GT911 status reg
  if (Wire.endTransmission() != 0) return tp;
  Wire.requestFrom(0x5D, 1);
  if (!Wire.available()) return tp;
  uint8_t status = Wire.read();
  if (!(status & 0x80) || (status & 0x0F) == 0) {
    // clear status and report no touch
    Wire.beginTransmission(0x5D);
    Wire.write(0x81); Wire.write(0x4E); Wire.write(0x00);
    Wire.endTransmission();
    return tp;
  }
  Wire.beginTransmission(0x5D);
  Wire.write(0x81); Wire.write(0x50);           // first point X/Y
  Wire.endTransmission();
  Wire.requestFrom(0x5D, 4);
  if (Wire.available() == 4) {
    tp.x = Wire.read() | (Wire.read() << 8);
    tp.y = Wire.read() | (Wire.read() << 8);
    tp.down = true;
  }
  Wire.beginTransmission(0x5D);
  Wire.write(0x81); Wire.write(0x4E); Wire.write(0x00);
  Wire.endTransmission();
  return tp;
}
