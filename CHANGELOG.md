# Changelog

## Unreleased

- Sprite customization (color/ears/accessory) in the setup wizard,
  stored on-device and on the hub.
- Weather icons on the idle screen.
- Hub pairing: 6-digit code required to register a new pet.
- Hub screen app (`hub/display.py`) for a Pi display.

- First-boot setup wizard on the touchscreen: name your pet and
  yourself, pick the island Wi-Fi from a scan list, enter the
  password, choose a personality trait; config stored on-device (NVS),
  pet auto-registers with the hub.
- Settings screen: brightness, re-run setup, factory reset.
- Typed sticky notes with the on-screen keyboard, alongside presets.
- BLE discovery merged into companion firmware: advertise
  `PetIsland-<name>`, scan for nearby pets, report presence to the hub;
  idle screen shows who's near.
- Stats/friends, leave-a-message and quiet-mode screens.
- Encounter and notes screens.

- Hub brain: registry, personalities, memories, encounter scheduler,
  sticky notes, `/state` API, hourly weather radio-swap.
- Companion firmware: board-revision auto-detect, ST7701 display
  driver, GT911 touch, idle screen, island polling.
- Micro companion: XIAO ESP32S3 + expansion-board OLED.
- Parametric OpenSCAD wedge housing.
