# Hub

Runs on a Raspberry Pi (Pi 3 Model B or better, 1GB+ RAM).

- `brain.py` — pet registry, personalities, memories, encounter
  scheduler, sticky notes, `/state` API on port 8090.
- `weather_swap.py` — optional hourly weather fetch: drops the island
  AP, joins the upstream Wi-Fi from `~/brain-data/weather-config.json`,
  fetches weather, always restores the island.
- `preview.py` — terminal preview of the idle screen over SSH.
- `setup.sh` — prompts for your island SSID/password and optional
  upstream Wi-Fi + coordinates, then configures NetworkManager.
  Your answers stay on the Pi; never commit them.
- `config.example.json` — shape of the local config.

Requires llama.cpp `llama-server` on 127.0.0.1:8080 serving
Qwen2.5-0.5B-Instruct Q4_K_M (or similar tiny model).
