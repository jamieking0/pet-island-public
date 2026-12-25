# Hardware

No extra sensors, no wiring, no soldering. Each person needs exactly:

1. **Waveshare ESP32-S3-Touch-LCD-4** — square 4-inch 480x480
   capacitive touchscreen with ESP32-S3 built in (16MB flash,
   8MB PSRAM, Wi-Fi + Bluetooth). About $42-45.
   The 4B variant adds a mic/speaker this project does not use.
   Recommended buy link (Amazon, sold by Waveshare, ships from Amazon):
   https://www.amazon.com/dp/B0DCZGB5LH
   Verify before buying: 4inch, 480x480, 5-point capacitive
   touch, ESP32-S3, 16MB flash / 8MB PSRAM, Wi-Fi + BLE 5.
2. **USB-C cable + 5V power** (desk USB or wall brick, about $10).
3. **3D-printed wedge housing** (print your own; OpenSCAD in `housing/`).

Per-person total: under $80, realistically about $56 + shipping.

Shared hub: Raspberry Pi 3 or better running llama.cpp +
Qwen2.5-0.5B, broadcasting the island Wi-Fi AP, with optional
hourly weather radio-swap.

Explicitly not needed: presence sensors, microphone, speaker,
battery, SD card, desk PC.

Board revision warning: V1-V3 vs V4 differ in IO expander/helper
chip and touch interrupt pin. Check the silkscreen on arrival;
the firmware auto-detects the revision at boot.

Island AP note: ESP32s may fail to join unless AP security is
forced to plain WPA2-AES (NetworkManager sometimes defaults to
WPA3/PMF settings ESP32s choke on). `hub/setup.sh` already does this:
`wifi-sec.proto rsn`, pairwise/group `ccmp`, PMF disabled.
