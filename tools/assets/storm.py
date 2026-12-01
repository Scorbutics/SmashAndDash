#!/usr/bin/env python3
"""The pictures and the thunder of the storms (Menu/storm_ring.png, storm_cloud.png, Sounds/storm_thunder.wav), made here : no sample."""
import math
import random
import struct
import wave
from PIL import Image, ImageDraw, ImageFilter

random.seed(5)
S = 4
ring = Image.new("RGBA", (76 * S, 52 * S), (0, 0, 0, 0))
d = ImageDraw.Draw(ring)
for k in range(64):
    a, b = k / 64 * 360, (k + 1.6) / 64 * 360
    wide = int((3 + 2 * math.sin(k * 0.35)) * S / 2)
    d.arc((4 * S, 4 * S, 72 * S, 48 * S), a, b, fill=(255, 250, 225, 255), width=max(2, wide))
ring.resize((76, 52), Image.LANCZOS).save("Menu/storm_ring.png")
cloud = Image.new("RGBA", (96 * S, 80 * S), (0, 0, 0, 0))
d = ImageDraw.Draw(cloud)
for x, y, r in ((48, 30, 22), (28, 36, 17), (70, 36, 16), (40, 22, 14), (58, 22, 13)):
    d.ellipse(((x - r) * S, (y - r * 0.8) * S, (x + r) * S, (y + r * 0.8) * S), fill=(38, 34, 50, 235))
cloud = cloud.filter(ImageFilter.GaussianBlur(S * 1.2))
d = ImageDraw.Draw(cloud)
d.polygon([(x * S, y * S) for x, y in ((50, 42), (38, 60), (47, 60), (42, 76), (60, 54), (50, 54), (57, 42))], fill=(255, 246, 205, 255), outline=(27, 23, 18, 255))
cloud.resize((96, 80), Image.LANCZOS).save("Menu/storm_cloud.png")
# The clouds seen from above (the roof of a tower) : white, and those of the storm
for name, tone, alpha in (("roof_cloud", (246, 244, 238), 150), ("roof_storm", (44, 42, 64), 190)):
    top = Image.new("RGBA", (300 * S, 170 * S), (*tone, 0))
    d = ImageDraw.Draw(top)
    for k in range(30):
        x, y = 150 + random.gauss(0, 56), 86 + random.gauss(0, 18)
        r = 34 * max(0.35, 1 - abs(x - 150) / 160)
        shade = random.randint(-12, 12)
        d.ellipse(((x - r) * S, (y - r * 0.66) * S, (x + r) * S, (y + r * 0.66) * S), fill=(*(max(0, min(255, c + shade)) for c in tone), alpha))
    top.filter(ImageFilter.GaussianBlur(S * 7)).resize((300, 170), Image.LANCZOS).save(f"Menu/{name}.png")
random.seed(6)
RATE, low, mid = 22050, 0.0, 0.0
with wave.open("Sounds/storm_thunder.wav", "wb") as out:
    out.setnchannels(1), out.setsampwidth(2), out.setframerate(RATE)
    rolls = [(0.0, 1.0)] + [(0.25 + random.random() * 1.3, 0.25 + random.random() * 0.4) for _ in range(6)]
    data = []
    for i in range(int(2.6 * RATE)):
        t, n = i / RATE, random.uniform(-1, 1)
        low += (n - low) * 0.02
        mid += (n - mid) * 0.18
        loud = sum(g * min(1, (t - at) / 0.02) * math.exp(-(t - at) * 3.2) for at, g in rolls if t >= at)
        crack = math.exp(-t * 14) * mid * 0.6
        value = (low * 5.5 * loud + crack) * min(1, (2.6 - t) / 0.4)
        data.append(int(max(-1, min(1, value * 0.8)) * 32000))
    out.writeframes(struct.pack(f"<{len(data)}h", *data))
