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
void drawPetEx(int cx, int cy, int u, bool blink, int color, int ears, int acc);
uint16_t spriteColor(int idx);

struct Friend { String name; String owner; int mood=3, level=1, energy=5; };
void drawStats(const PetState& s, const Friend* f, int count);
void drawMessage(const PetState& s, const String& to, const char* phrase, bool sent);
void drawQuiet(const PetState& s);
