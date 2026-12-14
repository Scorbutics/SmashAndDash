#!/usr/bin/env python3
"""The sounds of the world, of the interface, of the battles, the ambiences and the cries of the species, made here (no sample :
nothing to credit).

The same world as tools/assets/audio.py (its instruments : tools/assets/synth.py) : plucked strings (a koto), a breathy flute (a
shakuhachi), drums (taiko, shime), wooden clappers (hyoshigi), bells, a gong, the wind of a brush stroke (filtered noise), paper,
water ; what has a pitch is in the scale miyako-bushi (D Eb G A Bb).

- Sounds/*.wav : the one-shots, mono, short (most 0.1 to 0.8 s) : the steps by ground (two of each, the second a little lower, the
  game alternates them), the map (doors, surf, falls), the paint (the brush, the palette), the abilities and the puzzles, the
  fishing, the interface (paper, the Carnet), the crafting, the wild chromis, the battles (a cast by type, the hits, the statuses).
  Each at its mean level (LOUDNESS, dB : the steps about -30, the interface -28, the rewards -20, the impacts -16), its peak -1 dB.
- Sounds/Ambient/*.ogg : the loops of the places, stereo, 10 to 16 s, quiet (-30 dB) : wind, waves, rain, fire, cave, birds,
  night. Seamless : what rings past the end is carried over the start, the beds of noise cross-faded over it (equal power).
- Sounds/Cries/<id>.ogg : a cry for each species (Data/Monsters/<id>.ini : its weight, its types, its evolution). A voice (a buzz
  through the formants of a vowel, a contour of pitch, a vibrato, a growl) : the heavier, the lower and the longer ; its types colour
  it (water bubbles, electric buzzes, ghost breathes and wavers...) ; the contour comes from the first of its line, so an evolution
  sounds related, lower and longer as it grows.

Pure Python (no numpy), seeded : the same files each time. ffmpeg encodes the .ogg. The work is spread over 8 processes.

Usage : sfx.py [--only NAME,...] [--cries] [--ambient] [--out DIR]
  (default : everything, into Sounds/ of the repository ; NAME : a file name without its extension, ex step_grass, wind, 25 ;
   --cries / --ambient : those only)
About 20 to 30 s on 8 processes (the cries alone 10 s).
"""
import argparse
import configparser
import math
import os
import random
import subprocess
import sys
import tempfile
import time
from multiprocessing import Pool

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from synth import *  # noqa: E402,F403 (the instruments)

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


# --- More pieces -------------------------------------------------------------------------------------------------------------------

def scale(degree, base=62):
    """The scale miyako-bushi on D (D Eb G A Bb), up from D4 : its MIDI note."""
    steps = (0, 1, 5, 7, 8)
    return base + 12 * (degree // 5) + steps[degree % 5]


def mixed(*parts):
    """(sound, at seconds, gain) summed."""
    out = []
    for sound, at, gain in parts:
        add(out, sound, at, gain)
    return out


def rise_fall(peak=0.2, power=1.5):
    """A swell : up to its top at "peak" (0..1), then down."""
    return lambda u: (u / peak) if u < peak else ((1.0 - u) / (1.0 - peak)) ** power


def whoosh(seconds, rng, f0, f1, q=1.2, peak=0.3):
    return wind(seconds, rng, f0, f1, q=q, swell=rise_fall(peak))


def grains(seconds, rng, rate, f0=None, f1=None, q=1.0, decay=600.0, path=None, sizes=(0.2, 1.0)):
    """Clicks of noise at random moments ("rate" a second ; "path" (0..1 -> 0..1) their density), in a band around f0 (to f1)."""
    n = count(seconds)
    out = [0.0] * n
    span = count(min(0.02, 5.0 / decay))
    t = 0.0
    while True:
        t += rng.expovariate(rate)
        if t >= seconds:
            break
        if path and rng.random() > path(t / seconds):
            continue
        i = int(t * RATE)
        a = rng.uniform(*sizes)
        for j in range(min(span, n - i)):
            out[i + j] += a * rng.uniform(-1.0, 1.0) * math.exp(-j * decay / RATE)
    return bandpass(out, f0, f1, q) if f0 else out


def bubble(freq, seconds=0.06, rise=1.7, decay=55.0):
    """A bubble (its pitch rising as it closes)."""
    return glide(freq, freq * rise, seconds, decay, attack=0.001)


def splash(rng, seconds=0.45, size=1.0, bubbles=8):
    body = envelope(bandpass(noise(seconds, rng), 2600 / size, 800 / size, q=0.8), 11.0 / math.sqrt(size), attack=0.004)
    out = list(body)
    for _ in range(bubbles):
        add(out, bubble(rng.uniform(450, 1500) / math.sqrt(size)), rng.uniform(0.02, seconds * 0.7), rng.uniform(0.12, 0.35))
    return trim(out, seconds)


def grind(seconds, rng, freq, rough=0.7, q=1.0, swell=None):
    """Stone or wood rubbing : noise in a band, its level shaken by a slow roughness."""
    band = bandpass(noise(seconds, rng), freq, q=q)
    shake = lowpass(noise(seconds, rng), 40)
    top = max(abs(s) for s in shake) or 1.0
    total = max(1, len(band) - 1)
    swell = swell or (lambda u: 1.0)
    return [b * (1.0 - rough + rough * abs(s) / top) * swell(i / total) for i, (b, s) in enumerate(zip(band, shake))]


def tone(seconds, freqs, decay=0.0, attack=0.005, release=0.03, wave=(1.0,), vibrato=(0.0, 0.0)):
    """A tone along "freqs" (t in 0..1 -> Hz), its partials "wave", a vibrato (rate Hz, depth)."""
    out = []
    phase = 0.0
    n = count(seconds)
    for i in range(n):
        t = i / RATE
        f = freqs(i / n) * (1.0 + vibrato[1] * math.sin(TAU * vibrato[0] * t))
        phase += TAU * f / RATE
        s = sum(a * math.sin((k + 1) * phase) for k, a in enumerate(wave) if a)
        level = min(1.0, t / attack) * min(1.0, (seconds - t) / release) * math.exp(-t * decay)
        out.append(s * level)
    return out


def buzz(seconds, freq, rng, duty=0.5, jitter=0.0):
    """A square buzz (electric), its pitch shaking."""
    out = []
    phase = 0.0
    wobble = 0.0
    for _ in range(count(seconds)):
        wobble = 0.995 * wobble + jitter * rng.uniform(-1.0, 1.0)
        phase = (phase + freq * (1.0 + wobble) / RATE) % 1.0
        out.append(1.0 if phase < duty else -1.0)
    return out


def saw(seconds, freqs, growl=0.0):
    """A sawtooth along "freqs" (t in 0..1 -> Hz) ; "growl" its period doubled (a rough throat)."""
    out = []
    phase = 0.0
    n = count(seconds)
    for i in range(n):
        phase += freqs(i / n) / RATE
        s = 2.0 * (phase % 1.0) - 1.0
        if growl:
            s *= 1.0 + growl * math.sin(math.pi * phase)
        out.append(s)
    return out


def gate(sound, rate, depth=1.0, duty=0.5, rng=None):
    """Chopped at "rate" Hz (an insect, a buzz) ; with "rng", some chops left out."""
    out = []
    period = RATE / rate
    on = True
    for i, s in enumerate(sound):
        k = i % int(period)
        if k == 0 and rng:
            on = rng.random() < 0.8
        open_ = on and k < period * duty
        out.append(s * (1.0 if open_ else 1.0 - depth))
    return out


def am(sound, rate, depth):
    return [s * (1.0 - depth + depth * 0.5 * (1.0 + math.sin(TAU * rate * i / RATE))) for i, s in enumerate(sound)]


def shimmer(seconds, rng, notes, decay=6.0, spread=0.05, gain=0.4):
    out = []
    for k, note in enumerate(notes):
        add(out, bell(midi(note), seconds, decay=decay), k * spread, gain)
    return out


def arpeggio(rng, notes, spacing, seconds=0.5, sustain=0.6, gain=0.5, bright=0.6):
    out = []
    for k, note in enumerate(notes):
        add(out, pluck(midi(note), seconds, rng, sustain=sustain, bright=bright), k * spacing, gain)
    return out


def paper(seconds, rng, crinkle=200, band=3200):
    """Paper handled : a soft hiss and its crinkles."""
    hiss = wind(seconds, rng, band * 0.6, band * 1.3, q=0.9, swell=rise_fall(0.3))
    crack = grains(seconds, rng, crinkle, band * 1.2, q=0.8, decay=1500, path=lambda u: math.sin(math.pi * u))
    return [0.6 * h + c for h, c in zip(hiss, crack)]


def thump(seconds=0.12, freq=90, rng=None, dull=0.4):
    body = glide(freq, freq * 0.65, seconds, 30.0)
    if rng is None:
        return body
    soft = envelope(lowpass(noise(seconds, rng), 500), 40.0)
    return [b + dull * s for b, s in zip(body, soft)]


# --- The steps ---------------------------------------------------------------------------------------------------------------------

def step(ground, other):
    def make(rng):
        k = 0.9 if other else 1.0
        if ground == "grass":
            swish = envelope(bandpass(noise(0.1, rng), 3000 * k, q=0.8), 40.0, attack=0.008)
            crunch = grains(0.08, rng, 300, 4200 * k, q=1.0, decay=900)
            return trim(mixed((swish, 0, 1.0), (crunch, 0.005, 0.7), (glide(105 * k, 70, 0.08, 55.0), 0, 0.35)), 0.1)
        if ground == "sand":
            hiss = envelope(lowpass(highpass(noise(0.12, rng), 400), 2400 * k), 30.0, attack=0.014)
            grit = grains(0.1, rng, 500, 2800 * k, q=0.6, decay=1500)
            return trim(mixed((hiss, 0, 1.0), (grit, 0.006, 0.6), (glide(90 * k, 60, 0.08, 50.0), 0, 0.3)), 0.11)
        if ground == "wood":
            scuff = envelope(bandpass(noise(0.09, rng), 1500 * k, q=1.0), 80.0)
            return trim(mixed((wood(210 * k, 0.09, rng, decay=50.0), 0, 1.0), (glide(130 * k, 120 * k, 0.09, 35.0), 0, 0.5),
                              (scuff, 0, 0.3)), 0.09)
        if ground == "stone":
            click = envelope(bandpass(noise(0.07, rng), 2600 * k, q=1.3), 110.0, attack=0.001)
            grit = grains(0.05, rng, 400, 5000 * k, decay=2000)
            return trim(mixed((click, 0, 1.0), (wood(520 * k, 0.07, rng, decay=90.0), 0, 0.5), (grit, 0, 0.3)), 0.07)
        if ground == "water":
            slosh = envelope(bandpass(noise(0.12, rng), 1600 * k, 800 * k, q=0.9), 28.0, attack=0.006)
            out = mixed((slosh, 0, 1.0))
            for _ in range(2):
                add(out, bubble(rng.uniform(700, 1100) * k, 0.05), rng.uniform(0.02, 0.06), 0.35)
            return trim(out, 0.12)
        # snow : a crunch of small grains, softer at its ends
        crunch = grains(0.11, rng, 900, 1700 * k, q=0.6, decay=700, path=lambda u: math.sin(math.pi * u))
        soft = envelope(lowpass(noise(0.11, rng), 900 * k), 35.0, attack=0.01)
        return trim(mixed((crunch, 0, 1.0), (soft, 0, 0.5)), 0.11)
    return make


# --- The map -----------------------------------------------------------------------------------------------------------------------

def door(inside):
    """A sliding door (in : wood, rising then a clack) or a paper screen (out : brighter, a soft tap)."""
    def make(rng):
        if inside:
            slide = grind(0.28, rng, 650, rough=0.6, q=1.2, swell=rise_fall(0.3, 1.0))
            out = mixed((slide, 0, 1.0), (wood(320, 0.15, rng, decay=40.0), 0.27, 0.9), (thump(0.12, 110), 0.27, 0.4))
        else:
            slide = grind(0.3, rng, 1800, rough=0.5, q=0.9, swell=rise_fall(0.4, 1.0))
            out = mixed((slide, 0, 0.9), (paper(0.3, rng, 120), 0, 0.4), (wood(520, 0.1, rng, decay=60.0), 0.3, 0.5))
        return trim(roomy(out, 0.15, size=0.5, tail=0.15), 0.5)
    return make


def teleport(rng):
    air = wind(0.75, rng, 400, 6000, q=1.4, swell=lambda u: min(1.0, u / 0.6) * min(1.0, (1.0 - u) / 0.15))
    out = mixed((air, 0, 0.6), (arpeggio(rng, [scale(d) for d in (5, 7, 8, 10, 12, 13, 15)], 0.06, sustain=0.5), 0, 0.5),
                (bell(midi(scale(17)), 0.4, decay=7.0), 0.45, 0.35))
    return trim(roomy(out, 0.3, tail=0.2), 0.8)


def surf_start(rng):
    out = mixed((splash(rng, 0.55, size=1.3, bubbles=12), 0, 1.0), (thump(0.15, 80, rng), 0, 0.5),
                (whoosh(0.3, rng, 600, 1800), 0.15, 0.3))
    return trim(out, 0.6)


def surf_end(rng):
    sand = step("sand", False)(rng)
    return trim(mixed((splash(rng, 0.35, size=0.9, bubbles=5), 0, 0.8), (sand, 0.2, 0.8), (sand, 0.34, 0.5)), 0.5)


def ice_slide(rng):
    hiss = wind(0.5, rng, 5000, 3500, q=1.5, swell=lambda u: min(1.0, u / 0.1) * (1.0 - u) ** 0.7)
    glass = tone(0.5, lambda u: 2400 - 300 * u, decay=3.0, wave=(1.0, 0.0, 0.3))
    return trim(mixed((hiss, 0, 1.0), (glass, 0, 0.08)), 0.5)


def pit_fall(rng):
    fall = tone(0.6, lambda u: 1200 * (180 / 1200) ** u, wave=(1.0, 0.2), release=0.08)
    air = wind(0.6, rng, 2000, 400, q=1.0, swell=lambda u: u * min(1.0, (1.0 - u) / 0.1))
    land = mixed((thump(0.2, 85, rng, dull=0.6), 0, 1.0))
    return trim(mixed((fall, 0, 0.25), (air, 0, 0.5), (land, 0.6, 1.0)), 0.85)


# --- The paint ---------------------------------------------------------------------------------------------------------------------

def wet(seconds, rng, f0, f1, q=1.0, peak=0.25):
    """A wet brush : a band of noise, its level squelching."""
    band = wind(seconds, rng, f0, f1, q=q, swell=rise_fall(peak, 1.2))
    squelch = lowpass(noise(seconds, rng), 25)
    top = max(abs(s) for s in squelch) or 1.0
    return [b * (0.5 + 0.5 * abs(s) / top) for b, s in zip(band, squelch)]


def brush_stroke(rng):
    return trim(mixed((wet(0.4, rng, 1200, 2600), 0, 1.0), (wet(0.4, rng, 500, 900, q=0.8), 0, 0.4)), 0.4)


def brush_wash(rng):
    out = mixed((wet(0.85, rng, 500, 1800, q=0.7, peak=0.35), 0, 1.0), (wind(0.85, rng, 2500, 4000, q=0.8), 0, 0.25))
    for _ in range(6):
        add(out, bubble(rng.uniform(900, 1600), 0.05, decay=70.0), rng.uniform(0.15, 0.6), 0.12)
    add(out, bell(midi(scale(5)), 0.6, decay=4.0), 0.1, 0.08)
    return trim(roomy(out, 0.15, tail=0.1), 0.85)


def palette_dab(rng):
    press = envelope(lowpass(noise(0.15, rng), 1500), 30.0, attack=0.006)
    return trim(mixed((press, 0, 1.0), (bubble(320, 0.08, rise=2.0), 0.01, 0.5),
                      (pluck(midi(scale(12)), 0.25, rng, sustain=0.3, bright=0.5), 0.03, 0.35)), 0.25)


def palette_dry(rng):
    scratch = grains(0.3, rng, 900, 3500, q=0.7, decay=2500, path=rise_fall(0.2, 1.0))
    rasp = grind(0.3, rng, 2200, rough=0.9, q=1.5, swell=rise_fall(0.15, 1.0))
    return trim(mixed((scratch, 0, 1.0), (rasp, 0, 0.6)), 0.3)


def palette_refill(rng):
    out = []
    for k in range(7):
        add(out, bubble(350 + 90 * k + rng.uniform(-30, 30), 0.07, rise=1.8), 0.045 * k, 0.4)
    add(out, wet(0.35, rng, 600, 1200), 0, 0.4)
    add(out, arpeggio(rng, [scale(10), scale(12), scale(15)], 0.07, sustain=0.6), 0.3, 0.5)
    return trim(roomy(out, 0.2, tail=0.2), 0.65)


# --- The abilities, the puzzles ----------------------------------------------------------------------------------------------------

def snip(rng):
    click = envelope(bandpass(noise(0.05, rng), 5000, q=1.5), 150.0, attack=0.0005)
    ring = glide(3600, 3500, 0.05, 80.0)
    return [c + 0.3 * r for c, r in zip(click, ring)]


def cut_bramble(rng):
    leaves = grains(0.4, rng, 500, 3500, 2200, q=0.7, decay=1000, path=rise_fall(0.1, 1.5))
    out = mixed((snip(rng), 0, 1.0), (snip(rng), 0.07, 0.8), (leaves, 0.09, 0.6), (whoosh(0.3, rng, 2500, 900), 0.08, 0.3))
    return trim(out, 0.5)


def break_boulder(rng):
    crack = envelope(highpass(noise(0.3, rng), 800), 40.0, attack=0.0005)
    out = mixed((crack, 0, 0.8), (drum(90, 40, 0.6, rng, decay=6.0, skin=0.6, skin_cut=2000), 0, 1.0))
    for k in range(10):
        at = 0.08 + 0.7 * (k / 10.0) ** 1.4 + rng.uniform(0, 0.04)
        add(out, wood(rng.uniform(220, 480), 0.1, rng, decay=55.0), at, 0.5 * (1.0 - k / 12.0))
    add(out, grains(0.6, rng, 150, 1200, q=0.9, decay=500, path=lambda u: 1.0 - u), 0.05, 0.6)
    return trim(roomy(out, 0.2, tail=0.2), 0.9)


def shrub_pick(rng):
    leaves = grains(0.25, rng, 600, 3800, q=0.8, decay=1300, path=rise_fall(0.3, 1.0))
    return trim(mixed((leaves, 0, 1.0), (glide(420, 950, 0.08, 30.0, shape=0.05), 0.12, 0.6),
                      (pluck(midi(scale(13)), 0.2, rng, sustain=0.3), 0.14, 0.3)), 0.35)


def ink_reveal(rng):
    air = wind(0.9, rng, 4000, 8000, q=1.2, swell=rise_fall(0.4, 1.2))
    out = [0.5 * a for a in air]
    for k in range(9):
        note = scale(rng.choice((15, 16, 17, 18, 19, 20)))
        add(out, bell(midi(note), 0.5, decay=5.0), 0.04 + 0.08 * k + rng.uniform(0, 0.03), 0.25)
    return trim(roomy(out, 0.35, tail=0.3), 0.95)


def crackle(seconds, rng, rate=40, path=None):
    pops = grains(seconds, rng, rate, 2600, q=0.7, decay=900, path=path, sizes=(0.1, 1.0))
    low = grains(seconds, rng, rate * 0.3, 700, q=0.8, decay=300, path=path, sizes=(0.2, 0.8))
    return [p + 0.7 * q for p, q in zip(pops, low)]


def brazier_light(rng):
    flare = whoosh(0.4, rng, 300, 2200, q=0.9, peak=0.6)
    roar = envelope(lowpass(noise(1.0, rng), 350), 2.5, attack=0.15)
    out = mixed((flare, 0, 1.0), (roar, 0.2, 0.5), (crackle(0.8, rng, 50, path=lambda u: 1.0 - 0.6 * u), 0.2, 0.6))
    return trim(out, 1.0)


def seed_grow(rng):
    stretch = tone(0.8, lambda u: 180 * (700 / 180) ** u, wave=(1.0, 0.3, 0.15), attack=0.05, release=0.1, vibrato=(7.0, 0.01))
    out = mixed((stretch, 0, 0.25), (grains(0.8, rng, 80, 2500, q=1.0, decay=600, path=lambda u: u), 0, 0.4),
                (arpeggio(rng, [scale(d) for d in (5, 6, 7, 8, 9, 10)], 0.11, sustain=0.6), 0.05, 0.45))
    return trim(roomy(out, 0.2, tail=0.2), 0.85)


def water_rise(rng):
    slosh = wind(1.2, rng, 300, 900, q=0.7, swell=lambda u: math.sin(math.pi * u) ** 1.2)
    out = [s * 1.0 for s in slosh]
    for k in range(26):
        u = k / 26.0
        add(out, bubble(300 + 900 * u + rng.uniform(-80, 80), 0.07), 0.05 + 1.05 * u + rng.uniform(0, 0.03),
            0.12 + 0.12 * math.sin(math.pi * u))
    add(out, tone(1.2, lambda u: 70 + 50 * u, attack=0.3, release=0.4, wave=(1.0, 0.3)), 0, 0.3)
    return trim(roomy(out, 0.2, tail=0.2), 1.2)


def lever(rng):
    out = mixed((wood(240, 0.1, rng, decay=50.0), 0, 0.7))
    for k in range(4):
        add(out, wood(900, 0.03, rng, decay=120.0), 0.05 + 0.035 * k, 0.25)
    add(out, wood(150, 0.18, rng, decay=30.0), 0.2, 1.0)
    add(out, thump(0.15, 80), 0.2, 0.5)
    return trim(out, 0.38)


def kiln_roar(rng):
    roar = wind(1.2, rng, 250, 700, q=0.6, swell=lambda u: min(1.0, u / 0.35) * min(1.0, (1.0 - u) / 0.3))
    rumble = envelope(lowpass(noise(1.2, rng), 120), 0.0, attack=0.2)
    rumble = [r * min(1.0, (1.2 - i / RATE) / 0.3) for i, r in enumerate(rumble)]
    out = mixed((roar, 0, 1.0), (rumble, 0, 2.0), (crackle(1.1, rng, 60, path=lambda u: math.sin(math.pi * u)), 0.05, 0.5),
                (tone(1.2, lambda u: 55 + 10 * u, attack=0.3, release=0.3, wave=(1.0, 0.4, 0.2)), 0, 0.3))
    return trim(out, 1.2)


def stone_tint(rng):
    out = shimmer(1.0, rng, [scale(10), scale(17), scale(20), scale(22)], decay=3.0, spread=0.07, gain=0.4)
    add(out, tone(1.0, lambda u: 3520, decay=4.0, wave=(1.0,), vibrato=(6.0, 0.003)), 0.02, 0.1)
    return trim(roomy(out, 0.35, tail=0.2), 1.0)


def lock_open(rng):
    out = mixed((wood(1100, 0.05, rng, decay=100.0), 0, 0.6), (wood(800, 0.08, rng, decay=70.0), 0.09, 0.9),
                (bell(midi(scale(13)), 0.3, decay=8.0), 0.11, 0.25))
    return trim(out, 0.38)


def gate_open(rng):
    out = mixed((grind(1.0, rng, 260, rough=0.8, q=0.8, swell=lambda u: min(1.0, u / 0.15) * min(1.0, (1.0 - u) / 0.15)), 0, 1.0),
                (grind(1.0, rng, 900, rough=0.9, q=1.5, swell=rise_fall(0.5, 1.0)), 0, 0.3),
                (drum(70, 40, 0.3, rng, decay=10.0, skin=0.5), 0.85, 0.8))
    return trim(roomy(out, 0.25, tail=0.2), 1.1)


def switch(rng):
    return trim(mixed((wood(1300, 0.05, rng, decay=110.0), 0, 0.7), (wood(950, 0.06, rng, decay=90.0), 0.035, 0.6),
                      (thump(0.08, 120), 0.035, 0.3)), 0.15)


def lantern_light(rng):
    out = mixed((whoosh(0.25, rng, 500, 1800, q=1.0, peak=0.5), 0, 0.6), (bell(midi(scale(12)), 0.6, decay=4.0), 0.15, 0.35),
                (crackle(0.4, rng, 30, path=lambda u: 1.0 - u), 0.15, 0.3))
    return trim(roomy(out, 0.25, tail=0.15), 0.65)


def trap_spring(rng):
    twang = tone(0.4, lambda u: 220 * (110 / 220) ** min(1.0, u * 3), decay=7.0, attack=0.001, wave=(1.0, 0.5, 0.3, 0.2),
                 vibrato=(18.0, 0.03))
    return trim(mixed((wood(700, 0.08, rng, decay=60.0), 0, 1.0), (twang, 0.01, 0.6), (whoosh(0.15, rng, 3000, 1000), 0, 0.4)), 0.4)


def puzzle_solve(rng):
    out = arpeggio(rng, [scale(d) for d in (5, 7, 8, 10, 12)], 0.08, seconds=0.7, sustain=0.9, gain=0.5, bright=0.7)
    add(out, shimmer(0.6, rng, [scale(15), scale(17)], decay=4.0, gain=0.3), 0.32)
    return trim(roomy(out, 0.3, tail=0.2), 0.95)


def boss_door(rng):
    out = mixed((gong(55, 1.5), 0, 0.9), (drum(60, 35, 1.0, rng, decay=3.0, skin=0.4), 0, 0.8),
                (grind(1.2, rng, 200, rough=0.85, q=0.8, swell=lambda u: min(1.0, u / 0.2) * min(1.0, (1.0 - u) / 0.2)), 0.25, 0.7))
    return trim(roomy(out, 0.35, size=1.3, tail=0.3), 1.5)


# --- The fishing -------------------------------------------------------------------------------------------------------------------

def reel(seconds, rng, rate, slow=0.0):
    out = []
    t = 0.0
    while t < seconds:
        add(out, wood(2600 + rng.uniform(-100, 100), 0.02, rng, decay=200.0), t, rng.uniform(0.6, 1.0))
        t += (1.0 / rate) * (1.0 + slow * t / seconds)
    return out


def fish_cast(rng):
    whip = whoosh(0.22, rng, 1500, 5500, q=1.4, peak=0.7)
    return trim(mixed((whip, 0, 1.0), (reel(0.3, rng, 40, slow=2.5), 0.2, 0.35)), 0.6)


def fish_plop(rng):
    return trim(mixed((bubble(280, 0.15, rise=2.6, decay=20.0), 0, 1.0), (splash(rng, 0.25, size=0.7, bubbles=3), 0, 0.5)), 0.28)


def fish_nibble(rng):
    return trim(mixed((bubble(950, 0.04, rise=1.5, decay=90.0), 0, 1.0),
                      (envelope(bandpass(noise(0.04, rng), 3000, q=1.0), 200.0), 0, 0.3)), 0.08)


def fish_bite(rng):
    sting = mixed((pluck(midi(81), 0.4, rng, sustain=0.5, bright=0.8), 0, 0.5), (pluck(midi(82), 0.4, rng, sustain=0.5, bright=0.8), 0, 0.5),
                  (wood(1900, 0.1, rng), 0, 0.4))
    return trim(mixed((splash(rng, 0.4, size=1.0, bubbles=6), 0, 0.9), (sting, 0.02, 1.0)), 0.45)


def fish_reel(rng):
    whir = wind(0.6, rng, 1800, 2200, q=2.0, swell=lambda u: min(1.0, u / 0.1) * min(1.0, (1.0 - u) / 0.1))
    return trim(mixed((reel(0.6, rng, 26), 0, 0.8), (whir, 0, 0.3)), 0.6)


def fish_leap(rng):
    burst = wind(0.25, rng, 700, 3000, q=0.8, swell=rise_fall(0.15, 1.5))
    out = mixed((burst, 0, 1.0), (splash(rng, 0.3, size=1.2, bubbles=4), 0, 0.6))
    for _ in range(10):
        add(out, bubble(rng.uniform(1200, 2600), 0.03, rise=1.4, decay=90.0), rng.uniform(0.2, 0.55), rng.uniform(0.1, 0.3))
    return trim(out, 0.6)


def fish_miss(rng):
    sink = glide(700, 200, 0.35, 7.0, shape=0.3)
    return trim(mixed((bubble(300, 0.1, rise=1.6, decay=30.0), 0, 0.6), (sink, 0.03, 0.4),
                      (envelope(lowpass(noise(0.2, rng), 900), 18.0), 0, 0.4)), 0.4)


# --- The interface -----------------------------------------------------------------------------------------------------------------

def ui_open(rng):
    return trim(mixed((paper(0.22, rng, 260, 3000), 0, 1.0), (wood(900, 0.05, rng, decay=90.0), 0.0, 0.15)), 0.22)


def ui_page(rng):
    return trim(whoosh(0.16, rng, 1500, 4200, q=0.9, peak=0.5), 0.16)


def ui_paper(rng):
    return trim(mixed((paper(0.28, rng, 300, 2600), 0, 1.0), (thump(0.05, 200), 0.02, 0.15)), 0.28)


def ui_book_open(rng):
    return trim(mixed((thump(0.12, 120, rng), 0, 0.6), (whoosh(0.25, rng, 1200, 3500, q=0.9, peak=0.4), 0.06, 1.0)), 0.35)


def ui_book_close(rng):
    clap = envelope(lowpass(noise(0.1, rng), 1800), 45.0, attack=0.001)
    return trim(mixed((whoosh(0.2, rng, 3000, 1200, q=0.9, peak=0.6), 0, 0.8), (clap, 0.18, 1.0), (thump(0.1, 110), 0.18, 0.6)), 0.32)


def ui_tab(rng):
    return trim(mixed((pluck(midi(scale(13)), 0.1, rng, sustain=0.1, pick=0.4), 0, 0.6), (paper(0.06, rng, 300), 0, 0.4)), 0.1)


def ui_back(rng):
    return trim(mixed((pluck(midi(81), 0.12, rng, sustain=0.12), 0, 0.6), (pluck(midi(74), 0.12, rng, sustain=0.12), 0.05, 0.6)), 0.17)


def ui_refuse(rng):
    knock = lowpass(wood(300, 0.08, rng, decay=70.0), 1200)
    return trim(mixed((knock, 0, 1.0), (knock, 0.11, 0.8)), 0.22)


def ui_note(rng):
    out = []
    for k in range(3):
        stroke = grind(0.11, rng, 3600 + 300 * k, rough=0.8, q=1.4, swell=rise_fall(0.3, 1.0))
        add(out, stroke, 0.13 * k, 1.0)
        add(out, grains(0.11, rng, 200, 5000, decay=3000), 0.13 * k, 0.4)
    return trim(out, 0.4)


def coins(rng):
    out = []
    for k in range(5):
        f = rng.uniform(2600, 3600)
        clink = [a + 0.5 * b for a, b in zip(glide(f, f, 0.2, 18.0), glide(f * 2.32, f * 2.32, 0.2, 28.0))]
        add(out, clink, 0.06 * k + rng.uniform(0, 0.03), rng.uniform(0.4, 0.8))
        add(out, envelope(bandpass(noise(0.02, rng), 5000, q=1.0), 300.0), 0.06 * k, 0.3)
    return trim(out, 0.48)


def craft_work(rng):
    out = []
    for k in range(4):
        tap = envelope(lowpass(noise(0.07, rng), 1300 + 200 * k), 50.0, attack=0.003)
        add(out, tap, 0.12 * k + rng.uniform(0, 0.02), 1.0)
        add(out, wood(600 + 60 * k, 0.05, rng, decay=90.0), 0.12 * k, 0.2)
    return trim(out, 0.52)


def craft_done(rng):
    out = arpeggio(rng, [scale(d) for d in (5, 8, 10, 12, 13, 15)], 0.05, seconds=0.7, sustain=0.8, gain=0.5, bright=0.75)
    add(out, bell(midi(scale(17)), 0.5, decay=5.0), 0.3, 0.35)
    return trim(roomy(out, 0.3, tail=0.2), 0.85)


# --- The wild chromis --------------------------------------------------------------------------------------------------------------

def wild_wings(rng):
    out = []
    for k in range(4):
        add(out, whoosh(0.1, rng, 500, 1400, q=0.9, peak=0.4), 0.12 * k, 1.0 - 0.15 * k)
        add(out, thump(0.06, 140), 0.12 * k + 0.04, 0.15)
    return trim(out, 0.52)


def wild_rustle(rng):
    out = []
    for at, size in ((0.0, 1.0), (0.18, 0.7), (0.3, 0.9)):
        add(out, grains(0.2, rng, 700, 3200, q=0.7, decay=1000, path=rise_fall(0.2, 1.0)), at, size)
        add(out, whoosh(0.2, rng, 1800, 900, q=0.8), at, 0.4 * size)
    return trim(out, 0.5)


def wild_charge(rng):
    sting = mixed((pluck(midi(81), 0.4, rng, sustain=0.4, bright=0.85), 0, 0.5), (pluck(midi(82), 0.4, rng, sustain=0.4, bright=0.85), 0, 0.5),
                  (pluck(midi(93), 0.3, rng, sustain=0.3), 0.06, 0.3))
    return trim(mixed((wood(1900, 0.12, rng), 0, 0.7), (drum(190, 150, 0.12, rng, decay=26.0, skin=0.5, skin_cut=3500), 0, 0.6),
                      (sting, 0.01, 1.0)), 0.42)


# --- The battles -------------------------------------------------------------------------------------------------------------------

def cast_normal(rng):
    return trim(mixed((whoosh(0.3, rng, 2200, 700, q=1.0, peak=0.2), 0, 1.0), (wood(900, 0.1, rng), 0.05, 0.5),
                      (drum(190, 150, 0.12, rng, decay=26.0, skin=0.5, skin_cut=3500), 0.05, 0.4)), 0.35)


def cast_fire(rng):
    roar = envelope(lowpass(noise(0.45, rng), 500), 4.0, attack=0.05)
    return trim(mixed((whoosh(0.45, rng, 300, 2500, q=0.8, peak=0.55), 0, 1.0), (roar, 0, 0.8),
                      (crackle(0.45, rng, 120, path=lambda u: u), 0, 0.6), (glide(120, 200, 0.45, 3.0), 0, 0.3)), 0.45)


def cast_water(rng):
    out = mixed((whoosh(0.45, rng, 800, 2000, q=1.0, peak=0.4), 0, 0.6), (splash(rng, 0.35, size=1.1, bubbles=4), 0, 0.7))
    for k in range(12):
        add(out, bubble(500 + 90 * k + rng.uniform(-50, 50), 0.05), 0.03 * k, 0.3)
    return trim(out, 0.45)


def cast_electric(rng):
    hum = highpass(gate(buzz(0.45, 90, rng, duty=0.3, jitter=0.02), 22, depth=0.9, duty=0.6, rng=rng), 500)
    zap = tone(0.12, lambda u: 2000 * 2 ** (u * 1.2), decay=10.0, wave=(1.0, 0.0, 0.3))
    out = mixed((hum, 0, 0.35), (grains(0.45, rng, 200, decay=3000), 0, 0.5), (zap, 0, 0.3), (zap, 0.2, 0.25))
    return trim([s * min(1.0, (0.45 - i / RATE) / 0.15) for i, s in enumerate(out)], 0.45)


def cast_grass(rng):
    leaves = grains(0.45, rng, 600, 4500, q=0.8, decay=1200, path=rise_fall(0.4, 1.0))
    return trim(mixed((leaves, 0, 0.8), (whoosh(0.4, rng, 900, 2400), 0, 0.4),
                      (arpeggio(rng, [scale(10), scale(12), scale(14)], 0.07, sustain=0.5), 0.05, 0.6)), 0.45)


def cast_ice(rng):
    out = mixed((wind(0.5, rng, 6000, 8000, q=1.2, swell=rise_fall(0.3, 1.0)), 0, 0.6),
                (tone(0.5, lambda u: 3000 + 300 * u, decay=5.0, wave=(1.0, 0.0, 0.4)), 0, 0.12))
    for k in range(5):
        add(out, bell(midi(scale(rng.choice((15, 16, 17, 18, 19)))), 0.35, decay=8.0), 0.05 * k + rng.uniform(0, 0.02), 0.3)
    return trim(roomy(out, 0.25, tail=0.1), 0.5)


def cast_fighting(rng):
    return trim(mixed((whoosh(0.1, rng, 1200, 3500, q=1.0, peak=0.8), 0, 0.6), (drum(150, 65, 0.35, rng, decay=10.0, skin=0.7), 0.08, 1.0),
                      (envelope(noise(0.05, rng), 120.0), 0.08, 0.5)), 0.4)


def cast_poison(rng):
    gurgle = am(lowpass(noise(0.5, rng), 600), 12.0, 0.8)
    out = mixed((gurgle, 0, 1.0), (envelope(highpass(noise(0.5, rng), 3500), 6.0, attack=0.05), 0, 0.25))
    for _ in range(12):
        add(out, bubble(rng.uniform(180, 450), 0.08, rise=1.5, decay=30.0), rng.uniform(0, 0.4), rng.uniform(0.2, 0.4))
    return trim(out, 0.5)


def cast_ground(rng):
    rumble = envelope(lowpass(noise(0.5, rng), 200), 3.0, attack=0.04)
    return trim(mixed((drum(70, 38, 0.5, rng, decay=5.0, skin=0.5), 0, 1.0), (rumble, 0, 1.2),
                      (grains(0.5, rng, 300, 900, q=0.9, decay=500, path=lambda u: 1.0 - u), 0, 0.5)), 0.5)


def cast_flying(rng):
    gust = wind(0.45, rng, 500, 2500, q=1.0, path=lambda u: math.sin(math.pi * u), swell=rise_fall(0.4, 1.2))
    return trim(mixed((am(gust, 9.0, 0.5), 0, 1.0), (whoosh(0.1, rng, 600, 1400), 0.0, 0.4), (whoosh(0.1, rng, 600, 1400), 0.11, 0.4)), 0.45)


def cast_psychic(rng):
    wobble = tone(0.5, lambda u: 600 * (1100 / 600) ** u, attack=0.05, release=0.1, vibrato=(9.0, 0.05))
    ring = [w * math.sin(TAU * 440 * i / RATE) for i, w in enumerate(wobble)]
    out = mixed((wobble, 0, 0.5), (ring, 0, 0.3), (shimmer(0.4, rng, [scale(12), scale(15)], decay=5.0, spread=0.12), 0.1, 0.6))
    return trim(roomy(out, 0.4, tail=0.15), 0.5)


def cast_bug(rng):
    chitter = gate(bandpass(saw(0.4, lambda u: 300 + 100 * u), 2500, q=2.0), 40, depth=0.95, duty=0.45, rng=rng)
    return trim(mixed((chitter, 0, 1.0), (grains(0.4, rng, 250, 6000, decay=2500), 0, 0.4),
                      (whoosh(0.4, rng, 2000, 3500, q=1.5), 0, 0.3)), 0.4)


def cast_rock(rng):
    out = mixed((drum(90, 50, 0.4, rng, decay=8.0, skin=0.5), 0, 0.7))
    for k in range(4):
        add(out, wood(rng.uniform(260, 420), 0.12, rng, decay=50.0), 0.06 * k + rng.uniform(0, 0.03), 0.8 - 0.1 * k)
    add(out, grains(0.4, rng, 200, 2000, q=1.0, decay=800, path=lambda u: 1.0 - u), 0, 0.4)
    return trim(out, 0.45)


def cast_ghost(rng):
    breath = wind(0.5, rng, 700, 300, q=1.4, path=lambda u: u + 0.15 * math.sin(TAU * 4 * u), swell=rise_fall(0.4, 1.0))
    moan = tone(0.5, lambda u: midi(63) * 2 ** (-3 * u / 12), attack=0.1, release=0.12, wave=(1.0, 0.2, 0.05), vibrato=(5.0, 0.04))
    return trim(roomy(mixed((breath, 0, 1.0), (moan, 0, 0.3)), 0.5, tail=0.15), 0.5)


def cast_dragon(rng):
    growl = bandpass(saw(0.5, lambda u: 70 + 20 * math.sin(math.pi * u), growl=0.7), 500, q=1.0)
    growl = [g * rise_fall(0.3, 1.0)(i / count(0.5)) for i, g in enumerate(growl)]
    return trim(mixed((growl, 0, 1.0), (gong(73, 0.5), 0, 0.4), (whoosh(0.5, rng, 200, 900, q=0.8), 0, 0.5)), 0.5)


def cast_steel(rng):
    """A blade drawn : a slash, then a metallic ring (inharmonic partials, a slow beat between two of them)."""
    slash = wind(0.12, rng, 6000, 2500, q=1.2, swell=rise_fall(0.2, 1.0))
    ring = [0.0] * count(0.5)
    for ratio, gain, decay in ((1.0, 1.0, 6.0), (1.006, 0.8, 6.0), (2.76, 0.5, 9.0), (4.07, 0.35, 12.0), (5.93, 0.2, 16.0)):
        add(ring, glide(1650 * ratio, 1650 * ratio, 0.5, decay, attack=0.001), 0, gain)
    scrape = grind(0.12, rng, 4200, rough=0.6, q=2.0, swell=rise_fall(0.3, 1.0))
    return trim(mixed((slash, 0, 0.8), (scrape, 0, 0.4), (ring, 0.05, 0.25)), 0.5)


def cast_dark(rng):
    """A low, sly whoosh, a muted pulse beneath it (two beats of a heart)."""
    sly = wind(0.5, rng, 900, 250, q=1.3, path=lambda u: u ** 0.6, swell=rise_fall(0.35, 1.2))
    out = mixed((sly, 0, 1.0), (whoosh(0.5, rng, 2000, 700, q=1.5, peak=0.3), 0, 0.2))
    for at, gain in ((0.05, 1.0), (0.28, 0.7)):
        add(out, lowpass(drum(70, 45, 0.25, rng, decay=14.0, skin=0.2, skin_cut=400), 300), at, gain * 1.4)
    return trim(out, 0.5)


def battle_super(rng):
    return trim(mixed((drum(110, 50, 0.5, rng, decay=7.0, skin=0.6), 0, 1.0), (drum(130, 60, 0.4, rng, decay=9.0, skin=0.5), 0.08, 0.7),
                      (pluck(midi(74), 0.4, rng, bright=0.8), 0.02, 0.5), (pluck(midi(81), 0.4, rng, bright=0.8), 0.07, 0.5)), 0.5)


def battle_weak(rng):
    return trim(mixed((thump(0.2, 95, rng, dull=0.8), 0, 1.0), (pluck(midi(62), 0.3, rng, bright=0.3, sustain=0.3), 0.02, 0.35),
                      (pluck(midi(57), 0.3, rng, bright=0.3, sustain=0.3), 0.1, 0.35)), 0.35)


def battle_dodge(rng):
    return trim(whoosh(0.25, rng, 3000, 800, q=1.2, peak=0.2), 0.25)


def battle_heal(rng):
    out = arpeggio(rng, [scale(d) for d in (5, 7, 8, 10)], 0.09, seconds=0.6, sustain=0.8, gain=0.4)
    add(out, shimmer(0.6, rng, [scale(12), scale(15), scale(17)], decay=4.0, spread=0.08, gain=0.3), 0.25)
    add(out, flute(midi(scale(10)), 0.6, rng, breath=0.1), 0.15, 0.2)
    return trim(roomy(out, 0.3, tail=0.2), 0.85)


def battle_flee(rng):
    out = []
    feet = step("sand", False)
    for k, at in enumerate((0.0, 0.1, 0.18, 0.25, 0.31, 0.36)):
        add(out, feet(rng), at, 1.0 - 0.14 * k)
    add(out, whoosh(0.4, rng, 1500, 600), 0.15, 0.4)
    return trim(out, 0.6)


def battle_exp(rng):
    return trim(mixed((pluck(midi(93), 0.05, rng, sustain=0.06, pick=0.5), 0, 1.0)), 0.05)


def status_burn(rng):
    sizzle = am(highpass(noise(0.6, rng), 3000), 30.0, 0.6)
    sizzle = [s * rise_fall(0.15, 1.2)(i / count(0.6)) for i, s in enumerate(sizzle)]
    return trim(mixed((sizzle, 0, 0.6), (crackle(0.6, rng, 80, path=lambda u: 1.0 - u), 0, 0.8), (whoosh(0.3, rng, 400, 1500), 0, 0.5)), 0.6)


def status_poison(rng):
    out = mixed((am(lowpass(noise(0.6, rng), 500), 9.0, 0.8), 0, 0.5))
    for k in range(8):
        add(out, bubble(500 - 40 * k, 0.09, rise=0.7, decay=28.0), 0.07 * k, 0.4)
    return trim(out, 0.6)


def status_sleep(rng):
    out = mixed((flute(midi(scale(13)), 0.35, rng, breath=0.2, vibrato=0.0), 0, 0.5),
                (flute(midi(scale(10)), 0.45, rng, breath=0.25, vibrato=0.0), 0.33, 0.45))
    out = [s * min(1.0, (0.8 - i / RATE) / 0.2) for i, s in enumerate(out[:count(0.8)])]
    return trim(roomy(out, 0.4, tail=0.1), 0.8)


def status_paralysis(rng):
    out = []
    for k in range(3):
        burst = highpass(buzz(0.08, 120 + 30 * k, rng, duty=0.25, jitter=0.03), 600)
        add(out, envelope(burst, 25.0), 0.13 * k, 0.4)
        add(out, grains(0.08, rng, 300, decay=3000), 0.13 * k, 0.4)
    add(out, tone(0.1, lambda u: 2500 * 2 ** u, decay=12.0, wave=(1.0, 0.0, 0.3)), 0.38, 0.25)
    return trim(out, 0.5)


def status_freeze(rng):
    crack = envelope(highpass(noise(0.15, rng), 4000), 40.0, attack=0.0005)
    out = mixed((crack, 0, 0.8))
    for k, d in enumerate((20, 19, 17, 16, 15)):
        add(out, bell(midi(scale(d)), 0.4, decay=7.0), 0.03 + 0.06 * k, 0.3)
    add(out, wind(0.7, rng, 6000, 7500, q=1.2, swell=rise_fall(0.2, 1.0)), 0, 0.3)
    return trim(roomy(out, 0.3, tail=0.1), 0.7)


def status_confusion(rng):
    out = []
    for k, d in enumerate((12, 15, 13, 16, 12, 15)):
        note = bell(midi(scale(d)), 0.3, decay=7.0)
        note = [s * (0.7 + 0.3 * math.sin(TAU * 7 * i / RATE)) for i, s in enumerate(note)]
        add(out, note, 0.08 * k, 0.35)
    add(out, tone(0.6, lambda u: 900 * 2 ** (0.4 * math.sin(TAU * 1.5 * u)), attack=0.05, release=0.1, vibrato=(11.0, 0.02)), 0, 0.12)
    return trim(roomy(out, 0.3, tail=0.1), 0.7)


# The sounds every battle plays (Fight/BattleSounds : an attack set off, a hit, a strong hit, a guard, a status, a dash, a K.O.)
def battle_cast(rng):
    # Set off, whatever its type (each type has its own : cast_<type>) : a brush flicked, a clapper
    return trim(mixed((whoosh(0.22, rng, 1800, 900, q=1.1, peak=0.25), 0, 1.0), (wood(1100, 0.08, rng), 0.02, 0.6)), 0.22)


def battle_hit(rng):
    # A blow lands : the small drum struck, a dry clap
    return trim(mixed((drum(170, 90, 0.16, rng, decay=22.0, skin=0.7, skin_cut=2600), 0, 1.0), (wood(700, 0.06, rng, decay=70.0), 0, 0.5),
                      (lowpass(envelope(noise(0.08, rng), 45.0), 2500), 0, 0.4)), 0.18)


def battle_strong_hit(rng):
    # A heavy blow : the big drum, its skin ringing, the clapper twice
    return trim(mixed((drum(95, 45, 0.32, rng, decay=10.0, skin=0.7, skin_cut=1800), 0, 1.0), (drum(150, 80, 0.2, rng, decay=20.0, skin=0.6), 0, 0.6),
                      (wood(620, 0.08, rng), 0, 0.5), (wood(540, 0.08, rng), 0.05, 0.35)), 0.32)


def battle_guard(rng):
    # A blow stopped : wood against wood, a bell muffled
    return trim(roomy(mixed((wood(480, 0.12, rng, decay=30.0), 0, 1.0), (bell(midi(scale(7)), 0.35, decay=9.0), 0.0, 0.35),
                            (thump(0.12, 120, rng, dull=0.7), 0, 0.5)), 0.2, tail=0.1), 0.4)


def battle_status(rng):
    # A status taken (each its own : status_<name>) : three notes of the koto falling, a breath
    out = mixed((pluck(midi(scale(8)), 0.3, rng, bright=0.5), 0, 0.6), (pluck(midi(scale(6)), 0.3, rng, bright=0.5), 0.08, 0.6),
                (pluck(midi(scale(4)), 0.3, rng, bright=0.5), 0.16, 0.6), (whoosh(0.4, rng, 900, 400, q=1.0, peak=0.2), 0.05, 0.4))
    return trim(out, 0.45)


def battle_dash(rng):
    # A dash across the arena : the wind of a long stroke, the feet pushing off
    return trim(mixed((whoosh(0.25, rng, 600, 2600, q=0.9, peak=0.35), 0, 1.0), (thump(0.08, 110, rng, dull=0.5), 0, 0.4)), 0.25)


def battle_ko(rng):
    # Down : the big drum once, the koto falling an octave, the room ringing
    out = mixed((drum(80, 40, 0.6, rng, decay=5.0, skin=0.5), 0, 1.0), (pluck(midi(scale(5)), 0.7, rng, bright=0.4, sustain=0.9), 0.05, 0.5),
                (pluck(midi(scale(0)), 0.8, rng, bright=0.35, sustain=1.0), 0.25, 0.5), (whoosh(0.6, rng, 1200, 200, q=0.8, peak=0.2), 0.1, 0.4))
    return trim(roomy(out, 0.35, tail=0.3), 0.9)


# The one-shots : their mean level (dB)
SOUNDS = {}
LOUDNESS = {}


def sound(name, make, db):
    SOUNDS[name] = make
    LOUDNESS[name] = db


for _ground in ("grass", "sand", "wood", "stone", "water", "snow"):
    sound(f"step_{_ground}", step(_ground, False), -30.0)
    sound(f"step_{_ground}_2", step(_ground, True), -30.5)
for _name, _make, _db in (
        ("door_in", door(True), -22.0), ("door_out", door(False), -23.0),
        ("teleport", teleport, -20.0), ("surf_start", surf_start, -20.0), ("surf_end", surf_end, -22.0),
        ("ice_slide", ice_slide, -25.0), ("pit_fall", pit_fall, -21.0),
        ("brush_stroke", brush_stroke, -24.0), ("brush_wash", brush_wash, -24.0), ("palette_dab", palette_dab, -24.0),
        ("palette_dry", palette_dry, -25.0), ("palette_refill", palette_refill, -21.0),
        ("cut_bramble", cut_bramble, -19.0), ("break_boulder", break_boulder, -16.0), ("shrub_pick", shrub_pick, -22.0),
        ("ink_reveal", ink_reveal, -22.0), ("brazier_light", brazier_light, -19.0), ("seed_grow", seed_grow, -21.0),
        ("water_rise", water_rise, -22.0), ("lever", lever, -19.0), ("kiln_roar", kiln_roar, -18.0), ("stone_tint", stone_tint, -21.0),
        ("fish_cast", fish_cast, -22.0), ("fish_plop", fish_plop, -21.0), ("fish_nibble", fish_nibble, -26.0),
        ("fish_bite", fish_bite, -17.0), ("fish_reel", fish_reel, -23.0), ("fish_leap", fish_leap, -18.0), ("fish_miss", fish_miss, -23.0),
        ("lock_open", lock_open, -21.0), ("gate_open", gate_open, -18.0), ("switch", switch, -22.0),
        ("lantern_light", lantern_light, -22.0), ("trap_spring", trap_spring, -18.0), ("puzzle_solve", puzzle_solve, -19.0),
        ("boss_door", boss_door, -16.0),
        ("ui_open", ui_open, -28.0), ("ui_page", ui_page, -29.0), ("ui_paper", ui_paper, -28.0), ("ui_book_open", ui_book_open, -26.0),
        ("ui_book_close", ui_book_close, -25.0), ("ui_tab", ui_tab, -28.0), ("ui_back", ui_back, -28.0),
        ("ui_refuse", ui_refuse, -25.0), ("ui_note", ui_note, -28.0),
        ("coins", coins, -21.0), ("craft_work", craft_work, -24.0), ("craft_done", craft_done, -19.0),
        ("wild_wings", wild_wings, -22.0), ("wild_rustle", wild_rustle, -22.0), ("wild_charge", wild_charge, -18.0),
        ("cast_normal", cast_normal, -18.0), ("cast_fire", cast_fire, -18.0), ("cast_water", cast_water, -18.0),
        ("cast_electric", cast_electric, -18.0), ("cast_grass", cast_grass, -18.0), ("cast_ice", cast_ice, -18.0),
        ("cast_fighting", cast_fighting, -17.0), ("cast_poison", cast_poison, -18.0), ("cast_ground", cast_ground, -17.0),
        ("cast_flying", cast_flying, -18.0), ("cast_psychic", cast_psychic, -18.0), ("cast_bug", cast_bug, -18.0),
        ("cast_rock", cast_rock, -17.0), ("cast_ghost", cast_ghost, -19.0), ("cast_dragon", cast_dragon, -17.0),
        ("cast_steel", cast_steel, -18.0), ("cast_dark", cast_dark, -18.0),
        ("battle_cast", battle_cast, -18.0), ("battle_hit", battle_hit, -15.0), ("battle_strong_hit", battle_strong_hit, -14.0),
        ("battle_guard", battle_guard, -17.0), ("battle_status", battle_status, -19.0), ("battle_dash", battle_dash, -20.0),
        ("battle_ko", battle_ko, -16.0),
        ("battle_super", battle_super, -15.0), ("battle_weak", battle_weak, -20.0),
        ("battle_dodge", battle_dodge, -22.0), ("battle_heal", battle_heal, -20.0), ("battle_flee", battle_flee, -22.0),
        ("battle_exp", battle_exp, -28.0),
        ("status_burn", status_burn, -21.0), ("status_poison", status_poison, -21.0), ("status_sleep", status_sleep, -24.0),
        ("status_paralysis", status_paralysis, -20.0), ("status_freeze", status_freeze, -20.0), ("status_confusion", status_confusion, -21.0)):
    sound(_name, _make, _db)


# --- The ambiences -----------------------------------------------------------------------------------------------------------------

AMBIENT_DB = -30.0
OVERLAP = 1.0


def bed(seconds, make):
    """A bed of noise "seconds" long, made OVERLAP longer, its end cross-faded over its start (equal power) : it loops."""
    s = make(seconds + OVERLAP)
    n = count(seconds)
    x = count(OVERLAP)
    out = s[:n]
    for i in range(x):
        a = math.sin(0.5 * math.pi * i / x)
        out[i] = s[i] * a + s[n + i] * math.cos(0.5 * math.pi * i / x)
    return out


def fold(sound, seconds):
    """What rings past the end carried over the start."""
    n = count(seconds)
    out = list(sound[:n]) + [0.0] * max(0, n - len(sound))
    for i in range(n, len(sound)):
        out[i % n] += sound[i]
    return out


def loop(seconds, beds, mix, room=1.0):
    """The loop : the beds (left, right), the events of "mix" with their room, folded."""
    left = reverb(mix.send, size=room, spread=0, tail=0.0)
    right = reverb(mix.send, size=room, spread=23, tail=0.0)
    out = []
    for b, dry, wet in ((beds[0], mix.left, left), (beds[1], mix.right, right)):
        events = fold([d + w for d, w in zip(dry, wet)], seconds)
        out.append([e + s for e, s in zip(events, b)])
    return out


def slow_swell(rng, depth, rates=(0.13, 0.31, 0.07)):
    phases = [rng.uniform(0, TAU) for _ in rates]
    return lambda t: 1.0 - depth + depth * 0.5 * (1.0 + sum(math.sin(TAU * r * t + p) for r, p in zip(rates, phases)) / len(rates))


def ambient_wind(rng):
    seconds = 16.0

    def side(length):
        low = bandpass(noise(length, rng), 300, 700, q=0.7, path=lambda u: 0.5 + 0.5 * math.sin(TAU * 2.3 * u + rng.uniform(0, 6)))
        whistle = bandpass(noise(length, rng), 900, 1600, q=4.0, path=lambda u: 0.5 + 0.5 * math.sin(TAU * 1.7 * u))
        swell = slow_swell(rng, 0.8)
        return [(lw + 0.25 * w) * swell(i / RATE) for i, (lw, w) in enumerate(zip(low, whistle))]

    return loop(seconds, (bed(seconds, side), bed(seconds, side)), Mix(seconds + 1.0))


def ambient_waves(rng):
    seconds = 14.0
    mix = Mix(seconds + 6.0)
    t = 0.0
    while t < seconds:
        length = rng.uniform(3.5, 4.5)
        rise = wind(length, rng, 300, 900, q=0.6, swell=lambda u: (u / 0.4) ** 2 if u < 0.4 else ((1.0 - u) / 0.6) ** 2)
        crash = wind(length, rng, 2500, 1200, q=0.5, swell=lambda u: 0.0 if u < 0.38 else ((u - 0.38) / 0.04 if u < 0.42 else ((1.0 - u) / 0.58) ** 2.5))
        hiss = wind(length, rng, 5000, 3500, q=0.8, swell=lambda u: 0.0 if u < 0.42 else math.sin(math.pi * (u - 0.42) / 0.58) ** 2)
        mix.put([a + 0.7 * b + 0.35 * c for a, b, c in zip(rise, crash, hiss)], t, 1.0, pan=rng.uniform(-0.5, 0.5), room=0.15)
        t += rng.uniform(3.0, 4.2)
    beds = [bed(seconds, lambda length: lowpass(noise(length, rng), 250)) for _ in range(2)]
    return loop(seconds, [[0.6 * s for s in b] for b in beds], mix)


def ambient_rain(rng):
    seconds = 12.0

    def side(length):
        hiss = bandpass(noise(length, rng), 3500, q=0.5)
        drops = grains(length, rng, 180, 3000, q=0.7, decay=1500, sizes=(0.1, 1.0))
        return [0.6 * h + d for h, d in zip(hiss, drops)]

    mix = Mix(seconds + 2.0)
    for _ in range(40):
        f = rng.uniform(1200, 3000)
        mix.put(bubble(f, 0.05, rise=1.3, decay=70.0), rng.uniform(0, seconds), rng.uniform(0.05, 0.2), pan=rng.uniform(-0.8, 0.8), room=0.3)
    return loop(seconds, (bed(seconds, side), bed(seconds, side)), mix, room=0.8)


def ambient_fire(rng):
    seconds = 10.0

    def side(length):
        rumble = lowpass(noise(length, rng), 220)
        flicker = slow_swell(rng, 0.5, rates=(0.7, 1.9, 0.33))
        roar = bandpass(noise(length, rng), 600, q=0.6)
        return [(2.0 * r + 0.25 * o) * flicker(i / RATE) for i, (r, o) in enumerate(zip(rumble, roar))]

    mix = Mix(seconds + 1.0)
    for _ in range(2):
        mix.put(crackle(seconds, rng, 18), 0, 0.7, pan=rng.uniform(-0.5, 0.5), room=0.1)
    for _ in range(14):
        pop = envelope(bandpass(noise(0.05, rng), rng.uniform(700, 1400), q=1.0), 120.0, attack=0.0005)
        mix.put(pop, rng.uniform(0, seconds), rng.uniform(0.6, 1.2), pan=rng.uniform(-0.6, 0.6), room=0.15)
    return loop(seconds, (bed(seconds, side), bed(seconds, side)), mix, room=0.6)


def ambient_cave(rng):
    seconds = 14.0

    def side(length):
        air = lowpass(noise(length, rng), 140)
        hollow = bandpass(noise(length, rng), 380, q=3.0)
        swell = slow_swell(rng, 0.4)
        return [(3.0 * a + 0.15 * h) * swell(i / RATE) for i, (a, h) in enumerate(zip(air, hollow))]

    mix = Mix(seconds + 3.0)
    t = rng.uniform(0.2, 1.0)
    while t < seconds:
        f = rng.choice((1100, 1350, 1600, 1900, 2300))
        drip = mixed((bubble(f, 0.08, rise=2.0, decay=35.0), 0, 1.0), (bubble(f * 1.5, 0.05, rise=1.6, decay=60.0), 0.002, 0.3))
        mix.put(drip, t, rng.uniform(0.25, 0.6), pan=rng.uniform(-0.8, 0.8), room=0.9)
        t += rng.uniform(0.8, 2.2)
    return loop(seconds, (bed(seconds, side), bed(seconds, side)), mix, room=1.4)


def chirp(rng, motif):
    """A bird : quick glides between notes of the scale, high, a trill in some."""
    out = []
    at = 0.0
    for kind, a, b, length in motif:
        f0, f1 = midi(scale(a, 86)), midi(scale(b, 86))
        vib = (38.0, 0.04) if kind == "trill" else (0.0, 0.0)
        out_note = tone(length, lambda u, f0=f0, f1=f1: f0 * (f1 / f0) ** u, attack=0.005, release=0.02, wave=(1.0, 0.08), vibrato=vib)
        add(out, out_note, at, 1.0)
        at += length + rng.uniform(0.02, 0.06)
    return out


BIRDS = (
    (("glide", 0, 3, 0.07), ("glide", 3, 1, 0.05), ("glide", 0, 3, 0.07), ("glide", 3, 1, 0.05)),
    (("trill", 4, 4, 0.35), ("glide", 4, 2, 0.12)),
    (("glide", 2, 5, 0.12), ("glide", 5, 5, 0.05), ("glide", 5, 3, 0.18)),
    (("glide", 7, 4, 0.04), ("glide", 7, 4, 0.04), ("glide", 7, 4, 0.04), ("glide", 6, 3, 0.04), ("glide", 6, 3, 0.04)),
)


def ambient_birds(rng):
    seconds = 16.0

    def side(length):
        leaves = bandpass(noise(length, rng), 2500, q=0.6)
        swell = slow_swell(rng, 0.7)
        return [0.15 * l * swell(i / RATE) for i, l in enumerate(leaves)]

    mix = Mix(seconds + 3.0)
    t = rng.uniform(0.3, 1.0)
    while t < seconds:
        k = rng.randrange(len(BIRDS))
        pan = rng.uniform(-0.9, 0.9)
        call = chirp(rng, BIRDS[k])
        mix.put(call, t, rng.uniform(0.15, 0.4), pan=pan, room=0.35)
        if rng.random() < 0.4:
            mix.put(chirp(rng, BIRDS[k]), t + len(call) / RATE + rng.uniform(0.1, 0.3), rng.uniform(0.1, 0.3), pan=pan, room=0.35)
        t += rng.uniform(1.2, 3.0)
    return loop(seconds, (bed(seconds, side), bed(seconds, side)), mix, room=1.1)


def ambient_night(rng):
    seconds = 12.0

    def side(length):
        chorus = am(bandpass(noise(length, rng), 6000, q=2.0), 27.0, 0.7)
        return [0.12 * c for c in chorus]

    mix = Mix(seconds + 2.0)
    for _ in range(4):
        f = rng.uniform(3800, 5200)
        pan = rng.uniform(-0.9, 0.9)
        gain = rng.uniform(0.05, 0.18)
        pulse = tone(0.014, lambda u, f=f: f, attack=0.002, release=0.004, wave=(1.0, 0.0, 0.1))
        t = rng.uniform(0, 0.8)
        period = rng.uniform(0.55, 0.95)
        pulses = rng.choice((3, 4, 5))
        while t < seconds:
            for p in range(pulses):
                mix.put(pulse, t + p * 0.033, gain, pan=pan, room=0.25)
            t += period * rng.uniform(0.92, 1.08)
    # a far owl, once : two low notes of the flute
    owl = mixed((flute(midi(scale(-3)), 0.35, rng, breath=0.25, vibrato=0.0), 0, 1.0), (flute(midi(scale(-5)), 0.6, rng, breath=0.25), 0.45, 0.9))
    mix.put(owl, rng.uniform(2.0, 8.0), 0.12, pan=rng.uniform(-0.7, 0.7), room=0.6)
    return loop(seconds, (bed(seconds, side), bed(seconds, side)), mix, room=1.0)


AMBIENTS = {"wind": ambient_wind, "waves": ambient_waves, "rain": ambient_rain, "fire": ambient_fire, "cave": ambient_cave,
            "birds": ambient_birds, "night": ambient_night}


# --- The cries ---------------------------------------------------------------------------------------------------------------------

CRY_DB = -20.0
# The vowels : their formants (Hz)
VOWELS = {"a": (800, 1200, 2500), "e": (500, 1900, 2600), "i": (300, 2300, 3000), "o": (500, 850, 2500), "u": (350, 700, 2400),
          "ae": (650, 1700, 2500)}


def folders():
    """Where the species are : the base's Data/Monsters (its ids), then those of the packs that come with the game (Data/Packs/base.ini
    packs=), the ids of each (its pack.ini species=) : [(the folder of the data, the folder of its cries (none : the Sounds given), ids)].
    (The packs one installs, the Kanto pack, keep cries of their own.)"""
    def ranges(text):
        out = []
        for part in text.split(","):
            part = part.strip()
            if part:
                a, _, b = part.partition("-")
                out.append((int(a), int(b or a)))
        return out

    def ini(path):
        c = configparser.ConfigParser(interpolation=None, strict=False)
        c.read(path, encoding="utf-8")
        return c

    base = ini(os.path.join(ROOT, "Data", "Packs", "base.ini"))
    found = [(os.path.join(ROOT, "Data", "Monsters"), None, ranges(base.get("Pack", "species", fallback="")))]
    for pack in [p.strip() for p in base.get("Pack", "packs", fallback="").split(",") if p.strip()]:
        root = os.path.join(ROOT, pack)
        ids = ranges(ini(os.path.join(root, "pack.ini")).get("Pack", "species", fallback=""))
        if ids:
            found.append((os.path.join(root, "Data", "Monsters"), os.path.join(root, "Sounds"), ids))
    return found


def species():
    """Each species : its name, types, weight (kg), the first of its line, its stage in it ; "sounds" : where its cry goes (a pack's
    Sounds, none : the folder given)."""
    data = {}
    for folder, sounds, ids in folders():
        if not os.path.isdir(folder):
            continue
        for sid in sorted(int(f[:-4]) for f in os.listdir(folder) if f.endswith(".ini") and f[:-4].isdigit()):
            if ids and not any(a <= sid <= b for a, b in ids):
                continue
            c = configparser.ConfigParser(interpolation=None, strict=False)
            c.read(os.path.join(folder, f"{sid}.ini"), encoding="utf-8")
            weight = (float(c.get("Random", "weight_min", fallback="10")) + float(c.get("Random", "weight_max", fallback="10"))) / 2
            nxt = int(c.get("Evolution", "next_species", fallback="-1"))
            data[sid] = {"name": c.get("Description", "name", fallback=str(sid)), "types": (c.get("Description", "type1", fallback="plain"),
                         c.get("Description", "type2", fallback="none")), "weight": weight, "next": nxt, "sounds": sounds}
    before = {info["next"]: sid for sid, info in data.items() if info["next"] in data and info["next"] != sid}
    for sid, info in data.items():
        root, stage = sid, 0
        while root in before and stage < 3:
            root = before[root]
            stage += 1
        info["root"], info["stage"] = root, stage
    # (Many evolutions weigh as their first form in the data : each stage at least 2.5 times the one before)
    for sid in sorted(data, key=lambda s: data[s]["stage"]):
        if sid in before:
            data[sid]["weight"] = max(data[sid]["weight"], 2.5 * data[before[sid]]["weight"])
    return data


def colour(p, kind, s):
    """A type colours the voice (s : 1 its first type, 0.5 its second)."""
    if kind == "water":
        p["bubbles"] += 10 * s
        p["gurgle"] = max(p["gurgle"], 0.35 * s)
        p["vowels_bias"] = "ou"
    elif kind == "electric":
        p["chop"] = (70.0, 0.55 * s)
        p["crackle"] += 0.5 * s
        p["duty"] = 0.25
    elif kind == "ghost":
        p["breath"] += 0.6 * s
        p["vibrato"] = (3.0, 0.05 * s)
        p["room"] += 0.45 * s
        p["attack"] = 0.12
    elif kind == "fire":
        p["breath"] += 0.25 * s
        p["crackle"] += 0.35 * s
        p["roar"] += 0.4 * s
    elif kind == "grass":
        p["breath"] += 0.2 * s
        p["soft"] = True
        p["rustle"] += 0.4 * s
    elif kind == "ice":
        p["bells"] += 0.35 * s
        p["vibrato"] = (9.0, 0.012)
    elif kind == "mind":
        p["ring"] += 0.45 * s
        p["vibrato"] = (6.5, 0.025)
        p["room"] += 0.2 * s
    elif kind == "rock":
        p["growl"] += 0.5 * s
        p["jitter"] += 0.015 * s
        p["gravel"] += 0.4 * s
    elif kind == "ground":
        p["growl"] += 0.4 * s
        p["pitch"] *= 2 ** (-2 * s / 12)
        p["gravel"] += 0.25 * s
    elif kind == "poison":
        p["nasal"] += 0.6 * s
        p["gurgle"] = max(p["gurgle"], 0.3 * s)
    elif kind == "bug":
        p["chop"] = (rng_free_insect(p), 0.75 * s)
        p["formants"] *= 1.0 + 0.3 * s
    elif kind == "flying":
        p["whistle"] += 0.5 * s
        p["range"] *= 1.0 + 0.5 * s
    elif kind == "fight":
        p["attack"] = 0.004
        p["growl"] += 0.2 * s
        p["vowels_bias"] = "a"
        p["range"] *= 0.8
    elif kind == "dragon":
        p["growl"] += 0.7 * s
        p["sub"] += 0.4 * s
        p["room"] += 0.2 * s


def rng_free_insect(p):
    return 28.0 + 12.0 * p["line_u"]


def syllable(seconds, f0, points, vowels, p, rng):
    """A syllable of the voice : a buzz along the contour (semitones at 0, 1/2, 1), through the formants of the vowels."""
    n = count(seconds)
    src = []
    phase = 0.0
    wobble = 0.0
    vib_rate, vib_depth = p["vibrato"]
    attack, release = p["attack"], min(0.06, seconds * 0.3)
    for i in range(n):
        u = i / n
        t = i / RATE
        semis = points[0] + (points[1] - points[0]) * (u / 0.5) if u < 0.5 else points[1] + (points[2] - points[1]) * ((u - 0.5) / 0.5)
        wobble = 0.998 * wobble + 0.15 * p["jitter"] * rng.uniform(-1.0, 1.0)
        f = f0 * 2 ** (semis / 12.0) * (1.0 + vib_depth * min(1.0, t / 0.1) * math.sin(TAU * vib_rate * t)) * (1.0 + wobble)
        phase += f / RATE
        frac = phase % 1.0
        s = (1.0 if frac < p["duty"] else -1.0) * 0.5 if p["duty"] < 0.5 else 2.0 * frac - 1.0
        if p["growl"]:
            s *= 1.0 + min(0.9, p["growl"]) * math.sin(math.pi * phase)
        s += p["whistle"] * math.sin(TAU * phase)
        s += p["sub"] * math.sin(math.pi * phase)
        level = min(1.0, t / attack) * min(1.0, (seconds - t) / release) * (0.75 + 0.25 * math.sin(math.pi * u))
        src.append(level * s)
    if p["soft"]:
        src = lowpass(src, 1800)
    air = lowpass(noise(seconds, rng), 5000)
    env = [min(1.0, (i / RATE) / attack) * min(1.0, (seconds - i / RATE) / release) for i in range(n)]
    src = [s * (1.0 - min(0.85, p["breath"])) + p["breath"] * 1.2 * a * e for s, a, e in zip(src, air, env)]
    a0, a1 = VOWELS[vowels[0]], VOWELS[vowels[1]]
    k = p["formants"]
    out = [0.0] * n
    for j, (gain, q) in enumerate(((1.0, 4.0), (0.7, 6.0), (0.35, 8.0))):
        band = bandpass(src, a0[j] * k, a1[j] * k, q=q)
        for i in range(n):
            out[i] += gain * band[i]
    if p["nasal"]:
        band = bandpass(src, 1300 * k, q=10.0)
        for i in range(n):
            out[i] += p["nasal"] * band[i]
    low = lowpass(src, min(3000.0, f0 * 3))
    for i in range(n):
        out[i] += 0.15 * low[i]
    return out


def cry(sid, info):
    line = random.Random(5000 + info["root"])
    rng = random.Random(1000 + sid)
    stage = info["stage"]
    size = min(1.0, max(0.0, (math.log10(max(0.1, info["weight"])) + 1.0) / 3.7))
    p = {"pitch": 1100 * (85 / 1100) ** size * 2 ** (line.uniform(-0.35, 0.35)) * 2 ** rng.uniform(-0.06, 0.06),
         "formants": (1.45 - 0.75 * size) * 2 ** line.uniform(-0.15, 0.15), "breath": 0.08 + 0.1 * line.random(),
         "growl": 0.12 * stage + 0.25 * max(0.0, size - 0.6), "jitter": 0.002 + 0.004 * size, "vibrato": (5.0 + 3 * line.random(), 0.012),
         "attack": 0.02, "duty": 0.5, "whistle": 0.0, "sub": 0.0, "soft": False, "nasal": 0.0, "range": 1.0, "chop": None,
         "gurgle": 0.0, "bubbles": 0.0, "crackle": 0.0, "roar": 0.0, "rustle": 0.0, "bells": 0.0, "ring": 0.0, "gravel": 0.0,
         "room": 0.12, "vowels_bias": None, "line_u": line.random()}
    for kind, s in zip(info["types"], (1.0, 0.5)):
        if kind != "none":
            colour(p, kind, s)
    seconds = min(1.2, max(0.5, 0.45 + 0.55 * size + 0.08 * stage + line.uniform(-0.03, 0.12)))
    # The contour of the line : its syllables, their share of the length, their pitches, their vowels
    count_ = line.choice((1, 1, 2, 2, 2, 3))
    shares = [line.uniform(0.6, 1.0) for _ in range(count_)]
    shares[-1] *= 1.4
    gap = 0.06 if count_ > 1 else 0.0
    names = list(VOWELS)
    if p["vowels_bias"] == "ou":
        names = ["o", "u", "o", "a"]
    elif p["vowels_bias"] == "a":
        names = ["a", "a", "ae", "o"]
    sylls = []
    for k in range(count_):
        start = line.uniform(-4, 3)
        top = start + line.uniform(0, 7)
        end = top - line.uniform(2, 10) - (2.0 * stage if k == count_ - 1 else 0.0)
        points = [x * p["range"] + rng.uniform(-1.2, 1.2) for x in (start, top, end)]
        vowels = (line.choice(names), line.choice(names))
        if rng.random() < 0.3:
            vowels = (vowels[0], rng.choice(names))
        sylls.append((points, vowels))
    total_share = sum(shares)
    body = seconds - gap * (count_ - 1) - 0.08 * p["room"] * 2
    out = []
    at = 0.0
    for share, (points, vowels) in zip(shares, sylls):
        length = max(0.08, body * share / total_share)
        add(out, syllable(length, p["pitch"], points, vowels, p, rng), at, 1.0)
        at += length + gap
    n = len(out)
    # The colours
    if p["chop"]:
        rate, depth = p["chop"]
        out = gate(out, rate, depth=min(0.9, depth), duty=0.55)
    if p["gurgle"]:
        wob = lowpass(noise(n / RATE, rng), 18)
        top = max(abs(w) for w in wob) or 1.0
        out = [o * (1.0 - p["gurgle"] + p["gurgle"] * abs(w) / top) for o, w in zip(out, wob)]
    if p["ring"]:
        out = [o * (1.0 - p["ring"] + p["ring"] * math.sin(TAU * p["pitch"] * 0.75 * i / RATE)) for i, o in enumerate(out)]
    rms = math.sqrt(sum(o * o for o in out) / max(1, n)) or 1e-6
    out = [o / rms * 0.2 for o in out]
    seconds_ = n / RATE
    if p["bubbles"]:
        for _ in range(int(p["bubbles"])):
            add(out, bubble(rng.uniform(400, 1400), 0.05), rng.uniform(0, seconds_ * 0.9), 0.12)
    if p["crackle"]:
        add(out, crackle(seconds_, rng, 60, path=lambda u: math.sin(math.pi * u)), 0, 0.25 * p["crackle"])
    if p["roar"]:
        add(out, wind(seconds_, rng, 500, 1500, q=0.7), 0, 0.3 * p["roar"])
    if p["rustle"]:
        add(out, grains(seconds_, rng, 400, 3500, q=0.8, decay=1200, path=rise_fall(0.5, 1.0)), 0, 0.3 * p["rustle"])
    if p["gravel"]:
        add(out, grains(seconds_, rng, 150, 900, q=0.9, decay=500, path=lambda u: 1.0 - u), 0, 0.25 * p["gravel"])
    if p["bells"]:
        for k in range(3):
            add(out, bell(min(6000, p["pitch"] * (4 + 2 * k)), 0.4, decay=6.0), 0.02 + 0.1 * k, 0.12 * p["bells"])
    out = roomy(out, p["room"], size=0.7 + 0.5 * size, tail=0.3)
    return trim(out, min(1.2, seconds + 0.15))


# --- The work ----------------------------------------------------------------------------------------------------------------------

def seed(name):
    return sum((k + 1) * ord(c) for k, c in enumerate(name))


def encode(path, channels, quality):
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as temp:
        name = temp.name
    try:
        write(name, channels)
        subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", name, "-c:a", "libvorbis", "-q:a", str(quality),
                        "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact", path], check=True)
    finally:
        os.remove(name)


def join(channels):
    """How well a loop joins : the largest jump from its last sample to its first, the levels (dB) of its last and first 20 ms."""
    w = count(0.02)
    jump = max(abs(c[-1] - c[0]) for c in channels)
    step_ = max(abs(c[i + 1] - c[i]) for c in channels for i in range(len(c) - 1))
    def db(parts):
        return 20 * math.log10(math.sqrt(sum(s * s for p in parts for s in p) / sum(len(p) for p in parts)) + 1e-12)
    return f"joins : jump {jump:.4f} (largest step inside {step_:.4f}), end {db([c[-w:] for c in channels]):.1f} dB, " \
           f"start {db([c[:w] for c in channels]):.1f} dB"


def job(task):
    kind, name, out = task
    began = time.time()
    if kind == "sound":
        channels = loud([SOUNDS[name](random.Random(seed(name)))], LOUDNESS[name])
        path = os.path.join(out, name + ".wav")
        write(path, channels)
        extra = ""
    elif kind == "ambient":
        channels = loud(AMBIENTS[name](random.Random(seed("ambient_" + name))), AMBIENT_DB)
        path = os.path.join(out, "Ambient", name + ".ogg")
        encode(path, channels, 1)
        extra = "  " + join(channels)
    else:
        info = SPECIES[int(name)]
        channels = loud([cry(int(name), info)], CRY_DB)
        # (A pack's species : into its pack, unless a folder was given to listen first)
        path = os.path.join(info["sounds"] if info["sounds"] and not OUT_GIVEN else out, "Cries", name + ".ogg")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        encode(path, channels, 1)
        extra = f"  {info['name']} ({'/'.join(t for t in info['types'] if t != 'none')}, {info['weight']:.1f} kg, stage {info['stage']})"
    peak = 20 * math.log10(max(abs(s) for c in channels for s in c) + 1e-12)
    return (f"{os.path.relpath(path, out)}  {len(channels[0]) / RATE:.2f} s  {level(channels):.1f} dB  peak {peak:.1f} dB"
            f"  ({time.time() - began:.1f} s){extra}")


SPECIES = species()
OUT_GIVEN = False


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only", default="", help="these only (file names without extension, by commas)")
    parser.add_argument("--cries", action="store_true", help="the cries")
    parser.add_argument("--ambient", action="store_true", help="the ambiences")
    parser.add_argument("--out", default="", help="into this folder (default : Sounds/ of the repository)")
    args = parser.parse_args()
    out = args.out or os.path.join(ROOT, "Sounds")
    global OUT_GIVEN
    OUT_GIVEN = bool(args.out)
    for sub in ("", "Ambient", "Cries"):
        os.makedirs(os.path.join(out, sub), exist_ok=True)
    only = {n.rsplit(".", 1)[0] for n in args.only.split(",") if n}
    every = not (args.cries or args.ambient)
    tasks = []
    # The longest first : the ambiences, the cries, the one-shots
    if args.ambient or every:
        tasks += [("ambient", name, out) for name in AMBIENTS if not only or name in only]
    if args.cries or every:
        tasks += [("cry", str(sid), out) for sid in sorted(SPECIES, key=lambda s: -SPECIES[s]["weight"]) if not only or str(sid) in only]
    if every:
        tasks += [("sound", name, out) for name in SOUNDS if not only or name in only]
    began = time.time()
    with Pool(8) as pool:
        for line in pool.imap_unordered(job, tasks):
            print(line, flush=True)
    print(f"{len(tasks)} files in {time.time() - began:.0f} s")


if __name__ == "__main__":
    sys.exit(main())
