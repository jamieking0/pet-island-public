#!/usr/bin/env python3
"""Hourly radio swap: drop island AP, join weather SSID, fetch
weather + time, restore island. Always restores AP, even on error.
Config: ~/brain-data/weather-config.json
  {"ssid": "YOUR_UPSTREAM_WIFI", "lat": 0.0, "lon": 0.0}
Result: ~/brain-data/weather.json
Run hourly via systemd timer or cron. Needs sudo for nmcli.
"""
import json
import subprocess
import time
import urllib.request
from pathlib import Path

DATA = Path("/home/jking0/brain-data")
CFG = json.loads((DATA / "weather-config.json").read_text())


def nmcli(*args, timeout=60):
    return subprocess.run(["nmcli", *args], capture_output=True,
                          text=True, timeout=timeout)


def fetch_weather():
    url = ("https://api.open-meteo.com/v1/forecast"
           f"?latitude={CFG['lat']}&longitude={CFG['lon']}"
           "&current=temperature_2m,weather_code"
           "&temperature_unit=fahrenheit&timezone=auto")
    with urllib.request.urlopen(url, timeout=30) as resp:
        data = json.load(resp)
    cur = data["current"]
    out = {"temp_f": cur["temperature_2m"],
           "weather_code": cur["weather_code"],
           "fetched_at": time.strftime("%Y-%m-%dT%H:%M:%S")}
    (DATA / "weather.json").write_text(json.dumps(out, indent=2))
    return out


def main():
    ssid = CFG["ssid"]
    try:
        nmcli("connection", "down", "pet-island")
        # Open network: connect (creates profile if needed).
        r = nmcli("device", "wifi", "connect", ssid, "ifname", "wlan0",
                  timeout=90)
        if r.returncode != 0:
            raise RuntimeError(f"join {ssid} failed: {r.stderr.strip()}")
        time.sleep(3)
        print("weather:", fetch_weather())
    except Exception as e:
        print("weather swap error:", e)
    finally:
        # Island always comes back.
        nmcli("connection", "down", ssid)
        r = nmcli("connection", "up", "pet-island", timeout=90)
        print("island restored:", r.returncode == 0)


if __name__ == "__main__":
    main()
