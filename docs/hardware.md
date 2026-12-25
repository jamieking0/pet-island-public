# Hardware: keep it simple

Decision (2026-12-25): no extra sensors, no wiring, no soldering.
Each teammate needs exactly:

1. **Waveshare ESP32-S3-Touch-LCD-4** - square 4-inch 480x480
   capacitive touchscreen with ESP32-S3 built in (16MB flash,
   8MB PSRAM, Wi-Fi + Bluetooth). ~$42 at RobotShop when checked
   2026-12-24 (re-stocking then; recheck before ordering).
   The 4B variant (~$45) adds mic/speaker we do not use.
   **Recommended buy link (Amazon, sold by Waveshare, ships from
   Amazon, $44.99 when checked 2026-12-25):**
   https://www.amazon.com/dp/B0DCZGB5LH
   Verify before buying: 4inch, 480x480, 5-point capacitive
   touch, ESP32-S3, 16MB flash / 8MB PSRAM, Wi-Fi + BLE 5.
2. **USB-C cable + 5V power** (desk USB or wall brick, ~$10).
3. **3D-printed wedge housing** (print your own; OpenSCAD in housing/).

Per-person total target: under $80, realistically ~$56 + shipping.

Shared, already owned: Raspberry Pi 3 brain (llama.cpp +
Qwen2.5-0.5B), PetIsland Wi-Fi AP, hourly weather radio-swap.
The hub may later add the Waveshare 4.3" DSI screen (~$45,
on hold) so his pet lives on the Pi itself.

Explicitly NOT needed: presence sensors (LD2410 considered and
dropped for simplicity - free GPIO on the board is scarce anyway),
microphone, speaker, battery, SD card, desk PC (locked down).

Board revision warning: V1-V3 vs V4 differ in IO expander/helper
chip and touch interrupt pin. Check silkscreen on arrival;
firmware driver handling depends on it.

Island AP note (2026-12-25): ESP32 join failed until AP security
was forced to plain WPA2-AES:
  nmcli connection modify pet-island wifi-sec.key-mgmt wpa-psk \
    wifi-sec.proto rsn wifi-sec.pairwise ccmp wifi-sec.group ccmp \
    wifi-sec.pmf disable
Verified with XIAO ESP32S3: joined PetIsland, /health and /state
returned 200 every 10s.
