# Hub screen setup (Waveshare 4.3" DSI, 800x480)

The hub can drive a small touchscreen showing the clock, weather,
pairing code and every pet (`hub/display.py`, pygame fullscreen).

## Hardware

- Waveshare 4.3inch Capacitive Touch Display, 800x480 IPS, MIPI DSI
  (Pi 3B/3B+/4B/5 compatible). The Pi mounts behind the panel.
- Connect the DSI ribbon (contacts facing the right way per the
  Waveshare wiki) and supply 5V to the panel via the GPIO pins /
  included cable as the wiki describes for your revision.

## Enable the panel

Add to `/boot/firmware/config.txt` (keep only one `vc4-kms-v3d` line):

```
dtoverlay=vc4-kms-v3d
dtoverlay=vc4-kms-dsi-waveshare-panel-v2,4_3_inch_a
```

Older panel revisions use `vc4-kms-dsi-waveshare-panel,4_3_inch`
instead of the `-v2` overlay; if the screen stays blank, try that,
and check the exact overlay name in the Waveshare wiki for your
panel. Reboot after editing.

## Run the hub UI

```bash
sudo apt install -y python3-pygame
SDL_VIDEODRIVER=kmsdrm python3 ~/display.py
```

As a service (starts on boot, restarts on crash):

```bash
sudo tee /etc/systemd/system/pet-display.service >/dev/null <<'UNIT'
[Unit]
Description=Pet Island hub screen
After=brain.service
[Service]
User=jking0
Environment=SDL_VIDEODRIVER=kmsdrm
ExecStart=/usr/bin/python3 /home/jking0/display.py
Restart=always
[Install]
WantedBy=multi-user.target
UNIT
sudo systemctl enable --now pet-display
```

Adjust `User=` and the path to match your Pi. The UI is
featherweight (one API poll every 5s) so the LLM keeps the CPU;
if generation feels slower with the screen on, cap llama-server
threads at 3.
