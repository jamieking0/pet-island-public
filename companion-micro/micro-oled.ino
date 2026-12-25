// Pet Island MICRO: XIAO + Expansion Board onboard 0.96" OLED (SSD1306 I2C)
// No wiring: OLED is on D4/D5. Needs U8g2 library (Library Manager).
#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <U8x8lib.h>

const char* ISLAND_SSID = "PetIsland";
const char* ISLAND_PASSWORD = "PUT_PASSWORD_HERE";
const char* BRAIN = "http://10.42.0.1:8090";
U8X8_SSD1306_128X64_NONAME_HW_I2C oled(U8X8_PIN_NONE, SCL, SDA);
String timeStr = "--:--";
int mood = 3, energy = 5, notes = 0;
bool online = false;

int grabInt(const String& s, const char* key, int dflt) {
  int i = s.indexOf(key); if (i < 0) return dflt;
  return s.substring(i + strlen(key)).toInt();
}

void draw(bool blink) {
  oled.clearDisplay();
  oled.setFont(u8x8_font_chroma48medium8_r);
  oled.drawString(0, 0, "Cheddar");
  oled.drawString(9, 0, timeStr.c_str());
  // tiny pixel cat, 2x2 blocks
  auto px = [&](int x, int y) { oled.drawString(x, y, "##"); };
  oled.setFont(u8x8_font_8x13B_1x2_r);
  if (blink) oled.drawString(5, 2, "-  -");
  else       oled.drawString(5, 2, "o  o");
  oled.drawString(6, 4, "w");
  oled.setFont(u8x8_font_chroma48medium8_r);
  char buf[20];
  snprintf(buf, sizeof(buf), "mood %d/5", mood);
  oled.drawString(0, 6, buf);
  snprintf(buf, sizeof(buf), "energy %d/5", energy);
  oled.drawString(0, 7, buf);
  if (notes > 0) oled.drawString(13, 6, "(!)");
  if (!online) oled.drawString(10, 7, "off");
}

void poll() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(ISLAND_SSID, ISLAND_PASSWORD);
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(250);
  }
  online = WiFi.status() == WL_CONNECTED;
  if (!online) return;
  HTTPClient http;
  http.begin(String(BRAIN) + "/state?pet=Cheddar");
  if (http.GET() == 200) {
    String s = http.getString();
    mood = grabInt(s, "\"mood\": ", mood);
    energy = grabInt(s, "\"energy\": ", energy);
    int i = s.indexOf("\"time\": \"");
    if (i >= 0) {
      String iso = s.substring(i + 9, i + 25);
      int h = iso.substring(11, 13).toInt();
      String ap = h >= 12 ? "PM" : "AM";
      h = h % 12; if (!h) h = 12;
      timeStr = String(h) + iso.substring(13, 16) + ap;
    }
    int n = s.indexOf("\"notes\": [");
    notes = (n >= 0 && s.charAt(n + 10) != ']') ? 1 : 0;
    Serial.printf("oled poll ok %s mood=%d energy=%d\n",
                  timeStr.c_str(), mood, energy);
  } else online = false;
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Wire.begin();
  oled.begin();
  oled.setFlipMode(1);
  draw(false);
  WiFi.mode(WIFI_STA);
  poll();
  draw(false);
}

void loop() {
  static unsigned long lastPoll = 0, lastBlink = 0;
  if (millis() - lastPoll > 10000) { lastPoll = millis(); poll(); draw(false); }
  if (millis() - lastBlink > 4000) {
    lastBlink = millis();
    draw(true); delay(180); draw(false);
  }
  delay(20);
}
