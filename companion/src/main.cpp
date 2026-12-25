// Pet Island companion: island Wi-Fi + /state poll + idle screen.
// BLE discovery proven separately (combined-test); merges next.
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include "display.h"
#include "idle.h"
#include "screens.h"
#include "ble.h"
#include "setup.h"

static PetState state;
static long eventCursor = 0;
static unsigned long lastPoll = 0, lastBlink = 0, lastBle = 0;
static bool blink = false;
enum Screen { SCR_IDLE, SCR_ENCOUNTER, SCR_NOTES, SCR_STATS, SCR_MESSAGE, SCR_QUIET, SCR_WIZARD, SCR_SETTINGS, SCR_TYPE };
static Screen screen = SCR_IDLE;
static Encounter encounter;
static Note notesList[8]; static int notesCount = 0;
static unsigned long encounterShownAt = 0;
static Friend friends[12]; static int friendsCount = 0;
static String msgTo, msgText; static int phraseIdx = 0; static bool msgSent = false;
static const char* PHRASES[] = {
  "Hi! Hope your day is going well.",
  "Back in 5 - leave a note!",
  "Coffee run? Let me know.",
  "Great work today!",
  "Can we chat when you are free?",
  "Greg the plant says hi.",
};
static const int PHRASE_COUNT = 6;
static void redraw() {
  if (screen == SCR_ENCOUNTER) drawEncounter(state, encounter);
  else if (screen == SCR_NOTES) drawNotes(state, notesList, notesCount);
  else if (screen == SCR_STATS) drawStats(state, friends, friendsCount);
  else if (screen == SCR_MESSAGE) drawMessage(state, msgTo, msgText.length() ? msgText.c_str() : PHRASES[phraseIdx], msgSent);
  else if (screen == SCR_QUIET) drawQuiet(state);
  else if (screen == SCR_WIZARD) wizardDraw();
  else if (screen == SCR_SETTINGS) drawSettings(state);
  else if (screen == SCR_TYPE) kbDraw();
  else drawIdle(state, blink);
}
static void sendNote() {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.begin(String("http://") + BRAIN_HOST + ":" + BRAIN_PORT + "/note");
  http.addHeader("Content-Type", "application/json");
  JsonDocument doc; doc["from"] = cfg().pet; doc["to"] = msgTo;
  doc["text"] = msgText.length() ? msgText : String(PHRASES[phraseIdx]);
  String body; serializeJson(doc, body);
  int code = http.POST(body); http.end();
  msgSent = code == 200;
  Serial.printf("note to %s -> %d\n", msgTo.c_str(), code);
}
static void markFirstNoteRead() {
  if (!notesCount || WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.begin(String("http://") + BRAIN_HOST + ":" + BRAIN_PORT + "/note/read");
  http.addHeader("Content-Type", "application/json");
  JsonDocument doc; doc["to"] = cfg().pet; doc["ts"] = notesList[0].ts;
  String body; serializeJson(doc, body);
  Serial.printf("note/read -> %d\n", http.POST(body));
  http.end();
}

void joinIsland() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(cfg().ssid.c_str(), cfg().pass.c_str());
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(250);
  state.online = WiFi.status() == WL_CONNECTED;
  Serial.printf("island %s ip %s\n", state.online ? "joined" : "FAILED",
                WiFi.localIP().toString().c_str());
}

static String fmtTime(const char* iso) {  // 2026-12-25T13:17:40 -> 1:17 PM
  if (!iso || strlen(iso) < 16) return "--:--";
  int h = atoi(iso + 11), m = atoi(iso + 14);
  const char* ap = h >= 12 ? "PM" : "AM";
  h = h % 12; if (h == 0) h = 12;
  char buf[16]; snprintf(buf, sizeof(buf), "%d:%02d %s", h, m, ap);
  return buf;
}
static String fmtDate(const char* iso) {
  if (!iso || strlen(iso) < 10) return "";
  static const char* mon[] = {"Jan","Feb","Mar","Apr","May","Jun",
                              "Jul","Aug","Sep","Oct","Nov","Dec"};
  int mo = atoi(iso + 5), d = atoi(iso + 8);
  char buf[16];
  snprintf(buf, sizeof(buf), "%s %d", mon[max(1, min(12, mo)) - 1], d);
  return buf;
}

void pollState() {
  if (WiFi.status() != WL_CONNECTED) { joinIsland(); if (!state.online) return; }
  HTTPClient http;
  http.begin(String("http://") + BRAIN_HOST + ":" + BRAIN_PORT +
             "/state?pet=" + cfg().pet + "&since=" + eventCursor);
  int code = http.GET();
  if (code != 200) { state.online = false; http.end(); return; }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream());
  http.end();
  if (err) { Serial.printf("json: %s\n", err.c_str()); return; }
  state.online = true;
  state.mood = doc["mood"] | state.mood;
  state.energy = doc["energy"] | state.energy;
  state.level = doc["level"] | state.level;
  notesCount = 0;
  for (JsonObject n : doc["notes"].as<JsonArray>()) {
    if (notesCount >= 8) break;
    notesList[notesCount++] = {(const char*)(n["from"] | "?"),
      (const char*)(n["text"] | ""), (const char*)(n["ts"] | "")};
  }
  state.notes = notesCount;
  state.memoryCount = 0;
  for (JsonVariant m : doc["memories"].as<JsonArray>())
    if (state.memoryCount < 3) state.memories[state.memoryCount++] = m.as<String>();
  friendsCount = 0;
  for (JsonObject f : doc["pets"].as<JsonArray>()) {
    if (friendsCount >= 12) break;
    friends[friendsCount++] = {(const char*)(f["name"] | "?"),
      (const char*)(f["owner"] | ""), f["mood"] | 3, f["level"] | 1, f["energy"] | 5};
  }
  state.timeStr = fmtTime(doc["time"] | "");
  state.dateStr = fmtDate(doc["time"] | "");
  if (!doc["weather"]["temp_f"].isNull())
    state.tempF = doc["weather"]["temp_f"].as<float>();
  if (!doc["weather"]["weather_code"].isNull())
    state.weatherCode = doc["weather"]["weather_code"].as<int>();
  eventCursor = doc["event_cursor"] | eventCursor;
  JsonArray events = doc["events"];
  for (JsonObject ev : events) {
    if (ev["type"] == "encounter") {
      JsonArray tr = ev["transcript"];
      encounter.scene = (const char*)(ev["scene"] | "");
      encounter.count = 0; encounter.fresh = true;
      for (JsonObject t : tr) {
        if (encounter.count >= 8) break;
        encounter.lines[encounter.count++] =
          {(const char*)(t["speaker"] | "?"), (const char*)(t["line"] | "")};
      }
      if (encounter.count) {
        encounter.a = encounter.lines[0].speaker;
        encounter.b = encounter.count > 1 ? encounter.lines[1].speaker : "";
        auto& last = encounter.lines[encounter.count - 1];
        state.logLine = last.speaker + ": " + last.line;
      }
    }
  }
  Serial.printf("state ok mood=%d energy=%d notes=%d\n",
                state.mood, state.energy, state.notes);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("Pet Island companion booting");
  if (!displayBegin()) Serial.println("DISPLAY FAILED - check revision");
  cfgLoad();
  state.name = cfg().pet;
  state.spriteColor = cfg().spriteColor; state.spriteEars = cfg().spriteEars;
  state.spriteAcc = cfg().spriteAcc;
  displaySetBrightness(cfg().brightness);
  if (!cfg().configured) { screen = SCR_WIZARD; wizardBegin(); wizardDraw(); return; }
  drawIdle(state, false);
  joinIsland();
  bleBegin(cfg().pet);
  pollState();
  drawIdle(state, false);
}

void loop() {
  unsigned long now = millis();
  if (screen != SCR_WIZARD && now - lastPoll > POLL_MS) {
    lastPoll = now;
    pollState();
    if (encounter.fresh && screen == SCR_IDLE) {  // quiet suppresses popups
      encounter.fresh = false; screen = SCR_ENCOUNTER;
      encounterShownAt = now;
    }
    redraw();
  }
  if (screen == SCR_IDLE && now - lastBlink > 4000) {
    lastBlink = now;
    drawIdle(state, true); delay(180); drawIdle(state, false);
  }
  if (screen == SCR_ENCOUNTER && now - encounterShownAt > 25000) {
    screen = SCR_IDLE; redraw();
  }
  if (screen != SCR_WIZARD && now - lastBle > 60000) {  // BLE discovery sweep + report
    lastBle = now;
    String names[8];
    int n = bleScanNearby(names, 8);
    state.nearby = "";
    for (int i = 0; i < n; i++) state.nearby += (i ? "," : "") + names[i];
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      http.begin(String("http://") + BRAIN_HOST + ":" + BRAIN_PORT + "/presence");
      http.addHeader("Content-Type", "application/json");
      JsonDocument doc; doc["pet"] = cfg().pet; doc["present"] = true;
      JsonArray arr = doc["nearby"].to<JsonArray>();
      for (int i = 0; i < n; i++) arr.add(names[i]);
      String body; serializeJson(doc, body);
      http.POST(body); http.end();
    }
    if (screen == SCR_IDLE) redraw();
  }
  TouchPoint tp = touchRead();
  if (tp.down) {
    Serial.printf("touch %d,%d screen=%d\n", tp.x, tp.y, (int)screen);
    if (screen == SCR_WIZARD) {
      if (wizardTouch(tp.x, tp.y)) {
        screen = SCR_IDLE; state.name = cfg().pet;
  state.spriteColor = cfg().spriteColor; state.spriteEars = cfg().spriteEars;
  state.spriteAcc = cfg().spriteAcc;
        bleBegin(cfg().pet); lastPoll = 0; redraw();
      }
    }
    else if (screen == SCR_SETTINGS) {
      int a = settingsTouch(tp.x, tp.y);
      if (a == 1) { screen = SCR_IDLE; redraw(); }
      else if (a == 3) { screen = SCR_WIZARD; wizardBegin(); wizardDraw(); }
      else if (a == 4) { cfgReset(); ESP.restart(); }
    }
    else if (screen == SCR_QUIET) { screen = SCR_IDLE; displaySetBrightness(cfg().brightness); }
    else if (screen == SCR_NOTES) { markFirstNoteRead(); screen = SCR_IDLE; lastPoll = 0; }
    else if (screen == SCR_ENCOUNTER) screen = SCR_IDLE;
    else if (screen == SCR_TYPE) {
      if (kbTouchEntry(tp.x, tp.y)) {
        if (kbEntry().length()) msgText = kbEntry();
        screen = SCR_MESSAGE;
      }
    }
    else if (screen == SCR_MESSAGE) {
      if (msgSent || tp.y < 80) screen = SCR_IDLE;
      else if (tp.y > 300 && tp.x > 310) sendNote();
      else if (tp.y > 300 && tp.x > 165) {
        kbBegin("Note to " + msgTo, msgText); screen = SCR_TYPE;
      }
      else if (tp.y > 300) { msgText = ""; phraseIdx = (phraseIdx + 1) % PHRASE_COUNT; }
    }
    else if (screen == SCR_STATS) {
      if (tp.y < 150) screen = SCR_IDLE;
      else {  // tap a friend row -> message them (rows start ~y300, 46px)
        int idx = 0; bool picked = false;
        for (int i = 0; i < friendsCount; i++) {
          if (friends[i].name == state.name) continue;
          int rowY = 300 + idx * 46; idx++;
          if (tp.y >= rowY && tp.y < rowY + 46) {
            msgTo = friends[i].name; phraseIdx = 0; msgSent = false; msgText = "";
            screen = SCR_MESSAGE; picked = true; break;
          }
        }
        if (!picked) screen = SCR_IDLE;
      }
    }
    else if (tp.x < 110 && tp.y < 70) { screen = SCR_QUIET; displaySetBrightness(8); }
    else if (tp.y < 70 && tp.x < 380) screen = SCR_SETTINGS;
    else if (tp.x > 380 && tp.y < 100) screen = SCR_NOTES;
    else if (tp.y > 440 && tp.x < 160) screen = SCR_STATS;
    else if (tp.y > 400) screen = notesCount ? SCR_NOTES : SCR_STATS;
    else screen = SCR_ENCOUNTER;
    redraw();
    delay(300);
  }
  delay(20);
}
