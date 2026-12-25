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

static PetState state;
static long eventCursor = 0;
static unsigned long lastPoll = 0, lastBlink = 0;
static bool blink = false;
enum Screen { SCR_IDLE, SCR_ENCOUNTER, SCR_NOTES };
static Screen screen = SCR_IDLE;
static Encounter encounter;
static Note notesList[8]; static int notesCount = 0;
static unsigned long encounterShownAt = 0;
static void redraw() {
  if (screen == SCR_ENCOUNTER) drawEncounter(state, encounter);
  else if (screen == SCR_NOTES) drawNotes(state, notesList, notesCount);
  else drawIdle(state, blink);
}
static void markFirstNoteRead() {
  if (!notesCount || WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.begin(String("http://") + BRAIN_HOST + ":" + BRAIN_PORT + "/note/read");
  http.addHeader("Content-Type", "application/json");
  JsonDocument doc; doc["to"] = PET_NAME; doc["ts"] = notesList[0].ts;
  String body; serializeJson(doc, body);
  Serial.printf("note/read -> %d\n", http.POST(body));
  http.end();
}

void joinIsland() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ISLAND_SSID, ISLAND_PASSWORD);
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
             "/state?pet=" + PET_NAME + "&since=" + eventCursor);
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
  state.timeStr = fmtTime(doc["time"] | "");
  state.dateStr = fmtDate(doc["time"] | "");
  if (!doc["weather"]["temp_f"].isNull())
    state.tempF = doc["weather"]["temp_f"].as<float>();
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
  state.name = PET_NAME;
  drawIdle(state, false);
  joinIsland();
  pollState();
  drawIdle(state, false);
}

void loop() {
  unsigned long now = millis();
  if (now - lastPoll > POLL_MS) {
    lastPoll = now;
    pollState();
    if (encounter.fresh && screen == SCR_IDLE) {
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
  TouchPoint tp = touchRead();
  if (tp.down) {
    Serial.printf("touch %d,%d screen=%d\n", tp.x, tp.y, (int)screen);
    if (screen == SCR_NOTES) { markFirstNoteRead(); screen = SCR_IDLE; lastPoll = 0; }
    else if (screen == SCR_ENCOUNTER) screen = SCR_IDLE;
    else if (tp.x > 380 && tp.y < 100) screen = SCR_NOTES;       // badge
    else if (tp.y > 400) screen = notesCount ? SCR_NOTES : SCR_ENCOUNTER;
    else screen = SCR_ENCOUNTER;                                  // tap pet
    redraw();
    delay(300);
  }
  delay(20);
}
