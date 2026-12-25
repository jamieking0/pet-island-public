#pragma once
#include <Arduino.h>
struct PetState {
  String name = "Cheddar";
  int mood = 3, energy = 5, level = 1, notes = 0;
  String timeStr = "--:--";
  String dateStr = "";
  float tempF = NAN;
  String logLine = "waiting for brain...";
  bool online = false;
  String memories[3]; int memoryCount = 0;
  String nearby;
  int spriteColor=0, spriteEars=0, spriteAcc=0, weatherCode=-1;  // comma list from BLE scan
};
void drawIdle(const PetState& s, bool blink);
