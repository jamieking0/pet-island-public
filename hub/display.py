#!/usr/bin/env python3
"""Pet Island hub screen: fullscreen pygame UI for the Pi's DSI/HDMI display.
Shows clock, weather, pets, pairing code, last encounter. Reads the brain
API on localhost; featherweight so the LLM keeps the CPU.
Run: python3 display.py   (SDL_VIDEODRIVER=kmsdrm on Pi OS Lite)
"""
import json, time, urllib.request
import pygame

BRAIN = "http://127.0.0.1:8090"
BG, INK, DIM, CARD, ACC = (16,34,46),(255,255,255),(157,180,192),(41,69,90),(29,158,87)
PALETTE = [(253,140,0),(251,224,0),(0,200,80),(60,120,255),(248,0,248),(255,255,255)]

def get(path):
    try:
        with urllib.request.urlopen(BRAIN+path, timeout=3) as r:
            return json.loads(r.read())
    except Exception:
        return None

def draw_pet(scr, cx, cy, u, sprite):
    body = PALETTE[sprite.get("color",0) % 6]
    ears, acc = sprite.get("ears",0), sprite.get("accessory",0)
    def px(dx,dy,w,h,c): pygame.draw.rect(scr,c,(cx+dx*u,cy+dy*u,w*u,h*u))
    if ears==0: px(-4,-6,2,2,body); px(2,-6,2,2,body)
    elif ears==1: px(-6,-4,2,5,body); px(4,-4,2,5,body)
    else: px(-1,-7,2,3,body)
    px(-5,-4,10,8,body); px(-3,0,6,4,(255,243,214))
    px(-3,-3,2,2,(30,30,30)); px(1,-3,2,2,(30,30,30)); px(-1,1,2,1,(30,30,30))
    px(-4,4,8,3,body)
    if acc==1: px(-1,-8,2,2,(248,0,0)); px(-3,-7,2,1,(248,0,0)); px(1,-7,2,1,(248,0,0))
    elif acc==2: px(-4,-8,8,2,(41,69,90)); px(-3,-10,6,2,(41,69,90))
    elif acc==3: px(-4,-3,3,1,(30,30,30)); px(1,-3,3,1,(30,30,30)); px(-1,-3,2,1,(30,30,30))

def main():
    pygame.init()
    scr = pygame.display.set_mode((800,480), pygame.FULLSCREEN)
    pygame.mouse.set_visible(False)
    big = pygame.font.Font(None, 110); mid = pygame.font.Font(None, 44)
    small = pygame.font.Font(None, 32)
    data, last = {}, 0
    while True:
        for e in pygame.event.get():
            if e.type == pygame.KEYDOWN and e.key == pygame.K_ESCAPE:
                return
        if time.time() - last > 5:
            last = time.time()
            data = {"pets": get("/pets") or {}, "pair": get("/pair") or {},
                    "weather": get("/weather") or {}}
        scr.fill(BG)
        now = time.strftime("%I:%M %p").lstrip("0")
        scr.blit(big.render(now, True, INK), (36,28))
        scr.blit(mid.render(time.strftime("%A, %B %d"), True, DIM), (40,140))
        w = data.get("weather", {})
        if w.get("temp_f") is not None:
            scr.blit(mid.render(f"{w['temp_f']:.0f}F", True, INK), (640,44))
        code = data.get("pair", {}).get("code", "------")
        pygame.draw.rect(scr, CARD, (36,210,340,110), border_radius=14)
        scr.blit(small.render("Pairing code for new pets", True, DIM), (56,226))
        scr.blit(mid.render(code, True, ACC), (56,258))
        pets = list(data.get("pets", {}).items())[:6]
        for i,(name,p) in enumerate(pets):
            x = 70 + i*125
            draw_pet(scr, x, 405, 6, p.get("sprite", {}))
            t = small.render(name[:10], True, INK)
            scr.blit(t, (x - t.get_width()//2, 448))
        if not pets:
            scr.blit(small.render("No pets yet - set one up and enter the pairing code",
                                  True, DIM), (36,400))
        pygame.display.flip()
        time.sleep(0.2)

if __name__ == "__main__":
    main()
