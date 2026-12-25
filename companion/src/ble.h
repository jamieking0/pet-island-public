#pragma once
#include <Arduino.h>
// BLE discovery: advertise PetIsland-<name>, scan for other pets.
// Proven on XIAO combined Wi-Fi+BLE test 2026-12-25.
void bleBegin(const String& petName);
// Blocking ~2s scan. Fills names[] with nearby pet names, returns count.
int bleScanNearby(String* names, int maxNames);
