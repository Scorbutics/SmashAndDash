#!/usr/bin/env python3
"""The pictures of the attacks (Sprites/Fight/<id>.png, the key "id" of Data/Skills/*.ini) : a sheet of 2 x 2 frames of 32 px, on the
colour key of the game (190, 151, 255), in pixel art (the first ones, 0 to 14, have frames of their own size : 24, 32 or 36 px). A projectile flies
with its 4 frames (its hitbox : half a frame, CustomEntityManager::createSkill), a contact shows them once where it hits, twice as big, and
an Area or Self attack around its user (BattleSystem). Each frame is drawn 4 times bigger, then reduced (nearest), then outlined a pixel
darker than its colours.

  tools/assets/skill_sprites.py              writes the pictures made here
  tools/assets/skill_sprites.py --sheet F    and a contact sheet of every picture, 3 times bigger, in F
The marks of the battles too (GUIBattle : the arrow over the player's chromis, the impact, the rings under the fighters), smooth.
"""
import math
import os
import sys

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "Sprites/Fight")
KEY = (190, 151, 255, 255)
FRAME = 32
# The size of a frame of the picture being drawn (the first pictures have their own : 24 or 36 px ; a projectile's hitbox is half a frame,
# so a picture made again keeps its size)
SIZE = [FRAME]
UP = 4
BIG = FRAME * UP
C = BIG / 2


def frame():
    image = Image.new("RGBA", (BIG, BIG), (0, 0, 0, 0))
    return image, ImageDraw.Draw(image)


def circle(d, x, y, r, fill):
    d.ellipse((x - r, y - r, x + r, y + r), fill=fill)


def ring(d, x, y, r, width, fill):
    d.ellipse((x - r, y - r, x + r, y + r), outline=fill, width=width)


def star(d, x, y, outer, inner, points, turn, fill):
    pts = []
    for i in range(points * 2):
        r = outer if i % 2 == 0 else inner
        a = turn + math.pi * i / points - math.pi / 2
        pts.append((x + r * math.cos(a), y + r * math.sin(a)))
    d.polygon(pts, fill=fill)


def rotated(points, x, y, angle):
    c, s = math.cos(angle), math.sin(angle)
    return [(x + px * c - py * s, y + px * s + py * c) for px, py in points]


def darker(color, by=0.55):
    return tuple(int(v * by) for v in color[:3]) + (255,)


def finish(image, outline=True, size=None):
    FRAME = size or SIZE[0]
    small = image.resize((FRAME, FRAME), Image.NEAREST)
    pixels = small.load()
    # No half transparency : the colour key
    for y in range(FRAME):
        for x in range(FRAME):
            r, g, b, a = pixels[x, y]
            pixels[x, y] = (r, g, b, 255) if a >= 128 else (0, 0, 0, 0)
    if not outline:
        return small
    out = small.copy()
    o = out.load()
    for y in range(FRAME):
        for x in range(FRAME):
            if pixels[x, y][3]:
                continue
            near = [pixels[x + dx, y + dy] for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))
                    if 0 <= x + dx < FRAME and 0 <= y + dy < FRAME and pixels[x + dx, y + dy][3]]
            if near:
                o[x, y] = darker(min(near, key=lambda c: sum(c[:3])))
    return out


# The pictures, each a function of its frame (0 to 3) : its image of BIG x BIG

def hit(k):
    # Charge, Bélier, Vive-Attaque : the burst of a blow, white and yellow, swelling
    image, d = frame()
    grow = [0.55, 0.8, 1.0, 0.9][k]
    star(d, C, C, 56 * grow, 22 * grow, 8, k * 0.2, (255, 214, 90))
    star(d, C, C, 38 * grow, 15 * grow, 8, k * 0.2 + 0.2, (255, 250, 230))
    return finish(image)


def psychic(k):
    # Psy : pink waves rippling out of a bright eye
    image, d = frame()
    for i in range(3):
        r = 18 + ((i * 20 + k * 7) % 60)
        ring(d, C, C, r, 7, [(255, 120, 200), (240, 90, 180), (200, 70, 170)][i])
    circle(d, C, C, 14, (255, 200, 240))
    circle(d, C, C, 6, (255, 255, 255))
    return finish(image)


def ice(k):
    # Glace : three shards of ice turning around a glint
    image, d = frame()
    shard = [(0, -34), (9, 0), (0, 20), (-9, 0)]
    for i in range(3):
        a = k * 0.35 + i * 2 * math.pi / 3
        x, y = C + 22 * math.cos(a), C + 22 * math.sin(a)
        d.polygon(rotated(shard, x, y, a + math.pi / 2), fill=(170, 230, 255))
        d.polygon(rotated([(0, -28), (4, -4), (0, 6)], x, y, a + math.pi / 2), fill=(250, 255, 255))
    star(d, C, C, 14, 5, 4, k * 0.4, (255, 255, 255))
    return finish(image)


def poison(k):
    # Poison : a drop of purple sludge, its bubbles rising
    image, d = frame()
    wob = [0, 3, 0, -3][k]
    d.ellipse((C - 40 - wob, C - 22 + wob, C + 40 + wob, C + 40), fill=(150, 60, 190))
    d.ellipse((C - 28, C - 12, C + 18, C + 22), fill=(190, 100, 225))
    for i, (x, r) in enumerate(((-20, 9), (8, 12), (26, 7))):
        y = C - 20 - ((k * 12 + i * 17) % 40)
        circle(d, C + x, y, r, (205, 120, 235))
        circle(d, C + x - r / 3, y - r / 3, r / 3, (245, 215, 255))
    circle(d, C - 16, C + 2, 6, (240, 200, 255))
    return finish(image)


def bug(k):
    # Insecte : a green stinger, its sheen, and the lines of its speed
    image, d = frame()
    a = -math.pi / 4 + [0, 0.08, 0, -0.08][k]
    d.polygon(rotated([(0, -58), (12, 10), (0, 26), (-12, 10)], C, C, a), fill=(120, 200, 60))
    d.polygon(rotated([(0, -50), (4, 6), (-3, 6)], C, C, a), fill=(215, 250, 140))
    for i in range(3):
        off = (i - 1) * 18
        length = 16 + ((k + i) % 3) * 8
        d.line(rotated([(off, 34), (off, 34 + length)], C, C, a), fill=(180, 235, 120), width=6)
    return finish(image)


def steel(k):
    # Acier : a gleam of metal, a silver star of four points turning
    image, d = frame()
    size = [0.8, 1.0, 0.85, 0.65][k]
    star(d, C, C, 60 * size, 12 * size, 4, k * 0.2, (165, 175, 190))
    star(d, C, C, 44 * size, 8 * size, 4, k * 0.2, (230, 235, 245))
    star(d, C, C, 26 * size, 6 * size, 4, k * 0.2 + math.pi / 4, (255, 255, 255))
    return finish(image)


def fist(k):
    # The punches : a fist and its impact
    image, d = frame()
    grow = [0.7, 1.0, 0.9, 0.8][k]
    star(d, C, C, 62 * grow, 40 * grow, 10, 0.15 * k, (255, 200, 80))
    d.rounded_rectangle((C - 30, C - 24, C + 26, C + 26), 12, fill=(245, 205, 160))
    for i in range(4):
        d.rounded_rectangle((C - 30 + i * 14, C - 30, C - 18 + i * 14, C - 6), 6, fill=(250, 220, 185))
        d.line((C - 18 + i * 14, C - 28, C - 18 + i * 14, C - 8), fill=(200, 150, 110), width=3)
    d.rounded_rectangle((C + 14, C - 10, C + 32, C + 16), 7, fill=(250, 220, 185))
    return finish(image)


def kick(k):
    # The kicks : the crescent of a swept leg, orange, and the dust of the blow
    image, d = frame()
    start = 200 + k * 25
    d.arc((C - 56, C - 56, C + 56, C + 56), start, start + 150, fill=(255, 170, 60), width=18)
    d.arc((C - 46, C - 46, C + 46, C + 46), start + 10, start + 140, fill=(255, 235, 170), width=8)
    a = math.radians(start + 150)
    star(d, C + 50 * math.cos(a), C + 50 * math.sin(a), 22, 9, 6, k, (255, 250, 220))
    return finish(image)


def sound(k):
    # The sounds : arcs of sound going out, and a note
    image, d = frame()
    for i in range(3):
        r = 20 + ((i * 18 + k * 6) % 54)
        d.arc((C - 40 - r, C - r, C - 40 + r, C + r), -50, 50, fill=(255, 240, 170) if i % 2 == 0 else (255, 200, 110), width=8)
    circle(d, C - 34, C + 22, 10, (90, 80, 120))
    d.line((C - 26, C + 22, C - 26, C - 20), fill=(90, 80, 120), width=5)
    d.line((C - 26, C - 20, C - 10, C - 12), fill=(90, 80, 120), width=5)
    return finish(image)


def explosion(k):
    # Explosion, Destruction : a blast, its fire, then its smoke
    image, d = frame()
    if k < 3:
        grow = [0.5, 0.85, 1.0][k]
        star(d, C, C, 62 * grow, 36 * grow, 11, k * 0.3, (230, 70, 40))
        star(d, C, C, 46 * grow, 26 * grow, 9, k * 0.3 + 0.2, (255, 160, 40))
        circle(d, C, C, 22 * grow, (255, 240, 150))
    else:
        for x, y, r in ((-22, 8, 26), (20, 10, 24), (0, -16, 28), (-8, 26, 18)):
            circle(d, C + x, C + y, r, (150, 140, 140))
        circle(d, C - 6, C - 10, 14, (200, 190, 185))
    return finish(image)


def stars(k):
    # Météores : stars of gold turning
    image, d = frame()
    star(d, C, C, 46, 20, 5, k * math.pi / 10, (255, 205, 60))
    star(d, C, C, 30, 13, 5, k * math.pi / 10, (255, 245, 170))
    for i in range(2):
        a = k * 0.6 + i * math.pi
        star(d, C + 44 * math.cos(a), C + 44 * math.sin(a), 13, 5, 4, 0, (255, 255, 230))
    return finish(image)


def beam(k):
    # Ultralaser and the other rays : a ball of light, its rays flickering
    image, d = frame()
    for i in range(12):
        a = i * math.pi / 6 + k * 0.13
        length = 58 if (i + k) % 2 == 0 else 44
        d.line((C, C, C + length * math.cos(a), C + length * math.sin(a)), fill=(255, 190, 80), width=7)
    circle(d, C, C, 30, (255, 220, 120))
    circle(d, C, C, 20 + k % 2 * 3, (255, 255, 225))
    return finish(image)


def egg(k):
    # Bombe Œuf : an egg spinning
    image, d = frame()
    image2 = Image.new("RGBA", (BIG, BIG), (0, 0, 0, 0))
    e = ImageDraw.Draw(image2)
    e.ellipse((C - 30, C - 40, C + 30, C + 36), fill=(250, 245, 225))
    for x, y, r in ((-12, -14, 7), (14, 4, 9), (-6, 18, 6), (10, -26, 5)):
        circle(e, C + x, C + y, r, (110, 190, 100))
    e.ellipse((C - 20, C - 32, C - 8, C - 16), fill=(255, 255, 255))
    image.alpha_composite(image2.rotate(k * 30, resample=Image.NEAREST, center=(C, C)))
    return finish(image)


def bind(k):
    # The binds (Ligotage, Étreinte, Constriction) : the coils of a rope tightening, seen aslant
    image, d = frame()
    squeeze = [1.0, 0.88, 0.76, 0.88][k]
    w = 46 * squeeze
    for i in range(4):
        y = C - 42 + i * 26
        # The back of a coil, then its front, lighter, crossing it
        d.arc((C - w, y - 14, C + w, y + 14), 180, 360, fill=(140, 90, 50), width=7)
        d.line((C - w + 4, y + 2, C + w - 4, y + 24), fill=(205, 150, 90), width=8)
        d.line((C - w + 10, y + 4, C + w - 14, y + 20), fill=(245, 205, 145), width=3)
    return finish(image)


def tri(k):
    # Triplattaque : three balls (fire, lightning, ice) turning
    image, d = frame()
    for i, (outer, inner) in enumerate((((230, 80, 40), (255, 190, 90)), ((240, 200, 40), (255, 250, 170)), ((90, 180, 240), (210, 245, 255)))):
        a = k * math.pi / 6 + i * 2 * math.pi / 3 - math.pi / 2
        x, y = C + 30 * math.cos(a), C + 30 * math.sin(a)
        circle(d, x, y, 22, outer)
        circle(d, x - 5, y - 5, 10, inner)
    return finish(image)


def sun(k):
    # Lance-Soleil : the light of the sun gathered, gold
    image, d = frame()
    star(d, C, C, 62, 30, 12, k * math.pi / 24, (255, 200, 60))
    circle(d, C, C, 34, (255, 235, 120))
    circle(d, C, C, 22, (255, 255, 230))
    star(d, C, C, 16, 6, 4, k * 0.4, (255, 255, 255))
    return finish(image)


def drain(k):
    # The drains (Méga-Sangsue, Vole-Vie...) : green beads of life drawn in a spiral
    image, d = frame()
    for i in range(5):
        a = i * 2 * math.pi / 5 + k * 0.5
        r = 54 - ((i * 9 + k * 12) % 40)
        x, y = C + r * math.cos(a), C + r * math.sin(a)
        circle(d, x, y, 12 - i, (120, 220, 90))
        circle(d, x - 3, y - 3, 4, (230, 255, 200))
    circle(d, C, C, 12, (180, 250, 150))
    return finish(image)


def shield(k):
    # Abri : a bubble of a shield, its hexagons glinting
    image, d = frame()
    hexagon = [(46 * math.cos(i * math.pi / 3 + math.pi / 6), 46 * math.sin(i * math.pi / 3 + math.pi / 6)) for i in range(6)]
    d.polygon(rotated(hexagon, C, C, 0), outline=(90, 200, 160), width=10)
    small = [(18 * math.cos(i * math.pi / 3 + math.pi / 6), 18 * math.sin(i * math.pi / 3 + math.pi / 6)) for i in range(6)]
    for i in range(6):
        a = i * math.pi / 3
        d.polygon(rotated(small, C + 28 * math.cos(a), C + 28 * math.sin(a), 0), outline=(150, 235, 200), width=4)
    a = k * math.pi / 2 + math.pi / 4
    star(d, C + 30 * math.cos(a), C + 30 * math.sin(a), 16, 5, 4, 0, (255, 255, 255))
    return finish(image)


def wall(k):
    # Mur Lumière, Mur de Fer : a panel of light, its glint going across
    image, d = frame()
    d.rectangle((C - 44, C - 54, C + 44, C + 54), fill=(255, 235, 150))
    d.rectangle((C - 34, C - 44, C + 34, C + 44), fill=(255, 248, 205))
    x = C - 44 + k * 28
    d.polygon([(x, C - 54), (x + 16, C - 54), (x - 8, C + 54), (x - 24, C + 54)], fill=(255, 255, 255))
    return finish(image)


def powder(k):
    # Les poudres et les parfums : a cloud of specks drifting
    image, d = frame()
    for i in range(14):
        a = i * 2.4 + k * 0.25
        r = 10 + (i * 37 % 46)
        x, y = C + r * math.cos(a), C + r * math.sin(a) - k * 3
        circle(d, x, y, 5 + i % 3 * 2, [(255, 200, 230), (255, 240, 160), (220, 190, 255)][i % 3])
    return finish(image)


def aura(k):
    # The rises of a statistic : the arrows of an aura going up
    image, d = frame()
    for i, x in enumerate((-30, 0, 30)):
        y = C + 34 - ((k * 14 + i * 22) % 70)
        d.polygon([(C + x, y - 26), (C + x + 18, y - 4), (C + x + 7, y - 4), (C + x + 7, y + 22), (C + x - 7, y + 22), (C + x - 7, y - 4), (C + x - 18, y - 4)],
                  fill=(255, 120, 80) if i != 1 else (255, 200, 90))
    return finish(image)


def anger(k):
    # Grimace : the mark of anger, four bent strokes, beating
    image, d = frame()
    grow = [0.8, 1.0, 0.8, 1.0][k]
    for sx, sy in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
        # A bracket in each corner, its bend towards the middle
        x, y = C + sx * 40 * grow, C + sy * 40 * grow
        r = 28 * grow
        start = {(-1, -1): 0, (1, -1): 90, (1, 1): 180, (-1, 1): 270}[(sx, sy)]
        d.arc((x - r, y - r, x + r, y + r), start, start + 90, fill=(225, 45, 55), width=int(12 * grow))
    return finish(image)


def fog(k):
    # Brouillard : puffs of grey fog drifting
    image, d = frame()
    for i, (x, y, r) in enumerate(((-30, 6, 26), (0, -8, 30), (30, 8, 24), (-8, 26, 22), (22, -30, 16))):
        circle(d, C + x + [0, 4, 0, -4][(k + i) % 4], C + y, r, (175, 180, 190))
    for x, y, r in ((-10, -14, 14), (24, 0, 10)):
        circle(d, C + x, C + y, r, (215, 220, 228))
    return finish(image)


def tornado(k):
    # Tornade : a little tornado, a funnel of wind twisting down to a point, swaying, its dust whirling at its foot
    image, d = frame()
    sway = [0, 1, 0, -1][k]
    rows = 11
    for i in range(rows):
        t = i / (rows - 1)
        y = C - 52 + t * 98
        w = 36 * (1 - t) ** 1.3 + 5
        # Its axis bends : the top leans one way, the foot the other
        x = C + sway * 14 * (0.5 - t) + 6 * math.sin(t * math.pi * 1.5 + k * math.pi / 2)
        d.ellipse((x - w, y - 7, x + w, y + 7), fill=(165, 190, 210) if i % 2 == 0 else (205, 222, 235))
        # A streak of wind going round it
        a = (k * math.pi / 2 + i * 1.1) % (2 * math.pi)
        if math.sin(a) > -0.2:
            sx = x + w * 0.8 * math.cos(a)
            d.line((sx - w * 0.35, y + 3, sx + w * 0.35, y - 3), fill=(255, 255, 255), width=4)
    for i in range(4):
        a = k * math.pi / 2 + i * math.pi / 2
        circle(d, C + 26 * math.cos(a), C + 46 + 6 * math.sin(a), 4, (170, 145, 105))
    return finish(image)


def rock(k):
    # Roche : boulders tumbling
    image, d = frame()
    for i, (x, y, r) in enumerate(((-18, 8, 26), (20, -10, 20), (16, 26, 14))):
        sides = [(r * math.cos(j * math.pi / 3.5 + k * 0.4 + i), r * 0.9 * math.sin(j * math.pi / 3.5 + k * 0.4 + i)) for j in range(7)]
        d.polygon(rotated(sides, C + x, C + y, 0), fill=(150, 120, 90))
        circle(d, C + x - r / 3, C + y - r / 3, r / 3, (195, 170, 135))
    return finish(image)


def bone(k):
    # The bones : a bone spinning
    image, d = frame()
    a = k * math.pi / 4 + math.pi / 4
    p = rotated([(-34, 0), (34, 0)], C, C, a)
    d.line(p, fill=(245, 240, 220), width=16)
    for (x, y) in p:
        for side in (-1, 1):
            n = rotated([(0, side * 10)], x, y, a)[0]
            circle(d, n[0], n[1], 11, (245, 240, 220))
    return finish(image)


def dragon(k):
    # Dragon : a blue flame of a dragon, its tongues turning
    image, d = frame()
    for i in range(5):
        a = i * 2 * math.pi / 5 + k * 0.4
        tip = (C + 56 * math.cos(a), C + 56 * math.sin(a))
        left = (C + 22 * math.cos(a - 0.6), C + 22 * math.sin(a - 0.6))
        right = (C + 22 * math.cos(a + 0.6), C + 22 * math.sin(a + 0.6))
        d.polygon([left, tip, right], fill=(90, 90, 220))
    circle(d, C, C, 30, (110, 140, 240))
    circle(d, C, C, 18, (170, 230, 255))
    circle(d, C, C, 8, (255, 120, 90))
    return finish(image)


def sand(k):
    # Jet de Sable, Tourbi-Sable : sand thrown, its grains in a whirl
    image, d = frame()
    for i in range(22):
        a = i * 0.9 + k * 0.5
        r = 8 + (i * 23 % 50)
        circle(d, C + r * math.cos(a), C + r * math.sin(a) * 0.8, 4 + i % 3, [(220, 190, 120), (240, 215, 150), (190, 155, 95)][i % 3])
    return finish(image)


def ghost(k):
    # Spectre : a wisp of shadow, its eyes
    image, d = frame()
    wave = [0, 4, 0, -4][k]
    d.ellipse((C - 34, C - 44, C + 34, C + 24), fill=(95, 60, 140))
    for i in range(4):
        x = C - 34 + i * 17 + 8
        circle(d, x, C + 26 + (wave if i % 2 else -wave), 10, (95, 60, 140))
    d.ellipse((C - 24, C - 30, C + 24, C + 10), fill=(130, 90, 185))
    circle(d, C - 12, C - 12, 7, (255, 230, 120))
    circle(d, C + 12, C - 12, 7, (255, 230, 120))
    return finish(image)


def needles(k):
    # The salvos of needles (Dard-Nuée, Picanon) : three needles flying
    image, d = frame()
    for i, (x, y) in enumerate(((-20, -22), (16, -4), (-10, 24))):
        d.polygon(rotated([(0, -24), (5, 8), (-5, 8)], C + x + k * 3, C + y, math.pi / 4), fill=(230, 230, 210))
        d.line(rotated([(0, 10), (0, 24)], C + x + k * 3, C + y, math.pi / 4), fill=(200, 140, 220), width=5)
    return finish(image)


def mud(k):
    # Sol : a splash of mud
    image, d = frame()
    grow = [0.7, 1.0, 0.9, 0.8][k]
    for i in range(7):
        a = i * 2 * math.pi / 7 + k * 0.2
        circle(d, C + 38 * grow * math.cos(a), C + 38 * grow * math.sin(a), 10 * grow, (140, 100, 60))
    circle(d, C, C, 32 * grow, (125, 90, 55))
    circle(d, C - 10, C - 10, 12 * grow, (175, 135, 90))
    return finish(image)


def coins(k):
    # Jackpot : gold coins scattered, spinning (a coin seen from its edge is thin)
    image, d = frame()
    for i, (dx, dy) in enumerate(((-30, 14), (4, -26), (34, 10), (-8, 36))):
        turn = abs(math.cos((k + i) * math.pi / 4))
        w, h = 4 + 20 * turn, 24
        x, y = C + dx, C + dy - 8 * math.sin((k + i) * math.pi / 2)
        d.ellipse((x - w, y - h, x + w, y + h), fill=(214, 160, 30))
        if turn > 0.4:
            d.ellipse((x - w * 0.6, y - h * 0.6, x + w * 0.6, y + h * 0.6), fill=(255, 220, 80))
            d.rectangle((x - 2, y - 10, x + 2, y + 10), fill=(214, 160, 30))
    return finish(image)


# --- The first pictures (0 to 14 : the common skills ; their frames 24, 32 or 36 px, kept) ---

def bubbles(k):
    # Bulles d'O, Écume : a cluster of bubbles wobbling up, a glint on each
    image, d = frame()
    for i, (dx, dy, r) in enumerate(((-22, 14, 22), (20, 20, 16), (6, -22, 19), (-26, -26, 10), (30, -10, 9))):
        y = C + dy - [0, 4, 8, 4][(k + i) % 4]
        r2 = r * [1.0, 0.94, 1.0, 1.06][(k + i) % 4]
        circle(d, C + dx, y, r2, (120, 196, 236))
        circle(d, C + dx, y, r2 * 0.72, (176, 226, 250))
        circle(d, C + dx - r2 * 0.35, y - r2 * 0.35, max(3, r2 * 0.22), (255, 255, 255))
    return finish(image)


def claws(k):
    # The blows of the body (Griffe, Plaquage, Coup d'Boule...) : three strokes of ink torn across, drawn one after the other
    image, d = frame()
    shown = [1, 2, 3, 3][k]
    for i in range(shown):
        off = (i - 1) * 26
        a, b = (C - 44 + off, C + 40), (C + 30 + off, C - 46)
        d.line((a, b), fill=(250, 246, 236), width=13 if i < shown - 1 or k == 3 else 9)
        d.line(((a[0] + 6, a[1] - 6), (b[0] - 4, b[1] + 4)), fill=(232, 96, 70), width=4)
    return finish(image)


def blades(k):
    # The blades of air (Tranch'Air, Picpic, Vent Violent...) : pale crescents of wind spinning
    image, d = frame()
    for i in range(3):
        a = k * 0.5 + i * 2 * math.pi / 3
        x, y = C + 24 * math.cos(a), C + 24 * math.sin(a)
        d.arc((x - 34, y - 34, x + 34, y + 34), math.degrees(a) + 20, math.degrees(a) + 150, fill=(236, 248, 255), width=11)
        d.arc((x - 26, y - 26, x + 26, y + 26), math.degrees(a) + 40, math.degrees(a) + 130, fill=(170, 210, 236), width=5)
    return finish(image)


def spark(k):
    # The sparks (Éclair, Étincelle, Tonnerre...) : a crackling knot, its bolts jumping out
    image, d = frame()
    for i in range(5):
        a = i * 2 * math.pi / 5 + [0.0, 0.7, 0.3, 1.0][k]
        pts, r = [(C, C)], 0
        for j in range(4):
            r += 14
            b = a + (0.4 if j % 2 else -0.4)
            pts.append((C + r * math.cos(b), C + r * math.sin(b)))
        d.line(pts, fill=(255, 236, 90), width=7)
    circle(d, C, C, [20, 26, 22, 28][k], (255, 220, 60))
    circle(d, C, C, [11, 15, 12, 16][k], (255, 255, 220))
    return finish(image)


def fireball(k):
    # The flames (Flammèche, Lance-Flammes...) : a ball of fire, its tongues licking back
    image, d = frame()
    for i in range(5):
        x = C - 30 + i * 15
        h = [40, 52, 46, 56, 42][(i + k) % 5]
        d.polygon([(x - 12, C + 6), (x + [2, -2][i % 2], C - h), (x + 12, C + 6)], fill=(236, 92, 40))
    circle(d, C, C + 12, 38, (236, 92, 40))
    circle(d, C, C + 14, 28, (255, 168, 50))
    circle(d, C + [2, -2, 0, 2][k], C + 18, 15, (255, 238, 140))
    return finish(image)


def leaf(k):
    # Tranch'Herbe, Fouet Lianes, Feuille Magik : a leaf turning on itself, its vein
    image, d = frame()
    a = k * math.pi / 4
    w = [22, 14, 22, 14][k]
    blade = [(0, -50), (w, -14), (w * 0.7, 20), (0, 50), (-w * 0.7, 20), (-w, -14)]
    d.polygon(rotated(blade, C, C, a), fill=(98, 178, 72))
    d.polygon(rotated([(0, -44), (w * 0.5, -10), (0, 30)], C, C, a), fill=(150, 214, 104))
    d.line(rotated([(0, -46), (0, 46)], C, C, a), fill=(48, 110, 46), width=4)
    return finish(image)


def seed(k):
    # Canon Graine, Vampigraine : a seed, its sprout uncurling
    image, d = frame()
    d.ellipse((C - 26, C - 18, C + 26, C + 40), fill=(150, 104, 56))
    d.ellipse((C - 14, C - 6, C + 8, C + 22), fill=(196, 150, 90))
    grow = [0.4, 0.7, 1.0, 0.8][k]
    tip = (C + 6, C - 18 - 30 * grow)
    d.line(((C, C - 16), tip), fill=(90, 160, 60), width=6)
    d.polygon([tip, (tip[0] + 26 * grow, tip[1] - 8 * grow), (tip[0] + 10 * grow, tip[1] + 12 * grow)], fill=(120, 196, 80))
    return finish(image)


def splash(k):
    # The water (Pistolet à O, Hydrocanon, Cascade...) : a wave curling over, its foam
    image, d = frame()
    lift = [0, 6, 10, 4][k]
    d.pieslice((C - 50, C - 34 - lift, C + 50, C + 66 - lift), 180, 360, fill=(60, 130, 210))
    d.rectangle((C - 50, C + 16 - lift, C + 50, C + 40), fill=(60, 130, 210))
    d.pieslice((C - 36, C - 18 - lift, C + 36, C + 54 - lift), 180, 360, fill=(110, 180, 236))
    for i in range(4):
        circle(d, C - 36 + i * 24 + (k * 5) % 12, C - 20 - lift + (i % 2) * 6, 8, (236, 248, 255))
    return finish(image)


def fangs(k):
    # Morsure, Mâchouille, Crocs Feu : two rows of teeth closing
    image, d = frame()
    gap = [30, 20, 10, 4][k]
    for row, sign in ((C - gap, 1), (C + gap, -1)):
        d.rectangle((C - 44, row - 10 * sign - 4, C + 44, row - 10 * sign + 4), fill=(200, 60, 70))
        for i in range(4):
            x = C - 33 + i * 22
            d.polygon([(x - 10, row - 8 * sign), (x + 10, row - 8 * sign), (x, row + 24 * sign)], fill=(250, 246, 236))
    return finish(image)


def threads(k):
    # Sécrétion : sticky threads thrown, waving
    image, d = frame()
    for i in range(4):
        y = C - 36 + i * 24
        pts = [(C - 52 + j * 13, y + 7 * math.sin(j * 0.9 + k * 1.2 + i)) for j in range(9)]
        d.line(pts, fill=(246, 244, 230), width=6)
        circle(d, pts[-1][0], pts[-1][1], 5, (220, 214, 190))
    return finish(image)


def hypnosis(k):
    # Hypnose, Télékinésie : a spiral that turns, bright in its middle
    image, d = frame()
    pts = []
    for j in range(60):
        t = j / 59
        a = t * 4 * math.pi + k * math.pi / 2
        pts.append((C + 50 * t * math.cos(a), C + 50 * t * math.sin(a)))
    d.line(pts, fill=(250, 214, 90), width=8)
    circle(d, C, C, 9, (255, 252, 220))
    return finish(image)


def shadow(k):
    # Ball'Ombre, Onde Folie, Ombre Nocturne : a ball of shadow, its rim smoking
    image, d = frame()
    for i in range(6):
        a = i * math.pi / 3 + k * 0.5
        circle(d, C + 34 * math.cos(a), C + 34 * math.sin(a), [14, 10][i % 2], (70, 40, 110))
    circle(d, C, C, 38, (70, 40, 110))
    circle(d, C, C, 28, (120, 70, 170))
    circle(d, C - 8, C - 8, 10, (190, 150, 230))
    return finish(image)


# (id : the drawing, the size of its frame)
FIRST = {0: (bubbles, 24), 1: (claws, 24), 2: (blades, 36), 5: (spark, 36), 7: (fireball, 32), 8: (leaf, 32), 9: (seed, 32), 10: (splash, 32),
         11: (fangs, 32), 12: (threads, 32), 13: (hypnosis, 32), 14: (shadow, 32)}


# --- The marks of the battle (GUIBattle) : smooth, drawn 8 times bigger then reduced ---

def smooth(width, height, draw):
    big = Image.new("RGBA", (width * 8, height * 8), (0, 0, 0, 0))
    draw(ImageDraw.Draw(big), 8)
    return big.resize((width, height), Image.LANCZOS)


def marks():
    def arrow(d, u):
        # Over the chromis of the player : a little blue wedge, its white rim
        d.polygon([(1 * u, 1 * u), (17 * u, 1 * u), (9 * u, 13 * u)], fill=(255, 255, 255, 255))
        d.polygon([(3.5 * u, 2.6 * u), (14.5 * u, 2.6 * u), (9 * u, 10.6 * u)], fill=(58, 140, 236, 255))
    def impact(d, u):
        # Where a hit lands : a burst of light
        star(d, 28 * u, 28 * u, 27 * u, 11 * u, 10, 0.15, (255, 214, 96, 255))
        star(d, 28 * u, 28 * u, 19 * u, 9 * u, 10, 0.45, (255, 242, 180, 255))
        circle(d, 28 * u, 28 * u, 9 * u, (255, 255, 255, 255))
    def ring(colour):
        def draw(d, u):
            # Under a fighter : its side (the player blue, the opponents red), a wash and its rim
            d.ellipse((1 * u, 1 * u, 55 * u, 21 * u), fill=colour + (255,))
            d.ellipse((3.5 * u, 3.5 * u, 52.5 * u, 18.5 * u), fill=colour + (70,))
        return draw
    return {"arrow-player": smooth(18, 14, arrow), "impact": smooth(56, 56, impact),
            "ring-player": smooth(56, 22, ring((60, 152, 255))), "ring-opponent": smooth(56, 22, ring((255, 70, 60)))}


PICTURES = {
    6: hit, 15: psychic, 16: ice, 17: poison, 18: bug, 19: steel, 20: fist, 21: kick, 22: sound, 23: explosion, 24: stars, 25: beam,
    26: egg, 27: bind, 28: tri, 29: sun, 30: drain, 31: shield, 32: wall, 33: powder, 34: aura, 35: anger, 36: fog, 37: tornado,
    38: rock, 39: bone, 40: dragon, 41: sand, 42: ghost, 43: needles, 44: mud, 45: coins,
}


def sheet(draw, size=FRAME):
    SIZE[0] = size
    out = Image.new("RGBA", (size * 2, size * 2), KEY)
    for k in range(4):
        picture = draw(k)
        out.paste(picture, ((k % 2) * size, (k // 2) * size), picture)
    SIZE[0] = FRAME
    return out


def contact(path):
    names = sorted((n for n in os.listdir(OUT) if n[:-4].isdigit() and n.endswith(".png")), key=lambda n: int(n[:-4]))
    cell = 72 * 3
    out = Image.new("RGBA", (cell * 8, (cell + 0) * ((len(names) + 7) // 8)), (90, 110, 90, 255))
    for i, name in enumerate(names):
        image = Image.open(os.path.join(OUT, name)).convert("RGBA")
        image = image.resize((image.width * 3, image.height * 3), Image.NEAREST)
        out.alpha_composite(image, ((i % 8) * cell, (i // 8) * cell))
        ImageDraw.Draw(out).text(((i % 8) * cell + 4, (i // 8) * cell + cell - 14), name[:-4], fill=(255, 255, 255))
    out.save(path)


def main():
    for id, draw in PICTURES.items():
        sheet(draw).save(os.path.join(OUT, f"{id}.png"))
    for id, (draw, size) in FIRST.items():
        sheet(draw, size).save(os.path.join(OUT, f"{id}.png"))
    for name, image in marks().items():
        image.save(os.path.join(OUT, f"{name}.png"))
    print(f"{len(PICTURES) + len(FIRST)} pictures and {len(marks())} marks in Sprites/Fight")
    if "--sheet" in sys.argv:
        contact(sys.argv[sys.argv.index("--sheet") + 1])


main()
