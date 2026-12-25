#pragma once
#include <Arduino.h>
#include "idle.h"
struct EncounterLine { String speaker; String line; };
struct Encounter {
  String scene; String a; String b;
  EncounterLine lines[8]; int count = 0; bool fresh = false;
};
struct Note { String from; String text; String ts; };
void drawEncounter(const PetState& s, const Encounter& e);
void drawNotes(const PetState& s, const Note* notes, int count);
void drawPet(int cx, int cy, int u, bool blink, uint16_t body);
