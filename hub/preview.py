#!/usr/bin/env python3
"""Terminal preview of the desk-companion idle screen.
Run over SSH: python3 ~/preview.py   (Ctrl+C to quit)
Shows what the DSI/ESP32 screen will show, from live brain data.
"""
import json
import time
import urllib.request
from pathlib import Path

BRAIN = "http://127.0.0.1:8090"
LOG = Path("/home/jking0/brain-data/transcript.jsonl")

SPRITE = [
    r"  /\_/\  ",
    r" ( o.o ) ",
    r"  > ^ <  ",
]


def get(path):
    try:
        with urllib.request.urlopen(BRAIN + path, timeout=5) as r:
            return json.load(r)
    except Exception:
        return None


def last_lines(n=4):
    try:
        lines = LOG.read_text().strip().splitlines()
        for raw in reversed(lines):
            ev = json.loads(raw)
            if ev.get("type") == "encounter":
                return [f"{t['speaker']}: {t['line']}"
                        for t in ev["transcript"][-n:]]
    except Exception:
        pass
    return ["(no encounters yet)"]


def bar(v, mx=5):
    return "#" * v + "-" * (mx - v)


while True:
    pets = get("/pets") or {}
    weather = get("/weather") or {}
    sched = get("/scheduler") or {}
    cheddar = pets.get("Cheddar", {})
    now = time.localtime()
    temp = weather.get("temp_f")
    weather_txt = f"{temp}F" if temp is not None else "--F"
    nxt = sched.get("next_in_seconds")
    nxt_txt = f"{nxt // 60}m" if nxt is not None else "?"
    out = []
    out.append("=" * 46)
    out.append(f"  {time.strftime('%I:%M %p', now)}   "
               f"{time.strftime('%a %b %d', now)}   {weather_txt}")
    out.append("=" * 46)
    for line in SPRITE:
        out.append("        " + line)
    out.append(f"        CHEDDAR  Lv.{cheddar.get('level', 1)}")
    out.append(f"  mood   [{bar(cheddar.get('mood', 0))}]")
    out.append(f"  energy [{bar(cheddar.get('energy', 0))}]")
    out.append(f"  next encounter in ~{nxt_txt}   "
               f"pets online: {len(pets)}")
    out.append("-" * 46)
    for line in last_lines():
        out.append("  > " + line[:42])
    mems = cheddar.get("memories", [])
    if mems:
        out.append("-" * 46)
        out.append("  remembers: " + mems[-1][:34])
    out.append("=" * 46)
    print("\033[H\033[J" + "\n".join(out), flush=True)
    time.sleep(5)
