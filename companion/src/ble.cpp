#include "ble.h"
#include <BLE.h>  // Arduino-ESP32 core 4.x BLE API
static String selfName;
static bool bleOk = false;
void bleBegin(const String& petName) {
  selfName = petName;
  String advName = "PetIsland-" + petName;
  BTStatus st = BLE.begin(advName.c_str());
  if (!st) { Serial.printf("BLE init failed: %s\n", st.toString()); return; }
  BLEAdvertising adv = BLE.getAdvertising();
  BLEAdvertisementData data;
  data.setName(advName);
  String marker = "PET1" + petName;
  data.setManufacturerData(0xFFFF, (const uint8_t*)marker.c_str(), marker.length());
  adv.setAdvertisementData(data);
  adv.setScanResponse(true);
  adv.start();
  bleOk = true;
  Serial.printf("BLE advertising %s\n", advName.c_str());
}
int bleScanNearby(String* names, int maxNames) {
  if (!bleOk) return 0;
  BLEScan scan = BLE.getScan();
  scan.setActiveScan(true);
  auto results = scan.startBlocking(2000);
  int found = 0;
  for (auto dev : results) {
    if (found >= maxNames) break;
    String n = dev.getName();
    if (!n.startsWith("PetIsland-")) continue;
    String pet = n.substring(10);
    if (pet == selfName || !pet.length()) continue;
    bool dup = false;
    for (int j = 0; j < found; j++) if (names[j] == pet) dup = true;
    if (!dup) names[found++] = pet;
  }
  Serial.printf("BLE scan: %d nearby pets\n", found);
  return found;
}
