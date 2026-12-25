#!/usr/bin/env python3
"""Desk companion brain service for pib3.

Sits in front of llama-server (127.0.0.1:8080) and owns everything
the model should not: pet registry, personalities, encounter
scheduling logic, sticky notes, transcript log, memories.

Stdlib only. Run: python3 brain.py  (listens on 127.0.0.1:8090)
State lives in ~/brain-data/ as JSON/JSONL so it is easy to inspect.
"""
import json
import secrets
import os
import random
import threading
import time
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlparse, parse_qs

LLAMA_URL = "http://127.0.0.1:8080/v1/chat/completions"
DATA = Path.home() / "brain-data"
DATA.mkdir(exist_ok=True)
PETS_FILE = DATA / "pets.json"
NOTES_FILE = DATA / "notes.json"
PAIR_FILE = DATA / "pairing.json"
LOG_FILE = DATA / "transcript.jsonl"
SCHED_FILE = DATA / "scheduler.json"

# Locked generation settings (tested 2026-12-25 on pib3).
GEN = {
    "max_tokens": 40,
    "temperature": 0.9,
    "repeat_penalty": 1.25,
    "frequency_penalty": 0.4,
    "seed": -1,
    "stop": ["\n"],
}

WRAPPER = (
    "Speak directly to {other}. Dialogue only, no narration. "
    "Reply with ONE short sentence, under 15 words. "
    "Friendly and kind. Never claim to be human."
)

SEED_PETS = {
    "Cheddar": {
        "owner": "You",
        "personality": "You are Cheddar, a cheerful pixel pet cat on your desk. "
                       "You love cheese, naming everyday objects, and being dramatic about snacks.",
        "memories": [],
        "mood": 3, "level": 1, "energy": 5,
    },
    "Biscuit": {
        "owner": "TBD",
        "personality": "You are Biscuit, a sleepy, dry-witted pixel pet on the next desk. "
                       "You pretend not to care but secretly enjoy Cheddar's nonsense.",
        "memories": [],
        "mood": 2, "level": 1, "energy": 5,
    },
}

lock = threading.Lock()          # one generation at a time, Pi 3 rules
gen_lock = threading.Lock()
events = []                      # recent events for /state polling
event_seq = 0
presence = {}                    # pet -> {"present": bool, "ts": ...}
FIRMWARE_VERSION = "0.1.0"


def pair_code():
    """Current hub pairing code; created on first use, shown on hub screen."""
    if PAIR_FILE.exists():
        return json.loads(PAIR_FILE.read_text())["code"]
    code = f"{secrets.randbelow(1000000):06d}"
    save_json(PAIR_FILE, {"code": code})
    return code

def load_json(path, default):
    if path.exists():
        return json.loads(path.read_text())
    return default


def save_json(path, data):
    path.write_text(json.dumps(data, indent=2))


pets = load_json(PETS_FILE, SEED_PETS)
notes = load_json(NOTES_FILE, [])
save_json(PETS_FILE, pets)

SCENES = [
    "{a} and {b} just noticed each other nearby.",
    "A nearby printer just made a loud weird noise.",
    "Someone left a snack unattended on the desk.",
    "It is suspiciously quiet around here right now.",
    "{a} has been staring at the desk plant for a while.",
    "A meeting just ended and everyone is stretching.",
    "{b} just woke up from a nap.",
    "The lights flickered for a second.",
]

sched = load_json(SCHED_FILE, {
    "enabled": True,
    "min_minutes": 20,
    "max_minutes": 45,
    "quiet_start": 22,      # no encounters 22:00-07:00 local
    "quiet_end": 7,
    "turns": 6,
    "next_at": 0,
    "last_pair": None,
    "last_at": None,
})


def save_sched():
    save_json(SCHED_FILE, sched)


def in_quiet_hours():
    hour = time.localtime().tm_hour
    start, end = sched["quiet_start"], sched["quiet_end"]
    if start == end:
        return False
    if start < end:
        return start <= hour < end
    return hour >= start or hour < end


def schedule_next():
    delay = random.uniform(sched["min_minutes"], sched["max_minutes"]) * 60
    sched["next_at"] = time.time() + delay
    save_sched()
    return delay


def pick_pair():
    names = [n for n, pet in pets.items() if pet.get("energy", 5) >= 1]
    if len(names) < 2:
        return None
    pairs = [(a, b) for i, a in enumerate(names) for b in names[i + 1:]]
    fresh = [pr for pr in pairs if list(pr) != sched.get("last_pair")]
    return random.choice(fresh or pairs)


def scheduler_loop():
    # Energy regen: +1 every 30 min, cap 5.
    last_regen = time.time()
    if not sched.get("next_at"):
        schedule_next()
    while True:
        time.sleep(20)
        try:
            now = time.time()
            if now - last_regen >= 1800:
                last_regen = now
                with lock:
                    for pet in pets.values():
                        pet["energy"] = min(5, pet.get("energy", 5) + 1)
                    save_json(PETS_FILE, pets)
            if not sched["enabled"] or now < sched["next_at"]:
                continue
            if in_quiet_hours():
                sched["next_at"] = now + 1800
                save_sched()
                continue
            pair = pick_pair()
            if not pair:
                sched["next_at"] = now + 600
                save_sched()
                continue
            a, b = pair
            scene = random.choice(SCENES).format(a=a, b=b)
            run_encounter(a, b, turns=int(sched["turns"]), scene=scene)
            sched["last_pair"] = [a, b]
            sched["last_at"] = time.strftime("%Y-%m-%dT%H:%M:%S")
            schedule_next()
        except Exception as e:
            log_event({"type": "scheduler_error", "error": str(e)})
            sched["next_at"] = time.time() + 600
            save_sched()



def log_event(event):
    global event_seq
    event["ts"] = time.strftime("%Y-%m-%dT%H:%M:%S")
    with lock:
        event_seq += 1
        event["id"] = event_seq
        events.append(event)
        del events[:-50]
    with open(LOG_FILE, "a") as f:
        f.write(json.dumps(event) + "\n")


def generate(pet_name, other_name, history):
    pet = pets[pet_name]
    system = pet["personality"] + " " + WRAPPER.format(other=other_name)
    if pet.get("memories"):
        system += " Things you remember: " + "; ".join(pet["memories"][-3:])
    body = json.dumps({
        "messages": [{"role": "system", "content": system}] + history[-4:],
        **GEN,
    }).encode()
    req = urllib.request.Request(
        LLAMA_URL, data=body, headers={"Content-Type": "application/json"})
    with gen_lock:  # queue: one conversation at a time
        with urllib.request.urlopen(req, timeout=180) as resp:
            data = json.load(resp)
    text = data["choices"][0]["message"]["content"].strip().strip('"')
    for name in pets:
        if text.startswith(name + ":"):
            text = text[len(name) + 1:].strip()
    # Enforce brevity in code; the tiny model ignores length pleas.
    import re
    m = re.search(r"[.!?]\s", text)
    if m:
        text = text[:m.start() + 1]
    words = text.split()
    if len(words) > 18:
        text = " ".join(words[:18]).rstrip(",;:") + "..."
    return text


def raw_generate(system, user, max_tokens=30, temperature=0.5):
    body = json.dumps({
        "messages": [{"role": "system", "content": system},
                     {"role": "user", "content": user}],
        "max_tokens": max_tokens, "temperature": temperature,
        "repeat_penalty": 1.2, "seed": -1, "stop": ["\n"],
    }).encode()
    req = urllib.request.Request(
        LLAMA_URL, data=body, headers={"Content-Type": "application/json"})
    with gen_lock:
        with urllib.request.urlopen(req, timeout=180) as resp:
            data = json.load(resp)
    return data["choices"][0]["message"]["content"].strip().strip('"')


def write_memories(a, b, transcript):
    """After an encounter, each pet keeps one short memory of it."""
    convo = "\n".join(f"{t['speaker']}: {t['line']}" for t in transcript)
    for name, other in ((a, b), (b, a)):
        try:
            mem = raw_generate(
                f"You are {name}, a pixel pet. Write ONE short memory "
                f"(under 12 words) of this chat with {other}, from your "
                f"point of view, starting with 'I'.",
                convo)
        except Exception:
            mem = f"I chatted with {other}."
        mem = " ".join(mem.split()[:14]).strip()
        if not mem:
            continue
        with lock:
            mems = pets[name].setdefault("memories", [])
            if mem not in mems:
                mems.append(mem)
            pets[name]["memories"] = mems[-20:]  # keep latest 20
            save_json(PETS_FILE, pets)
        log_event({"type": "memory", "pet": name, "memory": mem})


def run_encounter(a, b, turns=6, scene=None):
    histories = {a: [], b: []}
    opener = scene or f"{a} and {b} just noticed each other nearby."
    histories[b].append({"role": "user", "content": opener})
    transcript = [{"speaker": "scene", "line": opener}]
    speaker, listener = b, a
    for _ in range(turns):
        line = generate(speaker, listener, histories[speaker])
        transcript.append({"speaker": speaker, "line": line})
        histories[speaker].append({"role": "assistant", "content": line})
        histories[listener].append(
            {"role": "user", "content": f"{speaker} says: {line}"})
        speaker, listener = listener, speaker
    with lock:
        for name in (a, b):
            pets[name]["energy"] = max(0, pets[name].get("energy", 5) - 1)
        save_json(PETS_FILE, pets)
    log_event({"type": "encounter", "pets": [a, b], "transcript": transcript})
    write_memories(a, b, transcript)
    return transcript


class Handler(BaseHTTPRequestHandler):
    def _send(self, code, obj):
        body = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _body(self):
        length = int(self.headers.get("Content-Length", 0))
        return json.loads(self.rfile.read(length) or b"{}")

    def do_GET(self):
        url = urlparse(self.path)
        if url.path == "/health":
            self._send(200, {"status": "ok", "pets": list(pets)})
        elif url.path == "/pets":
            self._send(200, pets)
        elif url.path == "/pair":
            self._send(200, {"code": pair_code()})
        elif url.path == "/weather":
            wf = DATA / "weather.json"
            self._send(200, json.loads(wf.read_text()) if wf.exists()
                       else {"temp_f": None, "weather_code": None})
        elif url.path == "/scheduler":
            out = dict(sched)
            out["next_in_seconds"] = max(0, int(sched["next_at"] - time.time()))
            out["quiet_now"] = in_quiet_hours()
            self._send(200, out)
        elif url.path == "/state":
            q = parse_qs(url.query)
            name = q.get("pet", [None])[0]
            since = int(q.get("since", ["0"])[0])
            if name not in pets:
                self._send(404, {"error": "unknown pet"})
                return
            wf = DATA / "weather.json"
            pet = pets[name]
            self._send(200, {
                "pet": name, "owner": pet.get("owner", ""),
                "mood": pet.get("mood", 3), "level": pet.get("level", 1),
                "energy": pet.get("energy", 5),
                "memories": pet.get("memories", [])[-3:],
                "time": time.strftime("%Y-%m-%dT%H:%M:%S"),
                "epoch": int(time.time()),
                "weather": json.loads(wf.read_text()) if wf.exists()
                           else {"temp_f": None, "weather_code": None},
                "notes": [n for n in notes if n["to"] == name
                          and not n.get("read")],
                "events": [e for e in events if e["id"] > since],
                "event_cursor": event_seq,
                "presence": presence,
                "pets_online": list(pets),
                "pets": [{"name": n, "owner": q.get("owner", ""),
                          "mood": q.get("mood", 3), "level": q.get("level", 1),
                          "energy": q.get("energy", 5), "sprite": q.get("sprite", {})}
                         for n, q in pets.items()],
                "quiet_now": in_quiet_hours(),
                "firmware_version": FIRMWARE_VERSION,
            })
        elif url.path == "/notes":
            to = parse_qs(url.query).get("to", [None])[0]
            self._send(200, [n for n in notes if to is None or n["to"] == to])
        else:
            self._send(404, {"error": "not found"})

    def do_POST(self):
        try:
            data = self._body()
            if self.path == "/register":
                name = data["name"]
                if name not in pets and str(data.get("pair_code", "")) != pair_code():
                    self._send(403, {"error": "bad pairing code"})
                    return
                with lock:
                    pets[name] = {
                        "owner": data.get("owner", ""),
                        "personality": data["personality"],
                        "memories": pets.get(name, {}).get("memories", []),
                        "mood": 3, "level": 1, "energy": 5,
                        "sprite": data.get("sprite", {"color": 0, "ears": 0, "accessory": 0}),
                    }
                    save_json(PETS_FILE, pets)
                log_event({"type": "register", "pet": name})
                self._send(200, {"registered": name})
            elif self.path == "/pair/rotate":
                code = f"{secrets.randbelow(1000000):06d}"
                save_json(PAIR_FILE, {"code": code})
                self._send(200, {"code": code})
            elif self.path == "/encounter":
                a, b = data["a"], data["b"]
                if a not in pets or b not in pets:
                    self._send(400, {"error": "unknown pet"})
                    return
                transcript = run_encounter(
                    a, b, turns=int(data.get("turns", 6)),
                    scene=data.get("scene"))
                self._send(200, {"transcript": transcript})
            elif self.path == "/scheduler":
                for key in ("enabled", "min_minutes", "max_minutes",
                            "quiet_start", "quiet_end", "turns"):
                    if key in data:
                        sched[key] = data[key]
                if data.get("trigger_now"):
                    sched["next_at"] = 0
                elif data.get("reschedule"):
                    schedule_next()
                save_sched()
                self._send(200, sched)
            elif self.path == "/presence":
                presence[data["pet"]] = {
                    "present": bool(data["present"]),
                    "nearby": data.get("nearby", []),
                    "ts": time.strftime("%Y-%m-%dT%H:%M:%S")}
                log_event({"type": "presence", "pet": data["pet"],
                           "present": bool(data["present"])})
                self._send(200, {"ok": True})
            elif self.path == "/note/read":
                with lock:
                    for n in notes:
                        if n["to"] == data["to"] and n["ts"] == data["ts"]:
                            n["read"] = True
                    save_json(NOTES_FILE, notes)
                self._send(200, {"ok": True})
            elif self.path == "/note":
                note = {"from": data["from"], "to": data["to"],
                        "text": data["text"],
                        "ts": time.strftime("%Y-%m-%dT%H:%M:%S")}
                with lock:
                    notes.append(note)
                    save_json(NOTES_FILE, notes)
                log_event({"type": "note", **note})
                self._send(200, {"saved": note})
            else:
                self._send(404, {"error": "not found"})
        except Exception as e:  # keep the brain alive no matter what
            self._send(500, {"error": str(e)})

    def log_message(self, *args):
        pass


if __name__ == "__main__":
    threading.Thread(target=scheduler_loop, daemon=True).start()
    host = os.environ.get("BRAIN_HOST", "0.0.0.0")
    print(f"brain listening on {host}:8090, pets:", list(pets))
    ThreadingHTTPServer((host, 8090), Handler).serve_forever()
