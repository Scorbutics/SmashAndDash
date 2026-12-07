#!/usr/bin/env python3
"""The sounds and the music of the clash, of the bond, of the map, made here (no sample : nothing to credit).

The look of the game is ink and watercolour (SCRIPTING.md "The sketchbook") : its sounds are plucked strings (a koto, Karplus-Strong),
a breathy flute (a shakuhachi), drums (the big taiko, the small shime), wooden clappers (hyoshigi), bells, the wind of a brush stroke
(filtered noise), in the scale miyako-bushi (D Eb G A Bb). They replace the sounds of the Pokémon SDK demo (the clash, the pokeball,
the bond, the steps of the run, the bump, the jump) under the same names : the game does not change. Each is as loud as the sound it
replaces (LOUDNESS : its mean level, dB, as ffmpeg's volumedetect measures it), its peak at -1 dB at most.

The music of the clash (Music/clash.ogg) : a loop of 38 bars at 150 beats a minute (about a minute), its reverberation carried over
its start (no gap when it loops).

Pure Python (no numpy), seeded : the same files each time. ffmpeg encodes the .ogg.

Usage : audio.py [--only NAME,...] [--music] [--out DIR]   (default : every sound and the music, into the repository)
About 1 min (the music 40 s).
"""
import argparse
import math
import os
import random
import struct
import subprocess
import sys
import tempfile
import wave
from array import array

RATE = 32000
TAU = 2.0 * math.pi

# The mean level (dB) of each sound, as the sound it replaces
LOUDNESS = {
    "clash_attack.ogg": -12.8, "clash_ball_caught.wav": -21.9, "clash_ball_drop.wav": -20.7, "clash_ball_in.wav": -15.8,
    "clash_ball_open.wav": -17.7, "clash_ball_shake.wav": -15.2, "clash_ball_throw.wav": -21.2, "clash_cursor.wav": -27.5,
    "clash_hit.wav": -14.9, "clash_impact.ogg": -7.1, "clash_ko.ogg": -8.9, "clash_land.wav": -21.2, "clash_round.wav": -23.3,
    "clash_select.wav": -27.5, "clash_shatter.wav": -18.0, "clash_shine.ogg": -14.7, "clash_swoosh.wav": -23.1,
    "clash_versus.ogg": -22.1, "clash_woosh.ogg": -37.8, "map_bump.wav": -21.2, "map_jump.wav": -19.3, "map_land.wav": -21.2,
    "map_run_step2.wav": -37.3, "map_run_step.wav": -28.7, "battle_encounter.wav": -23.3, "bond_charge.ogg": -14.5,
    "bond_perfect.ogg": -14.7, "bond_release.ogg": -14.1, "bond_start.ogg": -19.9, "clash.ogg": -16.3,
}
PEAK = 10 ** (-1.0 / 20)


# --- The pieces --------------------------------------------------------------------------------------------------------------------

def count(seconds):
    return max(1, int(seconds * RATE))


def midi(note):
    return 440.0 * 2 ** ((note - 69) / 12.0)


def add(into, sound, at=0.0, gain=1.0):
    """Adds "sound" into "into" from "at" seconds, "into" made longer when needed."""
    start = int(at * RATE)
    end = start + len(sound)
    if end > len(into):
        into.extend([0.0] * (end - len(into)))
    for i, s in enumerate(sound):
        into[start + i] += s * gain


def glide(f0, f1, seconds, decay, attack=0.002, shape=None):
    """A sine from f0 to f1 Hz (exponential, over "shape" seconds : the whole else), its level falling by exp(-t * decay)."""
    out = []
    phase = 0.0
    total = count(seconds)
    over = (shape or seconds) * RATE
    for i in range(total):
        t = i / RATE
        f = f0 * (f1 / f0) ** min(1.0, i / over)
        phase += TAU * f / RATE
        out.append(math.sin(phase) * min(1.0, t / attack) * math.exp(-t * decay))
    return out


def noise(seconds, rng):
    return [rng.uniform(-1.0, 1.0) for _ in range(count(seconds))]


def envelope(sound, decay=0.0, attack=0.001, hold=0.0):
    out = []
    for i, s in enumerate(sound):
        t = i / RATE
        level = min(1.0, t / attack) if attack > 0 else 1.0
        if t > hold:
            level *= math.exp(-(t - hold) * decay)
        out.append(s * level)
    return out


def lowpass(sound, cutoff):
    a = 1.0 - math.exp(-TAU * cutoff / RATE)
    y = 0.0
    out = []
    for s in sound:
        y += a * (s - y)
        out.append(y)
    return out


def highpass(sound, cutoff):
    low = lowpass(sound, cutoff)
    return [s - l for s, l in zip(sound, low)]


def bandpass(sound, f0, f1=None, q=2.0, path=None):
    """A band of "sound" around f0 Hz, moving to f1 (exponentially) ; "path" (t in 0..1 -> 0..1) bends the way it moves."""
    f1 = f1 or f0
    out = [0.0] * len(sound)
    x1 = x2 = y1 = y2 = 0.0
    b0 = b2 = a1 = a2 = 0.0
    total = max(1, len(sound) - 1)
    for i, x in enumerate(sound):
        if i % 32 == 0:
            u = i / total
            if path:
                u = path(u)
            f = min(RATE * 0.45, f0 * (f1 / f0) ** u)
            w = TAU * f / RATE
            alpha = math.sin(w) / (2.0 * q)
            a0 = 1.0 + alpha
            b0 = alpha / a0
            b2 = -alpha / a0
            a1 = -2.0 * math.cos(w) / a0
            a2 = (1.0 - alpha) / a0
        y = b0 * x + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1 = x1, x
        y2, y1 = y1, y
        out[i] = y
    return out


def pluck(freq, seconds, rng, bright=0.6, sustain=1.2, pick=0.3):
    """A plucked string (Karplus-Strong, tuned by an allpass) : "sustain" seconds to fall by 60 dB, "bright" the noise it starts from."""
    period = RATE / freq - 0.5
    n = int(period)
    frac = period - n
    if frac < 0.1:
        n -= 1
        frac += 1.0
    c = (1.0 - frac) / (1.0 + frac)
    loss = 10 ** (-3.0 / (sustain * freq))
    buf = [rng.uniform(-1.0, 1.0) for _ in range(n)]
    for i in range(1, n):
        buf[i] = bright * buf[i] + (1.0 - bright) * buf[i - 1]
    mean = sum(buf) / n
    buf = [b - mean for b in buf]
    out = []
    idx = 0
    prev = 0.0
    apx = apy = 0.0
    for _ in range(count(seconds)):
        s = buf[idx]
        avg = loss * 0.5 * (s + prev)
        prev = s
        y = c * avg + apx - c * apy
        apx = avg
        apy = y
        buf[idx] = y
        out.append(s)
        idx += 1
        if idx == n:
            idx = 0
    # The nail on the string : a click at its start
    for i in range(min(len(out), count(0.004))):
        out[i] += pick * rng.uniform(-1.0, 1.0) * (1.0 - i / count(0.004))
    fade = count(0.01)
    for i in range(min(fade, len(out))):
        out[-1 - i] *= i / fade
    return out


def flute(freq, seconds, rng, breath=0.12, bend=0.0, vibrato=0.006):
    """A breathy flute (a shakuhachi) : a swell, a vibrato growing, the breath ; "bend" semitones from below at its start."""
    out = []
    phase = 0.0
    air = lowpass(noise(seconds, rng), 2500)
    total = count(seconds)
    release = min(0.08, seconds * 0.3)
    for i in range(total):
        t = i / RATE
        level = min(1.0, t / 0.05) * min(1.0, (seconds - t) / release)
        depth = vibrato * min(1.0, max(0.0, (t - 0.2) / 0.4))
        f = freq * (1.0 + depth * math.sin(TAU * 5.2 * t))
        if bend:
            f *= 2 ** (bend * max(0.0, 1.0 - t / 0.09) / 12.0)
        phase += TAU * f / RATE
        tone = math.sin(phase) + 0.22 * math.sin(2 * phase) + 0.07 * math.sin(3 * phase)
        chiff = math.exp(-t * 30.0) * 0.6
        out.append(level * (tone * 0.8 + air[i] * (breath + chiff)))
    return out


def drum(f0, f1, seconds, rng, decay=8.0, skin=0.3, skin_decay=30.0, skin_cut=1200):
    """A drum : a sine falling from f0 to f1 Hz, the skin hit (filtered noise)."""
    body = glide(f0, f1, seconds, decay, attack=0.001, shape=0.12)
    hit = envelope(lowpass(noise(seconds, rng), skin_cut), skin_decay)
    return [b + skin * h for b, h in zip(body, hit)]


def wood(freq, seconds, rng, decay=45.0):
    """A wooden knock (hyoshigi, the pokeball on the ground) : two partials, a click."""
    tone = glide(freq, freq, seconds, decay)
    over = glide(freq * 2.43, freq * 2.43, seconds, decay * 1.6)
    click = envelope(bandpass(noise(seconds, rng), freq * 3.0, q=1.5), 250.0)
    return [a + 0.5 * b + 0.8 * c for a, b, c in zip(tone, over, click)]


def bell(freq, seconds, decay=3.0):
    """A bell (inharmonic partials, the higher ones shorter)."""
    out = [0.0] * count(seconds)
    for ratio, level, speed in ((1.0, 1.0, 1.0), (2.76, 0.5, 1.7), (5.4, 0.25, 2.6), (8.93, 0.12, 4.0)):
        f = freq * ratio
        if f > RATE * 0.45:
            continue
        w = TAU * f / RATE
        for i in range(len(out)):
            t = i / RATE
            out[i] += level * math.sin(w * i) * math.exp(-t * decay * speed) * min(1.0, t / 0.002)
    return out


def gong(freq, seconds):
    out = [0.0] * count(seconds)
    for ratio, level, speed in ((1.0, 1.0, 0.9), (1.007, 0.8, 0.9), (2.01, 0.4, 1.4), (2.93, 0.3, 2.0), (4.1, 0.15, 3.0)):
        w = TAU * freq * ratio / RATE
        for i in range(len(out)):
            t = i / RATE
            out[i] += level * math.sin(w * i) * math.exp(-t * speed) * min(1.0, t / 0.01)
    return out


def wind(seconds, rng, f0, f1, q=1.4, path=None, swell=None):
    """The wind of a brush stroke : noise in a band moving from f0 to f1, its level a swell (t in 0..1 -> level)."""
    band = bandpass(noise(seconds, rng), f0, f1, q, path)
    total = max(1, len(band) - 1)
    swell = swell or (lambda u: math.sin(math.pi * u) ** 2)
    return [b * swell(i / total) for i, b in enumerate(band)]


def reverb(sound, size=1.0, feedback=0.82, damp=0.35, spread=0, tail=1.5):
    """A room (four combs and two allpasses, after Schroeder and Freeverb) : the wet sound only, "tail" seconds longer."""
    scale = RATE / 44100.0 * size
    combs = [int((d + spread) * scale) for d in (1116, 1188, 1277, 1356)]
    passes = [int((d + spread) * RATE / 44100.0) for d in (556, 441)]
    source = list(sound) + [0.0] * count(tail)
    wet = [0.0] * len(source)
    for delay in combs:
        buf = [0.0] * delay
        idx = 0
        store = 0.0
        for i, x in enumerate(source):
            y = buf[idx]
            store = y * (1.0 - damp) + store * damp
            buf[idx] = x + store * feedback
            idx += 1
            if idx == delay:
                idx = 0
            wet[i] += y
    for delay in passes:
        buf = [0.0] * delay
        idx = 0
        for i, x in enumerate(wet):
            b = buf[idx]
            buf[idx] = x + b * 0.5
            wet[i] = b - x
            idx += 1
            if idx == delay:
                idx = 0
    return [w * 0.25 for w in wet]


def roomy(sound, wet=0.3, size=1.0, tail=1.5):
    room = reverb(sound, size=size, tail=tail)
    out = list(sound) + [0.0] * (len(room) - len(sound))
    return [o + wet * r for o, r in zip(out, room)]


def trim(sound, seconds):
    out = sound[:count(seconds)]
    fade = count(0.02)
    for i in range(min(fade, len(out))):
        out[-1 - i] *= i / fade
    return out


# --- The sounds --------------------------------------------------------------------------------------------------------------------

# The scale (miyako-bushi on D : D Eb G A Bb), up from D4
def scale(degree, base=62):
    steps = (0, 1, 5, 7, 8)
    return base + 12 * (degree // 5) + steps[degree % 5]


def run_step(rng, other):
    """A step of the run on the ground : a soft scuff of dirt, a little thump."""
    dirt = envelope(lowpass(noise(0.06, rng), 1400 if other else 1800), 80.0, attack=0.002)
    thump = glide(95 if other else 110, 70, 0.06, 55.0)
    return [d + 0.5 * t for d, t in zip(dirt, thump)]


def bump(rng):
    body = glide(140, 70, 0.2, 24.0)
    dull = envelope(lowpass(noise(0.2, rng), 400), 40.0)
    return [b + 0.4 * d for b, d in zip(body, dull)]


def jump(rng):
    spring = glide(280, 620, 0.24, 12.0, attack=0.006)
    air = wind(0.24, rng, 800, 2400)
    return [0.6 * s + 0.5 * a for s, a in zip(spring, air)]


def land(rng, heavy=1.0):
    dirt = envelope(lowpass(noise(0.14, rng), 900), 35.0)
    body = glide(90, 60, 0.14, 30.0)
    return [d * heavy + b for d, b in zip(dirt, body)]


def encounter(rng):
    out = drum(110, 55, 0.45, rng, decay=9.0, skin=0.4)
    for k, note in enumerate((62, 67, 69, 74, 75, 79, 81, 86)):
        add(out, pluck(midi(note), 0.3, rng, sustain=0.5), 0.025 * k, 0.45)
    return trim(roomy(out, 0.25, size=0.7, tail=0.3), 0.6)


def bond_start(rng):
    out = []
    for k, note in enumerate((86, 93, 98)):
        add(out, bell(midi(note), 0.5, decay=6.0), 0.08 * k, 0.5)
    return trim(roomy(out, 0.35, tail=0.3), 0.6)


def bond_charge(rng):
    """The bond gathers : a rising tone that trembles faster and faster, the wind rising with it."""
    seconds = 1.3
    out = []
    phase = 0.0
    trem = 0.0
    for i in range(count(seconds)):
        t = i / RATE
        u = t / seconds
        f = 200 * (900 / 200) ** u
        phase += TAU * f / RATE
        trem += TAU * (8 + 26 * u) / RATE
        level = (0.15 + 0.85 * u) * min(1.0, (seconds - t) / 0.05)
        out.append(level * math.sin(phase) * (0.65 + 0.35 * math.sin(trem)))
    air = wind(seconds, rng, 400, 4000, swell=lambda u: u * u * min(1.0, (1.0 - u) / 0.04))
    return [0.6 * o + 0.6 * a for o, a in zip(out, air)]


def bond_perfect(rng):
    out = []
    for note in (86, 93, 98):
        add(out, bell(midi(note), 0.7, decay=3.0), 0.0, 0.4)
    for k, degree in enumerate((10, 12, 13, 14, 15)):
        add(out, pluck(midi(scale(degree)), 0.25, rng, sustain=0.3), 0.04 + 0.035 * k, 0.3)
    return trim(roomy(out, 0.3, tail=0.4), 0.75)


def bond_release(rng):
    boom = glide(80, 40, 1.0, 4.0, shape=0.4)
    burst = envelope(bandpass(noise(1.0, rng), 6000, 500, q=0.7), 5.0)
    out = [b + 0.6 * n for b, n in zip(boom, burst)]
    add(out, bell(midi(74), 1.0, decay=2.5), 0.02, 0.35)
    return trim(roomy(out, 0.3, tail=0.3), 1.0)


def impact(rng):
    out = drum(90, 48, 2.2, rng, decay=3.0, skin=0.5, skin_decay=18.0, skin_cut=2500)
    crack = envelope(bandpass(noise(2.2, rng), 1200, q=0.8), 18.0)
    tail = envelope(lowpass(noise(2.2, rng), 600), 2.2)
    out = [o + 0.6 * c + 0.25 * t for o, c, t in zip(out, crack, tail)]
    return trim(roomy(out, 0.45, size=1.2, tail=0.5), 2.2)


def woosh(rng):
    """A long stroke of the brush : the wind going up then down."""
    return wind(2.0, rng, 300, 3000, q=1.2, path=lambda u: math.sin(math.pi * u))


def shatter(rng):
    """The ink cracks into drops : many small pings, a hiss."""
    out = envelope(highpass(noise(0.7, rng), 3000), 10.0)
    out = [0.4 * o for o in out]
    for _ in range(40):
        f = rng.uniform(2000, 7000)
        at = rng.uniform(0.0, 0.25) ** 1.5 * 2.0
        add(out, glide(f, f * 0.98, 0.12, 40.0), min(at, 0.5), rng.uniform(0.1, 0.3))
    return trim(out, 0.7)


def versus(rng):
    out = drum(100, 50, 1.2, rng, decay=4.0, skin=0.5)
    add(out, drum(100, 50, 1.2, rng, decay=4.0, skin=0.5), 0.22, 0.9)
    for k, note in enumerate((50, 57, 62, 63, 69)):
        add(out, pluck(midi(note), 2.0, rng, sustain=1.8, bright=0.7), 0.5 + 0.02 * k, 0.45)
    add(out, bell(midi(74), 2.0, decay=1.5), 0.5, 0.3)
    return trim(roomy(out, 0.35, size=1.1, tail=0.6), 2.6)


def swoosh(rng):
    return wind(0.43, rng, 2500, 600, q=1.3, swell=lambda u: min(1.0, u / 0.2) * (1.0 - u) ** 1.5)


def round_start(rng):
    """The wooden clappers of the theatre : a round starts."""
    out = wood(1900, 0.2, rng, decay=40.0)
    add(out, wood(1900, 0.2, rng, decay=40.0), 0.18)
    return trim(roomy(out, 0.3, size=0.8, tail=0.2), 0.45)


def shine(rng):
    out = []
    for k in range(6):
        note = scale(rng.choice((12, 13, 14, 15, 16, 17)))
        add(out, bell(midi(note), 0.5, decay=6.0), 0.05 * k, 0.4)
    return trim(roomy(out, 0.35, tail=0.3), 0.75)


def attack(rng):
    slash = wind(0.15, rng, 5000, 1200, q=1.0, swell=lambda u: min(1.0, u / 0.15) * (1.0 - u))
    out = slash + [0.0] * count(0.25)
    ring = [a + 0.6 * b for a, b in zip(glide(1800, 1800, 0.4, 12.0), glide(2650, 2650, 0.4, 16.0))]
    add(out, ring, 0.06, 0.3)
    return trim(out, 0.4)


def hit(rng):
    out = drum(120, 55, 1.5, rng, decay=9.0, skin=0.4)
    crack = envelope(noise(1.5, rng), 30.0)
    tail = envelope(lowpass(noise(1.5, rng), 500), 4.0)
    out = [o + 0.5 * c + 0.2 * t for o, c, t in zip(out, crack, tail)]
    return trim(roomy(out, 0.3, tail=0.3), 1.5)


def ko(rng):
    out = impact(rng)[:count(0.8)]
    out = out + [0.0] * count(3.0)
    for k, note in enumerate((86, 81, 79, 75, 74, 69, 67, 63, 62, 57, 55, 50)):
        add(out, pluck(midi(note), 0.8, rng, sustain=0.9), 0.5 + 0.09 * k, 0.5)
    add(out, gong(110, 2.3), 1.5, 0.5)
    return trim(roomy(out, 0.35, size=1.2, tail=0.3), 3.8)


def cursor(rng):
    out = pluck(midi(81), 0.15, rng, sustain=0.12, pick=0.5)
    return trim(out, 0.15)


def select(rng):
    out = pluck(midi(74), 0.3, rng, sustain=0.25)
    add(out, pluck(midi(81), 0.25, rng, sustain=0.25), 0.06)
    return trim(out, 0.3)


def ball_throw(rng):
    air = wind(0.62, rng, 600, 2000, q=1.6)
    return [a * (0.7 + 0.3 * math.sin(TAU * 14 * i / RATE)) for i, a in enumerate(air)]


def ball_in(rng):
    """The pokeball takes it in : a tone falling, trembling, a shimmer."""
    seconds = 0.7
    out = []
    phase = 0.0
    for i in range(count(seconds)):
        t = i / RATE
        f = 1400 * (200 / 1400) ** (t / seconds)
        phase += TAU * f / RATE
        out.append(math.sin(phase) * (0.6 + 0.4 * math.sin(TAU * 22 * t)) * min(1.0, t / 0.01) * math.exp(-t * 2.5))
    sparkle = envelope(highpass(noise(seconds, rng), 5000), 6.0)
    return [o + 0.25 * s for o, s in zip(out, sparkle)]


def ball_drop(rng):
    out = []
    for at, level in ((0.0, 1.0), (0.28, 0.6), (0.48, 0.35), (0.62, 0.2)):
        add(out, wood(700, 0.12, rng, decay=40.0), at, level)
    return trim(out, 0.75)


def ball_shake(rng):
    out = wood(900, 0.06, rng, decay=60.0)
    add(out, wood(1000, 0.06, rng, decay=60.0), 0.04, 0.7)
    return trim(out, 0.11)


def ball_caught(rng):
    out = wood(800, 0.05, rng, decay=70.0)
    add(out, bell(midi(96), 0.25, decay=10.0), 0.03, 0.4)
    return trim(out, 0.25)


def ball_open(rng):
    pop = glide(300, 900, 0.3, 14.0, shape=0.05)
    burst = envelope(noise(0.3, rng), 40.0)
    out = [p + 0.4 * b for p, b in zip(pop, burst)]
    add(out, bell(midi(91), 0.25, decay=10.0), 0.04, 0.3)
    return trim(out, 0.3)


SOUNDS = {
    "map_run_step.wav": lambda rng: run_step(rng, False),
    "map_run_step2.wav": lambda rng: run_step(rng, True),
    "map_bump.wav": bump,
    "map_jump.wav": jump,
    "map_land.wav": lambda rng: land(rng),
    "clash_land.wav": lambda rng: land(rng, 1.4),
    "battle_encounter.wav": encounter,
    "bond_start.ogg": bond_start,
    "bond_charge.ogg": bond_charge,
    "bond_perfect.ogg": bond_perfect,
    "bond_release.ogg": bond_release,
    "clash_impact.ogg": impact,
    "clash_woosh.ogg": woosh,
    "clash_shatter.wav": shatter,
    "clash_versus.ogg": versus,
    "clash_swoosh.wav": swoosh,
    "clash_round.wav": round_start,
    "clash_shine.ogg": shine,
    "clash_attack.ogg": attack,
    "clash_hit.wav": hit,
    "clash_ko.ogg": ko,
    "clash_cursor.wav": cursor,
    "clash_select.wav": select,
    "clash_ball_throw.wav": ball_throw,
    "clash_ball_in.wav": ball_in,
    "clash_ball_drop.wav": ball_drop,
    "clash_ball_shake.wav": ball_shake,
    "clash_ball_caught.wav": ball_caught,
    "clash_ball_open.wav": ball_open,
}


# --- The music of the clash --------------------------------------------------------------------------------------------------------

BPM = 150
BEAT = 60.0 / BPM
BAR = 4 * BEAT

# The root of each bar (a degree of the scale : its MIDI note in the bass) and the koto's pattern on it, eighth notes
ROOTS = {"D": 62, "Bb": 58, "G": 55, "A": 57, "Eb": 63}
PATTERNS = {
    "D": (62, 69, 74, 75, 74, 69, 67, 69),
    "Bb": (58, 67, 70, 75, 70, 67, 63, 67),
    "G": (55, 62, 67, 70, 67, 62, 63, 62),
    "A": (57, 63, 69, 70, 69, 63, 62, 63),
    "Eb": (63, 70, 75, 79, 75, 70, 67, 70),
}
# The flute : (note, beats), None a rest
MELODY_A = [
    (69, 1.5), (74, 0.5), (75, 1), (74, 1),
    (69, 2), (67, 1), (69, 1),
    (70, 1.5), (69, 0.5), (67, 1), (62, 1),
    (69, 3), (None, 1),
    (74, 1.5), (75, 0.5), (79, 1), (75, 1),
    (74, 2), (69, 1), (70, 1),
    (69, 1), (67, 1), (63, 1), (67, 1),
    (62, 3), (None, 1),
]
MELODY_B = [
    (79, 1), (81, 0.5), (79, 0.5), (75, 1), (74, 1),
    (70, 2), (74, 1), (79, 1),
    (82, 1.5), (81, 0.5), (79, 1), (75, 1),
    (74, 3), (None, 1),
    (75, 1), (79, 1), (82, 1), (79, 1),
    (75, 1.5), (74, 0.5), (70, 1), (67, 1),
    (69, 1), (70, 1), (74, 1), (75, 1),
    (81, 4),
]
A_ROOTS = ["D", "D", "Bb", "A", "D", "D", "G", "A"]
B_ROOTS = ["G", "G", "Bb", "Bb", "Eb", "Eb", "A", "A"]


class Mix:
    """The music in the making : left, right, and what is sent to the room."""

    def __init__(self, seconds):
        n = count(seconds)
        self.left = [0.0] * n
        self.right = [0.0] * n
        self.send = [0.0] * n

    def put(self, sound, at, gain=1.0, pan=0.0, room=0.25):
        start = int(at * RATE)
        gl = gain * math.cos((pan + 1.0) * math.pi / 4) * math.sqrt(2) / 1.0
        gr = gain * math.sin((pan + 1.0) * math.pi / 4) * math.sqrt(2) / 1.0
        gs = gain * room
        left, right, send = self.left, self.right, self.send
        end = min(len(left), start + len(sound))
        for i in range(start, end):
            s = sound[i - start]
            left[i] += s * gl
            right[i] += s * gr
            send[i] += s * gs


def clash_music(rng):
    """The music of the clash : an intro of drums, A (the theme), B (higher), a break of clappers, A and B again, fuller."""
    sections = [("intro", ["D", "D"]), ("A", A_ROOTS), ("B", B_ROOTS), ("break", ["D", "D", "Bb", "A"]), ("A2", A_ROOTS),
                ("B2", B_ROOTS)]
    bars = sum(len(roots) for _, roots in sections)
    length = bars * BAR
    mix = Mix(length + 3.0)
    bar = 0
    for name, roots in sections:
        full = name in ("A2", "B2")
        for k, root in enumerate(roots):
            at = bar * BAR
            # The drums : the big taiko on 1 and on the "and" of 3, the small shime on the off beats (sixteenths in B)
            if name == "intro":
                for step in range(8 if k == 0 else 16):
                    level = 0.35 + 0.5 * (step / 16.0 if k == 1 else 0.0)
                    mix.put(drum(180, 140, 0.15, rng, decay=22.0, skin=0.5, skin_cut=3000), at + step * BAR / (8 if k == 0 else 16),
                            0.3 * level + 0.1, pan=0.3, room=0.2)
                mix.put(drum(85, 48, 1.0, rng, decay=4.0, skin=0.4), at, 0.9, room=0.35)
            elif name == "break":
                mix.put(drum(85, 48, 1.0, rng, decay=4.0, skin=0.4), at, 0.7, room=0.4)
                mix.put(wood(1900, 0.15, rng), at + 3 * BEAT, 0.35, pan=-0.4, room=0.4)
                mix.put(wood(1900, 0.15, rng), at + 3.5 * BEAT, 0.3, pan=-0.4, room=0.4)
                if k == 3:
                    for step in range(8):
                        mix.put(drum(85, 50, 0.4, rng, decay=8.0, skin=0.4), at + 2 * BEAT + step * BEAT / 4, 0.3 + 0.08 * step, room=0.3)
            else:
                mix.put(drum(85, 48, 1.0, rng, decay=4.5, skin=0.4), at, 0.85, room=0.3)
                mix.put(drum(85, 48, 0.8, rng, decay=5.0, skin=0.4), at + 2.5 * BEAT, 0.6, room=0.3)
                ticks = 16 if name.startswith("B") else 8
                for step in range(ticks):
                    if ticks == 8 and step % 2 == 0:
                        continue
                    mix.put(drum(190, 150, 0.12, rng, decay=26.0, skin=0.5, skin_cut=3500), at + step * BAR / ticks,
                            0.14 if ticks == 16 else 0.2, pan=0.35, room=0.15)
                if k % 2 == 1:
                    mix.put(wood(1900, 0.15, rng), at + 3 * BEAT, 0.22, pan=-0.4, room=0.35)
            # The bass : the root, low
            if name != "intro" or k == 1:
                low = ROOTS[root] - 24
                for beat, beats in ((0, 1.5), (1.5, 0.5), (2, 2)):
                    mix.put(pluck(midi(low), beats * BEAT + 0.1, rng, bright=0.35, sustain=1.5, pick=0.1), at + beat * BEAT, 0.55,
                            room=0.1)
                    mix.put(glide(midi(low), midi(low), beats * BEAT, 2.0, attack=0.01), at + beat * BEAT, 0.25, room=0.0)
            # The koto : the pattern in eighths ; in the break, chords strummed every two beats
            if name == "break":
                for half in (0, 2):
                    for s, note in enumerate(sorted(set(PATTERNS[root][:4]))):
                        mix.put(pluck(midi(note), 1.4, rng, sustain=1.6, bright=0.7), at + half * BEAT + 0.025 * s, 0.22,
                                pan=0.2 - 0.1 * s, room=0.45)
            elif name != "intro":
                for step, note in enumerate(PATTERNS[root]):
                    accent = 1.0 if step % 2 == 0 else 0.75
                    mix.put(pluck(midi(note), 0.6, rng, sustain=0.9, bright=0.65), at + step * BEAT / 2, 0.2 * accent, pan=0.35,
                            room=0.3)
            else:
                for step in range(16):
                    mix.put(pluck(midi(62 if step % 2 == 0 else 74), 0.2, rng, sustain=0.4), at + step * BAR / 16,
                            0.08 + 0.1 * (k + step / 16.0) / 2, pan=0.35, room=0.3)
            # The pad (a mouth organ, sho) in A2 and B2 : the root, the fifth, the octave, a second
            if full:
                notes = [ROOTS[root] - 12, ROOTS[root] - 5, ROOTS[root], ROOTS[root] + 2]
                for j, note in enumerate(notes):
                    tone = []
                    phase = 0.0
                    f = midi(note) * (1.0 + 0.002 * (j - 1.5))
                    for i in range(count(BAR + 0.15)):
                        t = i / RATE
                        phase += TAU * f / RATE
                        level = min(1.0, t / 0.3) * min(1.0, (BAR + 0.15 - t) / 0.15)
                        tone.append(level * (math.sin(phase) + 0.3 * math.sin(3 * phase) + 0.1 * math.sin(5 * phase)))
                    mix.put(tone, at, 0.04, pan=-0.3 + 0.2 * j, room=0.5)
            bar += 1
        # The flute : the theme over the section
        if name in ("A", "B", "A2", "B2"):
            melody = MELODY_A if name.startswith("A") else MELODY_B
            at = (bar - len(roots)) * BAR
            for note, beats in melody:
                if note is not None:
                    tone = flute(midi(note), beats * BEAT * 0.95, rng, bend=-1.5 if beats >= 2 else 0.0)
                    mix.put(tone, at, 0.32, pan=-0.25, room=0.4)
                    if full:
                        mix.put(flute(midi(note + 12), beats * BEAT * 0.95, rng, breath=0.05), at, 0.1, pan=0.25, room=0.5)
                at += beats * BEAT
    # The room, on each side, then its tail carried over the start : a loop with no gap
    left = reverb(mix.send, size=1.15, spread=0, tail=0.0)
    right = reverb(mix.send, size=1.15, spread=23, tail=0.0)
    n = count(length)
    out_l = [a + b for a, b in zip(mix.left, left)]
    out_r = [a + b for a, b in zip(mix.right, right)]
    for side in (out_l, out_r):
        for i in range(n, len(side)):
            side[i - n] += side[i]
        del side[n:]
    return out_l, out_r


# --- The files ---------------------------------------------------------------------------------------------------------------------

def level(channels):
    total = sum(s * s for c in channels for s in c)
    count_ = sum(len(c) for c in channels)
    return 20 * math.log10(math.sqrt(total / count_) + 1e-12)


def loud(channels, target):
    """At the mean level "target" (dB), a soft knee above -6 dB, its peak at -1 dB at most."""
    knee = 0.5

    def soft(s):
        a = abs(s)
        if a <= knee:
            return s
        return math.copysign(knee + (1.0 - knee) * math.tanh((a - knee) / (1.0 - knee)), s)

    def shaped(gain):
        out = [[soft(s * gain) for s in c] for c in channels]
        peak = max(abs(s) for c in out for s in c)
        return [[s * PEAK / peak for s in c] for c in out] if peak > PEAK else out

    # (The knee and the peak lower it : the gain raised until the level is reached, 12 dB more at most)
    gain = 10 ** ((target - level(channels)) / 20)
    out = shaped(gain)
    for _ in range(6):
        short = target - level(out)
        if short < 0.3 or gain > 4.0 * 10 ** ((target - level(channels)) / 20):
            break
        gain *= 10 ** (short / 20)
        out = shaped(gain)
    return out


def write(path, channels):
    frames = array("h")
    for samples in zip(*channels):
        for s in samples:
            frames.append(int(max(-1.0, min(1.0, s)) * 32767))
    if path.endswith(".wav"):
        with wave.open(path, "wb") as out:
            out.setnchannels(len(channels))
            out.setsampwidth(2)
            out.setframerate(RATE)
            out.writeframes(frames.tobytes())
        return
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as temp:
        name = temp.name
    try:
        write(name, channels)
        subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", name, "-c:a", "libvorbis", "-q:a", "5",
                        "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact", path], check=True)
    finally:
        os.remove(name)


def seed(name):
    return sum((k + 1) * ord(c) for k, c in enumerate(name))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only", default="", help="these sounds only (their file names, by commas)")
    parser.add_argument("--music", action="store_true", help="the music only")
    parser.add_argument("--out", default="", help="into this folder (default : Sounds/ and Music/ of the repository)")
    args = parser.parse_args()
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    sounds = os.path.join(root, "Sounds") if not args.out else args.out
    music = os.path.join(root, "Music") if not args.out else args.out
    os.makedirs(sounds, exist_ok=True)
    only = [n for n in args.only.split(",") if n]
    if not args.music:
        for name, make in SOUNDS.items():
            if only and name not in only:
                continue
            channels = loud([make(random.Random(seed(name)))], LOUDNESS[name])
            write(os.path.join(sounds, name), channels)
            print(f"{name}  {len(channels[0]) / RATE:.2f} s  {level(channels):.1f} dB", flush=True)
    if args.music or not only:
        left, right = clash_music(random.Random(seed("clash.ogg")))
        channels = loud([left, right], LOUDNESS["clash.ogg"])
        write(os.path.join(music, "clash.ogg"), channels)
        print(f"clash.ogg  {len(left) / RATE:.1f} s  {level(channels):.1f} dB", flush=True)


if __name__ == "__main__":
    sys.exit(main())
