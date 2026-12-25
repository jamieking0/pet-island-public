#pragma once
#include <Arduino.h>
#include "idle.h"
struct Config {
  String pet = "Cheddar", owner = "", ssid = "PetIsland", pass = "";
  String trait = "cheerful and dramatic about snacks";
  int brightness = 80; bool configured = false;
  int spriteColor = 0, spriteEars = 0, spriteAcc = 0; String pairCode = "";
};
Config& cfg();
void cfgLoad(); void cfgSave(); void cfgReset();
void wizardBegin(); void wizardDraw();
bool wizardTouch(int x, int y);  // true when setup finished
void drawSettings(const PetState& s);
int settingsTouch(int x, int y); // 0 none 1 close 2 brightness 3 rerun wizard 4 reset
// Generic keyboard (typed notes)
void kbBegin(const String& titleText, const String& initial);
void kbDraw();
bool kbTouchEntry(int x, int y);  // true when DONE
String kbEntry();
