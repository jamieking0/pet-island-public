# ESP32 Companion Firmware Design

Target: Waveshare ESP32-S3-Touch-LCD-4 (480x480 capacitive,
16MB flash, 8MB PSRAM). Stack: PlatformIO + Arduino core + LVGL.
One firmware image for every companion; identity comes from config.

## Principles
- Island only: joins PetIsland (10.42.0.1), never your existing network.
- Dumb terminal, smart brain: pet state, personalities, memories,
  scheduling all live on the Pi. Firmware renders and reports.
- Offline graceful: if the brain is unreachable, idle clock + sprite
  still work; banner shows "brain offline", retry with backoff.
- No speaker, no mic. Text and touch only.

## Screens (LVGL)
1. Idle (default): big time, date, weather temp/icon, sprite
   (animated idle/blink/sleep), mood + level, last battle-log
   line, nearby-pet count. Sprite dresses for weather.
2. Encounter: two sprites, speech bubbles alternating as lines
   arrive, battle-log narration at bottom. Auto-returns to idle.
3. Sticky notes: list of notes left for owner; tap to read,
   dismiss marks read on brain.
4. Stats/friends: level, XP, mood, energy, per-pet friendship.
5. Leave a message: pick recipient pet, on-screen keyboard,
   posts note to brain.
6. Quiet mode: long-press toggles; dimmed sleepy sprite + clock.
   Quiet hours from config auto-enter/exit.
7. Settings: brightness, quiet hours, re-run setup steps,
   firmware version, brain connection status.

## Sprite system
One base body, parameterized: palette, ears (cat/round/antenna/
leaf/visor), eyes, accessory. Drawn as LVGL vector shapes or
pre-rendered frames in flash; states: idle, blink, happy, sleepy,
talking, surprised. Weather overlays: scarf, sunglasses, umbrella.

## Networking
- Wi-Fi station to PetIsland; brain at http://10.42.0.1:8090.
- Poll GET /state?pet=NAME every 10s (needs adding to brain):
  own stats, weather, time, unread notes, pending encounter
  lines, nearby pets. One endpoint, one request.
- POST /register on setup; POST /note for messages;
  POST /presence for the optional presence-sensor upgrade.
- Time from brain payload (Pi syncs hourly); RTC free-runs
  between polls. No NTP to the outside.
- OTA: brain serves firmware binary on island; device checks
  version in /state, downloads + flashes itself, keeps config.

## BLE discovery
- Advertise: pet name + owner + sprite id (manufacturer data).
- Scan 5s every 60s; nearby list with RSSI reported to brain
  in next poll. Brain decides encounters (presence + energy).
- BLE is discovery only; all data flows over island Wi-Fi.

## Presence (optional upgrade)
The base kit is one board plus USB power - no wiring, no soldering.
Away/present is approximated with quiet hours, touch activity, BLE
neighbours seen, and manual quiet mode (long-press), and encounters
run on scheduler + energy.

Optional upgrade: add an LD2410 mmWave presence sensor (UART,
hides behind the plastic housing, detects a stationary person and
reports distance). With it, the pet can wake and greet you when you
sit down, go sleepy when the desk is empty, and report real presence
to the brain via POST /presence so encounters can prefer owners who
are actually around. Check your board revision exposes a spare UART
before ordering.

## Setup wizard (first boot, all on-device)
1. Hatch/welcome 2. Pet name + owner (keyboard)
3. Sprite creator with live preview
4. Personality trait chips + optional custom line
5. Catchphrase 6. Join PetIsland (password) + pairing code
7. Quiet hours + brightness 8. Register with brain -> idle.
Config in NVS, mirrored to brain at registration.

## Brain additions needed
- GET /state aggregate endpoint; encounter line streaming via
  poll cursor; POST /presence; pairing-code check on /register;
  firmware version + binary serving for OTA.

## Build/flash
- PlatformIO; GitHub Actions builds on tag, attaches binary to
  release. First flash via USB; updates via hub OTA.
