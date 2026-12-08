#!/usr/bin/env python3
"""The sounds and the music of the clash, of the bond, of the map, made here (no sample : nothing to credit).

The look of the game is ink and watercolour (SCRIPTING.md "The sketchbook") : its sounds are plucked strings (a koto, Karplus-Strong),
a breathy flute (a shakuhachi), drums (the big taiko, the small shime), wooden clappers (hyoshigi), bells, the wind of a brush stroke
(filtered noise), in the scale miyako-bushi (D Eb G A Bb). They replace the sounds of the chromis SDK demo (the clash, the capture item,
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
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from synth import *  # noqa: E402,F403 (the instruments)

# The mean level (dB) of each sound, as the sound it replaces
LOUDNESS = {
    "clash_attack.ogg": -12.8, "clash_ball_caught.wav": -21.9, "clash_ball_drop.wav": -20.7, "clash_ball_in.wav": -15.8,
    "clash_ball_open.wav": -17.7, "clash_ball_shake.wav": -15.2, "clash_ball_throw.wav": -21.2, "clash_cursor.wav": -27.5,
    "clash_hit.wav": -14.9, "clash_impact.ogg": -7.1, "clash_ko.ogg": -8.9, "clash_land.wav": -21.2, "clash_round.wav": -23.3,
    "clash_select.wav": -27.5, "clash_shatter.wav": -18.0, "clash_shine.ogg": -14.7, "clash_swoosh.wav": -23.1,
    "clash_versus.ogg": -22.1, "clash_woosh.ogg": -37.8, "map_bump.wav": -21.2, "map_jump.wav": -19.3, "map_land.wav": -21.2,
    "map_run_step2.wav": -37.3, "map_run_step.wav": -28.7, "battle_encounter.wav": -23.3, "bond_charge.ogg": -14.5,
    "bond_perfect.ogg": -14.7, "bond_release.ogg": -14.1, "bond_start.ogg": -19.9, "clash.ogg": -16.3,
    # (The capture of the brush, as loud as the ball of the Kanto pack it replaces)
    "capture_caught.wav": -21.9, "capture_drop.wav": -20.7, "capture_in.wav": -15.8, "capture_open.wav": -17.7,
    "capture_shake.wav": -15.2, "capture_throw.wav": -21.2,
}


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
    """The capture item takes it in : a tone falling, trembling, a shimmer."""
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


# --- The capture of the brush (the base : Data/Capture/style.ini, an ink ring painted on the creature) ---------------------------------


def ink_throw(rng):
    """The brush sweeps : a stroke of the hairs on the paper, swelling then lifted."""
    stroke = wind(0.55, rng, 300, 1400, q=1.2, swell=lambda u: math.sin(math.pi * u) ** 0.7)
    hairs = envelope(bandpass(noise(0.55, rng), 2500, 6000), 4.0, attack=0.08)
    return trim([s + 0.25 * h for s, h in zip(stroke, hairs)], 0.55)


def ink_in(rng):
    """The creature drawn into the ring : a soft tone falling, the ink soaking in."""
    seconds = 0.7
    out = []
    phase = 0.0
    for i in range(count(seconds)):
        t = i / RATE
        f = 700 * (160 / 700) ** (t / seconds)
        phase += TAU * f / RATE
        out.append(math.sin(phase) * min(1.0, t / 0.03) * math.exp(-t * 3.0))
    soak = envelope(lowpass(noise(seconds, rng), 1800), 3.5, attack=0.05)
    return [o + 0.35 * s for o, s in zip(out, soak)]


def ink_drop(rng):
    """The ring settles on the ground : a wet dab, then a smaller one."""
    out = []
    for at, level in ((0.0, 1.0), (0.22, 0.45)):
        add(out, glide(420, 180, 0.12, 30.0, shape=0.3), at, level)
        add(out, envelope(lowpass(noise(0.08, rng), 900), 45.0), at, 0.5 * level)
    return trim(out, 0.45)


def ink_shake(rng):
    """The ring trembles : the paper rustles."""
    return trim(envelope(bandpass(noise(0.12, rng), 1800, 5200), 30.0, attack=0.01), 0.12)


def ink_caught(rng):
    """Caught : a seal stamped on the paper, a low bell."""
    out = wood(260, 0.08, rng, decay=55.0)
    add(out, bell(midi(79), 0.3, decay=8.0), 0.03, 0.35)
    return trim(out, 0.3)


def ink_open(rng):
    """It breaks free : the ink splashes away."""
    splash = envelope(lowpass(noise(0.35, rng), 2600), 18.0)
    drop = glide(500, 140, 0.3, 12.0, shape=0.1)
    return trim([0.7 * s + 0.5 * d for s, d in zip(splash, drop)], 0.35)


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
    "capture_throw.wav": ink_throw,
    "capture_in.wav": ink_in,
    "capture_drop.wav": ink_drop,
    "capture_shake.wav": ink_shake,
    "capture_caught.wav": ink_caught,
    "capture_open.wav": ink_open,
}

# The sounds of the Kanto pack's ball (its capture style : thrown), written into the pack (packs/kanto/Sounds) when it is there : its file,
# the name of its dice (the one it had in the base : the same sound again) and its making
KANTO = {
    "capture_throw.wav": ("clash_ball_throw.wav", ball_throw),
    "capture_in.wav": ("clash_ball_in.wav", ball_in),
    "capture_drop.wav": ("clash_ball_drop.wav", ball_drop),
    "capture_shake.wav": ("clash_ball_shake.wav", ball_shake),
    "capture_caught.wav": ("clash_ball_caught.wav", ball_caught),
    "capture_open.wav": ("clash_ball_open.wav", ball_open),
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
        pack = os.path.join(root, "packs", "kanto", "Sounds") if not args.out else os.path.join(args.out, "kanto")
        for name, (dice, make) in KANTO.items() if os.path.isdir(os.path.dirname(pack)) else ():
            if only and name not in only:
                continue
            os.makedirs(pack, exist_ok=True)
            channels = loud([make(random.Random(seed(dice)))], LOUDNESS[dice])
            write(os.path.join(pack, name), channels)
            print(f"kanto {name}  {len(channels[0]) / RATE:.2f} s  {level(channels):.1f} dB", flush=True)
    if args.music or not only:
        left, right = clash_music(random.Random(seed("clash.ogg")))
        channels = loud([left, right], LOUDNESS["clash.ogg"])
        write(os.path.join(music, "clash.ogg"), channels)
        print(f"clash.ogg  {len(left) / RATE:.1f} s  {level(channels):.1f} dB", flush=True)


if __name__ == "__main__":
    sys.exit(main())
