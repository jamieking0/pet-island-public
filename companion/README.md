# Companion firmware

PlatformIO project. Skeleton stage: island join + /state poll
over serial. Display (ST7701/GT911), LVGL screens, BLE discovery,
setup wizard, and Pi OTA come next.

Build: `pio run`  Flash: `pio run -t upload`  Monitor: `pio device monitor`
Set ISLAND_PASSWORD locally for bench tests; never commit it.
