#!/usr/bin/env python3
"""The musics and the jingles of the game (Music/*.ogg, Music/Jingles/*.ogg ; which plays where : Data/Music/music.ini), made here
with the instruments of tools/assets/synth.py (nothing sampled).

They take after the author's own pieces, in their harmony, their shapes and their builds, never their melodies : modes with a flat
seventh (G with F, D with C), suspended chords over long pedals in the bass, melodies by steps that turn around a note, repeat it and
leap an octave, little percussion, a layer of bells up high, a quiet start, a full part, a break, the full part again.
- title, tree (the dungeon of the Tree) : after "Forest Heart" (G mixolydian, 70 a minute, a pedal of G, bells falling from up high)
- village (the rooms) : after "Greencity" (C, the flute by steps, plucked chords)
- battle (a wild Pokemon), champion : after "Canopy Party" (D mixolydian at 144 a minute, pedals of D and A, a riff of repeated
  notes and fourths, a lush part on Cmaj7 Bm7 Am7 ; the champion the same in D minor, faster)
- boss, cave (the caves, the ice) : after "Abyss" (D minor, a deep drone, the notes around C, D and C#, the flat sixth)
Each loops (its reverberation carried over its start). The jingles : once.

Usage : music.py [NAME ...] [--out DIR]   (default : all, into Music/ and Music/Jingles/ ; about 3 min)
"""
import argparse
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from synth import *  # noqa: E402,F403 (the instruments)

TABLE = 4096
# The mean level (dB) of the musics (as the music of the clash, Greencity about -19), of the jingles
MUSIC_LEVEL = -17.0
JINGLE_LEVEL = -15.0


# --- Instruments on a table (sustained, fast) -----------------------------------------------------------------------------------

def table(partials):
    out = [0.0] * TABLE
    for harmonic, level in partials:
        w = TAU * harmonic / TABLE
        for i in range(TABLE):
            out[i] += level * math.sin(w * i)
    top = max(abs(v) for v in out)
    return [v / top for v in out] + [out[0] / top]


SHO = table([(1, 1.0), (2, 0.45), (3, 0.3), (4, 0.12), (5, 0.1), (6, 0.05)])
MALLET = table([(1, 1.0), (4, 0.22), (10, 0.04)])
SUB = table([(1, 1.0), (2, 0.15)])


def tone(wave_, freq, seconds, attack=0.01, release=0.1, decay=0.0, vibrato=0.0, detune=0.0):
    """A note read from a table : its attack, its release, a fall (decay per second), a vibrato (depth)."""
    out = []
    step = freq * (2 ** (detune / 1200.0)) * TABLE / RATE
    phase = 0.0
    total = count(seconds)
    rel = max(1, count(release))
    att = max(1, count(attack))
    for i in range(total):
        t = i / RATE
        index = int(phase)
        frac = phase - index
        v = wave_[index] + (wave_[index + 1] - wave_[index]) * frac
        level = min(1.0, i / att) * min(1.0, (total - i) / rel)
        if decay:
            level *= math.exp(-t * decay)
        out.append(v * level)
        inc = step * (1.0 + vibrato * math.sin(TAU * 5.0 * t)) if vibrato else step
        phase += inc
        if phase >= TABLE:
            phase -= TABLE
    return out


def sho(freq, seconds):
    """The mouth organ : two voices a little apart, a slow swell."""
    a = tone(SHO, freq, seconds, attack=0.45, release=0.7, detune=-4)
    b = tone(SHO, freq, seconds, attack=0.5, release=0.7, detune=4)
    return lowpass([x + y for x, y in zip(a, b)], 2600)


def mallet(freq, seconds, rng):
    body = tone(MALLET, freq, min(seconds, 1.2), attack=0.002, release=0.05, decay=7.0)
    click = envelope(bandpass(noise(0.02, rng), freq * 3.0, q=1.0), 200.0)
    add(body, click, 0.0, 0.3)
    return body


def sub(freq, seconds):
    return tone(SUB, freq, seconds, attack=0.01, release=0.08, decay=1.2)


def shaker(rng, level=1.0):
    return envelope(highpass(noise(0.07, rng), 5000), 60.0, attack=0.004)


# --- A song --------------------------------------------------------------------------------------------------------------------

class Song:
    """A song of so many bars of 4 beats : what is put in it, by bar and beat ; its room ; its loop."""

    def __init__(self, bpm, bars, seed):
        self.beat = 60.0 / bpm
        self.bar = 4 * self.beat
        self.bars = bars
        self.length = bars * self.bar
        self.mix = Mix(self.length + 4.0)
        self.rng = random.Random(seed)

    def at(self, bar, beat=0.0):
        return bar * self.bar + beat * self.beat

    def put(self, sound, bar, beat=0.0, gain=1.0, pan=0.0, room=0.25):
        self.mix.put(sound, self.at(bar, beat), gain, pan, room)

    def melody(self, play, notes, bar, gain, pan=0.0, room=0.35, shift=0, legato=0.95):
        """Notes (MIDI, None a rest ; beats) from a bar : "play" (midi, seconds) makes each."""
        beat = 0.0
        for note, beats in notes:
            if note is not None:
                self.put(play(note + shift, beats * self.beat * legato), bar, beat, gain, pan, room)
            beat += beats
        return beat

    def render(self, size=1.15, loop=True):
        left = reverb(self.mix.send, size=size, spread=0, tail=0.0)
        right = reverb(self.mix.send, size=size, spread=23, tail=0.0)
        out_l = [a + b for a, b in zip(self.mix.left, left)]
        out_r = [a + b for a, b in zip(self.mix.right, right)]
        n = count(self.length)
        if loop:
            for side in (out_l, out_r):
                for i in range(n, len(side)):
                    side[i - n] += side[i]
                del side[n:]
        else:
            # (A jingle : cut where it falls 50 dB under its peak, faded : the music is lowered while it plays)
            peak = max(max(abs(v) for v in out_l), max(abs(v) for v in out_r))
            end = len(out_l)
            while end > n and max(abs(out_l[end - 1]), abs(out_r[end - 1])) < peak * 0.003:
                end -= 1
            fade = count(0.25)
            for side in (out_l, out_r):
                del side[end:]
                for i in range(min(fade, len(side))):
                    side[-1 - i] *= i / fade
        return out_l, out_r


def koto(song, bright=0.65, sustain=1.0):
    return lambda note, seconds: pluck(midi(note), max(0.2, seconds + 0.3), song.rng, bright=bright, sustain=sustain)


def fl(song, breath=0.12):
    return lambda note, seconds: flute(midi(note), seconds, song.rng, breath=breath, bend=-1.0 if seconds > 0.9 else 0.0)


def bl(decay=2.5):
    return lambda note, seconds: bell(midi(note), max(0.6, seconds + 0.5), decay=decay)


def ml(song):
    return lambda note, seconds: mallet(midi(note), seconds, song.rng)


def pad(song, chord, bar, bars=1, gain=0.05, pan=0.0, room=0.5):
    for k, note in enumerate(chord):
        song.put(sho(midi(note), bars * song.bar + 0.3), bar, 0, gain, pan - 0.3 + 0.2 * k, room)


def bass(song, root, bar, beats, gain=0.5, room=0.1, sustain=1.6):
    """The bass : (beat, length in beats) of a bar, plucked, with a sine under it."""
    for beat, length in beats:
        seconds = length * song.beat
        song.put(pluck(midi(root), seconds + 0.1, song.rng, bright=0.35, sustain=sustain, pick=0.1), bar, beat, gain, 0.0, room)
        song.put(sub(midi(root), seconds), bar, beat, gain * 0.45, 0.0, 0.0)


def taiko(song, bar, beat, gain=0.8, room=0.3, low=85):
    song.put(drum(low, low * 0.57, 1.0, song.rng, decay=4.5, skin=0.4), bar, beat, gain, 0.0, room)


def shime(song, bar, beat, gain=0.18, pan=0.35):
    song.put(drum(190, 150, 0.12, song.rng, decay=26.0, skin=0.5, skin_cut=3500), bar, beat, gain, pan, 0.15)


def clap(song, bar, beat, gain=0.25, pan=-0.4):
    song.put(wood(1900, 0.15, song.rng), bar, beat, gain, pan, 0.35)


# --- The songs -----------------------------------------------------------------------------------------------------------------

# Chords (MIDI, for the mouth organ) and the root of the bass
G, GSUS, CG, C, EM7, DM7, F, AM7 = ([55, 62, 67, 71], [55, 62, 67, 72], [55, 64, 67, 72], [60, 64, 67, 72], [52, 59, 62, 67],
                                    [50, 57, 60, 65], [53, 60, 65, 69], [57, 64, 67, 72])
ROOT = {id(G): 43, id(GSUS): 43, id(CG): 43, id(C): 36, id(EM7): 40, id(DM7): 38, id(F): 41, id(AM7): 45}


def forest(name, tree=False):
    """The title (and the dungeon of the Tree, "tree" : a plucked ostinato, darker, a drum far away) : G mixolydian, 70 a minute, a
    pedal of G ; bells falling from up high, the koto turning around a note, the flute in the second part."""
    song = Song(76 if tree else 70, 24, seed(name))
    intro = [G, GSUS, G, GSUS]
    a = [G, G, CG, G, EM7, DM7, C, F]
    b = [G, GSUS, C, C, AM7, DM7, F, GSUS]
    outro = [G, F, C, GSUS]
    chords = intro + a + b + outro
    # The bells, falling from up high (the top of each chord)
    falls = {id(G): [86, 83, 79, 74], id(GSUS): [86, 84, 79, 74], id(CG): [88, 84, 79, 76], id(C): [88, 84, 79, 76],
             id(EM7): [86, 83, 79, 76], id(DM7): [86, 84, 81, 77], id(F): [89, 84, 81, 77], id(AM7): [88, 84, 81, 76]}
    for bar, chord in enumerate(chords):
        pad(song, chord, bar, gain=0.035 if bar >= 4 else 0.025)
        bass(song, ROOT[id(chord)], bar, [(0, 4)], gain=0.4, sustain=3.0)
        if not tree and (bar >= 4 or bar % 2 == 0):
            for k, note in enumerate(falls[id(chord)]):
                song.put(bell(midi(note), 1.6, decay=2.2), bar, 0.5 * k, 0.11 - 0.015 * k, 0.4, 0.55)
        if tree:
            # The ostinato, eighths : the root, the fifth, the turn around the third
            base = chord[0] + 12
            for step, interval in enumerate((0, 7, 12, 14, 12, 7, 5, 7)):
                song.put(pluck(midi(base + interval), 0.6, song.rng, sustain=0.8, bright=0.55), bar, 0.5 * step, 0.14, 0.3, 0.3)
            if bar % 2 == 0:
                taiko(song, bar, 0, gain=0.35, room=0.5, low=70)
            if bar >= 12:
                shime(song, bar, 3.5, gain=0.1)
    # The koto, turning around a note (the first part ; B, C, D, C ...)
    turn = [(71, 0.5), (72, 0.5), (74, 1), (72, 0.5), (71, 0.5), (69, 1)]
    turn_c = [(72, 0.5), (74, 0.5), (76, 1), (74, 0.5), (72, 0.5), (67, 1)]
    for bar in range(4, 12):
        if not tree or bar % 2 == 1:
            song.melody(koto(song), turn_c if chords[bar] in (CG, C, AM7) else turn, bar, 0.2, pan=-0.3, room=0.35)
    # The flute, the second part
    second = [(74, 2), (72, 1), (71, 1), (72, 1.5), (74, 0.5), (79, 2), (76, 2), (74, 1), (72, 1), (67, 4),
              (69, 1), (71, 1), (72, 1), (76, 1), (77, 2), (76, 1), (74, 1), (72, 1), (74, 0.5), (72, 0.5), (69, 2), (67, 2), (74, 2)]
    song.melody(fl(song), second, 12, 0.3 if not tree else 0.24, pan=-0.2, room=0.45, shift=-12 if tree else 0)
    if tree:
        song.melody(bl(2.0), second[:10], 12, 0.08, pan=0.3, room=0.6, shift=12)
    # The outro : the koto alone, back to the start
    song.melody(koto(song), [(79, 1), (77, 1), (74, 2), (72, 1), (69, 1), (67, 2), (64, 2), (67, 2), (62, 4)], 20, 0.2, pan=0.2)
    return song.render()


def village(name):
    """The rooms, the villages : C, 92 a minute ; the flute by steps, plucked chords, a mallet, a shaker brushed."""
    song = Song(92, 24, seed(name))
    chords = ([60, 64, 67], [59, 62, 67], [57, 60, 64], [53, 57, 60], [60, 64, 67], [50, 53, 57, 60], [55, 60, 62, 65], [55, 59, 62, 65],
              [53, 57, 60], [55, 59, 62], [52, 55, 59, 62], [57, 60, 64], [50, 53, 57, 60], [55, 59, 62], [60, 64, 67], [60, 64, 67])
    roots = (36, 35, 33, 41, 36, 38, 43, 43, 41, 43, 40, 33, 38, 43, 36, 36)
    for bar in range(24):
        k = bar % 16
        chord = chords[k]
        bass(song, roots[k], bar, [(0, 2), (2, 2)], gain=0.38)
        # The koto, the chord broken in eighths
        up = chord + [chord[1] + 12]
        for step in range(8):
            note = up[[0, 1, 2, 3, 2, 1, 2, 1][step] % len(up)] + 12
            song.put(pluck(midi(note), 0.7, song.rng, sustain=0.9, bright=0.55), bar, 0.5 * step, 0.11 if step % 2 else 0.14, 0.35, 0.3)
        pad(song, chord, bar, gain=0.025)
        for step in range(8):
            song.put(shaker(song.rng), bar, 0.5 * step, 0.05 if step % 2 else 0.03, -0.3, 0.1)
        if bar % 2 == 1:
            clap(song, bar, 3, gain=0.12)
    a = [(76, 1), (74, 0.5), (76, 0.5), (79, 1), (76, 1), (74, 2), (71, 1), (67, 1), (72, 1), (71, 0.5), (72, 0.5), (76, 1), (69, 1),
         (69, 3), (None, 1), (76, 1), (77, 0.5), (76, 0.5), (74, 1), (72, 1), (77, 2), (76, 1), (74, 1), (72, 1), (74, 1), (77, 1),
         (76, 1), (74, 3), (None, 1)]
    b = [(81, 1.5), (79, 0.5), (77, 1), (72, 1), (74, 2), (79, 2), (79, 1), (77, 0.5), (76, 0.5), (74, 1), (71, 1), (72, 3), (None, 1),
         (74, 1), (76, 1), (77, 1), (81, 1), (79, 2), (77, 1), (74, 1), (76, 1), (74, 0.5), (72, 0.5), (67, 1), (72, 1), (72, 3), (None, 1)]
    song.melody(fl(song), a, 0, 0.3, pan=-0.2)
    song.melody(fl(song), b, 8, 0.3, pan=-0.2)
    song.melody(fl(song), a, 16, 0.26, pan=-0.2)
    song.melody(ml(song), a, 16, 0.12, pan=0.3, room=0.3, shift=12)
    return song.render()


# The riff of the battles : repeated notes and fourths, by the root of the bar
RIFF = {"D": [69, 74, 74, 67, 69, 74, 76, 74], "C": [67, 72, 72, 64, 67, 72, 74, 72], "A": [69, 74, 74, 64, 69, 74, 76, 74],
        "Dm": [62, 69, 74, 69, 72, 69, 70, 69], "Bb": [62, 70, 74, 70, 72, 70, 69, 70], "Cm": [64, 72, 76, 72, 74, 72, 70, 72],
        "Am": [61, 69, 73, 69, 72, 69, 70, 69], "Gm": [62, 67, 70, 67, 69, 67, 65, 67]}
BASS = {"D": 38, "C": 36, "A": 33, "Dm": 38, "Bb": 34, "Cm": 36, "Am": 33, "Gm": 43, "Cmaj7": 36, "Bm7": 35, "Am7": 33, "Dsus": 38}
LUSH = {"Cmaj7": [60, 64, 67, 71], "Bm7": [59, 62, 66, 69], "Am7": [57, 60, 64, 67], "Dsus": [62, 67, 69, 74]}


def groove(song, bar, minor=False, full=True):
    """The drums of the battles : the taiko on 1 and on the "and" of 3, the clappers on 2 and 4, the shime and the shaker."""
    taiko(song, bar, 0, 0.8)
    taiko(song, bar, 2.5, 0.55)
    if minor:
        taiko(song, bar, 3.5, 0.4)
    if full:
        clap(song, bar, 1, 0.2)
        clap(song, bar, 3, 0.22)
    for step in range(8):
        if step % 2:
            shime(song, bar, 0.5 * step, 0.14)
    for step in range(16):
        song.put(shaker(song.rng), bar, 0.25 * step, 0.06 if step % 2 == 0 else 0.035, -0.35, 0.05)


def pedal(song, root, bar, gain=0.4):
    """The bass of the battles : eighths on the root, its octave on the "and" of 2 and 4."""
    for step in range(8):
        note = root + (12 if step in (3, 7) else 0)
        song.put(pluck(midi(note), 0.3, song.rng, bright=0.4, sustain=0.6, pick=0.15), bar, 0.5 * step, gain, 0.0, 0.05)
    song.put(sub(midi(root), song.bar), bar, 0, gain * 0.35, 0.0, 0.0)


def battle(name, minor=False):
    """A wild Pokemon : D mixolydian at 144 a minute (the champion : D minor at 152, heavier)."""
    song = Song(152 if minor else 144, 32, seed(name))
    if minor:
        a_roots = ["Dm", "Dm", "Bb", "Cm", "Dm", "Dm", "Bb", "Am"]
        b_roots = ["Gm", "Gm", "Bb", "Bb", "Cm", "Cm", "Am", "Am"]
        lush = False
        theme = [(69, 0.5), (69, 0.5), (74, 1), (72, 0.5), (69, 0.5), (67, 1), (69, 2), (74, 1), (77, 1), (79, 1), (77, 0.5), (74, 0.5),
                 (72, 1), (67, 1), (69, 3), (None, 1), (69, 0.5), (69, 0.5), (74, 1), (76, 0.5), (77, 0.5), (79, 1), (81, 2), (79, 1),
                 (77, 1), (79, 1), (77, 0.5), (76, 0.5), (74, 1), (72, 1), (73, 4)]
        high = [(74, 2), (77, 2), (82, 3), (81, 1), (79, 2), (74, 2), (77, 4), (79, 2), (76, 1), (72, 1), (79, 4), (76, 1), (77, 1), (79, 1),
                (81, 1), (85, 2), (81, 2)]
    else:
        a_roots = ["D", "D", "C", "D", "D", "D", "C", "A"]
        b_roots = ["Cmaj7", "Cmaj7", "Bm7", "Bm7", "Am7", "Am7", "Dsus", "Dsus"]
        lush = True
        theme = [(69, 0.5), (69, 0.5), (74, 1), (72, 0.5), (69, 0.5), (67, 1), (69, 2), (74, 1), (76, 1), (79, 1), (76, 0.5), (74, 0.5),
                 (72, 1), (67, 1), (69, 3), (None, 1), (69, 0.5), (69, 0.5), (74, 1), (76, 0.5), (78, 0.5), (79, 1), (81, 2), (79, 1),
                 (76, 1), (79, 1), (76, 0.5), (74, 0.5), (72, 1), (76, 1), (74, 4)]
        high = [(76, 2), (79, 2), (83, 3), (81, 1), (78, 2), (74, 2), (81, 4), (79, 2), (76, 1), (72, 1), (76, 4), (74, 1), (76, 1), (79, 1),
                (81, 1), (78, 2), (81, 2)]
    sections = [("intro", ["Dm" if minor else "D"] * 4), ("A", a_roots), ("A2", a_roots), ("B", b_roots), ("break", ["Am" if minor else "A"] * 4)]
    bar = 0
    for section, roots in sections:
        start = bar
        for k, root in enumerate(roots):
            if section == "intro":
                if k >= 2:
                    pedal(song, BASS[root], bar, 0.35)
                    for step, note in enumerate(RIFF[root]):
                        song.put(mallet(midi(note), 0.3, song.rng), bar, 0.5 * step, 0.16, 0.3, 0.2)
                for step in range(8 if k < 3 else 16):
                    shime(song, bar, step * (0.5 if k < 3 else 0.25), 0.1 + 0.04 * k)
                taiko(song, bar, 0, 0.7)
            elif section == "break":
                pedal(song, BASS[root], bar, 0.38)
                taiko(song, bar, 0, 0.7)
                clap(song, bar, 1, 0.22)
                clap(song, bar, 3, 0.22)
                riff = RIFF[root]
                for step, note in enumerate(riff):
                    song.put(mallet(midi(note), 0.3, song.rng), bar, 0.5 * step, 0.18, 0.3, 0.2)
                if k == 3:
                    for step in range(8):
                        taiko(song, bar, 2 + 0.25 * step, 0.3 + 0.06 * step, room=0.25)
            else:
                groove(song, bar, minor)
                if root in LUSH:
                    pedal(song, BASS[root], bar, 0.36)
                    chord = LUSH[root]
                    pad(song, chord, bar, gain=0.04)
                    for step in range(8):
                        note = (chord + [chord[0] + 12])[[0, 2, 1, 3, 4, 3, 2, 1][step]] + 12
                        song.put(pluck(midi(note), 0.5, song.rng, sustain=0.8), bar, 0.5 * step, 0.12, 0.35, 0.3)
                else:
                    pedal(song, BASS[root], bar, 0.4)
                    for step, note in enumerate(RIFF[root]):
                        song.put(mallet(midi(note), 0.3, song.rng), bar, 0.5 * step, 0.15 if step % 2 else 0.19, 0.3, 0.2)
                    if section == "A2":
                        pad(song, [RIFF[root][0] - 12, RIFF[root][1] - 12, RIFF[root][2] - 12], bar, gain=0.03)
            bar += 1
        if section in ("A", "A2"):
            song.melody(fl(song), theme, start, 0.32, pan=-0.2)
            if section == "A2":
                song.melody(koto(song, bright=0.7), theme, start, 0.14, pan=0.25, shift=-12)
        if section == "B":
            song.melody(fl(song), high, start, 0.3, pan=-0.2)
            song.melody(bl(2.0), high, start, 0.06, pan=0.3, shift=12)
    return song.render()


def abyss(name, cave=False):
    """A boss : D minor, a deep drone, a menacing ostinato, the flute crying around C, D and C# (the cave : slower, no drums but far
    away, drops of water)."""
    song = Song(70 if cave else 140, 24 if cave else 40, seed(name))
    if cave:
        for bar in range(24):
            pad(song, [38, 45, 50] if bar % 8 < 6 else [34, 41, 50], bar, gain=0.05, room=0.6)
            if bar % 4 == 0:
                taiko(song, bar, 0, 0.3, room=0.7, low=60)
            for _ in range(2):
                beat = song.rng.choice((0.5, 1.5, 2.25, 3.0, 3.5))
                note = song.rng.choice((86, 89, 93, 94, 98))
                song.put(bell(midi(note), 1.2, decay=4.0), bar, beat, 0.05, song.rng.uniform(-0.6, 0.6), 0.7)
            if bar % 2 == 1:
                song.melody(koto(song, bright=0.45, sustain=1.5), [(50, 1), (48, 0.5), (49, 0.5), (50, 2)], bar, 0.16, pan=0.3, room=0.5)
        low = [(62, 2), (60, 1), (62, 1), (57, 4), (60, 1), (62, 1), (63, 2), (62, 4), (65, 2), (64, 1), (62, 1), (61, 2), (62, 2),
               (58, 1), (57, 1), (56, 1), (57, 1), (50, 4)]
        song.melody(fl(song, breath=0.18), low, 8, 0.26, pan=-0.2, room=0.6)
        return song.render(size=1.3)
    # The ostinato : D D D' D C D Ab A, eighths
    ostinato = [38, 38, 50, 38, 48, 38, 44, 45]
    harmony = {"intro": ["Dm"] * 4, "A": ["Dm"] * 8, "B": ["Bb", "Bb", "C", "C#", "Dm", "Dm", "Bb", "A"], "C": ["Dm"] * 4 + ["Bb", "C", "A", "A"],
               "break": ["Dm"] * 4, "A2": ["Dm"] * 8, "out": ["Dm"] * 4}
    drone = {"Dm": [38, 45, 50, 53], "Bb": [34, 41, 50, 53], "C": [36, 43, 52, 55], "C#": [37, 44, 52, 55], "A": [33, 45, 49, 52]}
    shift = {"Dm": 0, "Bb": -4, "C": -2, "C#": -1, "A": -5}
    a = [(74, 2), (72, 1), (74, 1), (69, 4), (72, 1), (74, 1), (75, 2), (74, 4), (77, 2), (76, 1), (74, 1), (73, 2), (74, 2),
         (70, 1), (69, 1), (68, 1), (69, 1), (62, 4)]
    b = [(77, 2), (79, 2), (81, 4), (79, 2), (77, 1), (76, 1), (73, 4), (74, 2), (77, 2), (81, 2), (82, 2), (81, 1), (79, 1), (77, 1),
         (76, 1), (69, 4)]
    bar = 0
    for section in ("intro", "A", "B", "C", "break", "A2"):
        start = bar
        for k, chord in enumerate(harmony[section]):
            pad(song, drone[chord], bar, gain=0.045, room=0.4)
            if section != "break":
                for step, note in enumerate(ostinato):
                    song.put(pluck(midi(note + shift[chord]), 0.35, song.rng, bright=0.5, sustain=0.7, pick=0.2), bar, 0.5 * step, 0.3, 0.0, 0.1)
            if section == "intro":
                taiko(song, bar, 0, 0.5 + 0.1 * k, room=0.5, low=70)
            elif section == "break":
                taiko(song, bar, 0, 0.8, room=0.5, low=70)
                taiko(song, bar, 1.5, 0.5, room=0.5, low=70)
                taiko(song, bar, 2, 0.7, room=0.5, low=70)
                if k == 0:
                    song.put(gong(110, 4.0), bar, 0, 0.35, 0.0, 0.5)
                if k == 3:
                    for step in range(8):
                        taiko(song, bar, 2 + 0.25 * step, 0.3 + 0.07 * step, room=0.3, low=80)
            else:
                taiko(song, bar, 0, 0.9, room=0.35, low=70)
                taiko(song, bar, 2, 0.75, room=0.35, low=70)
                clap(song, bar, 3.5, 0.12)
                for step in range(8):
                    shime(song, bar, 0.5 * step, 0.1 if step % 2 else 0.06)
                if section == "C":
                    for beat in (0, 1.5, 3):
                        for note in drone[chord][1:]:
                            song.put(bell(midi(note + 36), 0.8, decay=4.0), bar, beat, 0.03, 0.35, 0.5)
            bar += 1
        if section in ("A", "A2"):
            song.melody(fl(song, breath=0.16), a, start, 0.3, pan=-0.15, room=0.45)
        if section == "B":
            song.melody(fl(song, breath=0.16), b, start, 0.3, pan=-0.15, room=0.45)
        if section == "C":
            song.melody(fl(song, breath=0.16), a, start, 0.26, pan=-0.15, room=0.45, shift=12)
            song.melody(koto(song, bright=0.7), a, start, 0.14, pan=0.25, room=0.3)
    return song.render(size=1.25)


# --- The jingles ---------------------------------------------------------------------------------------------------------------

def jingle_song(bpm, bars, name):
    return Song(bpm, bars, seed(name))


def item(name):
    song = jingle_song(120, 1, name)
    for k, note in enumerate((62, 66, 69, 74)):
        song.put(pluck(midi(note + 12), 1.2, song.rng, sustain=1.2), 0, 0.25 * k, 0.3, 0.2, 0.3)
    song.put(bell(midi(86), 1.4, decay=2.5), 0, 1.0, 0.25, -0.2, 0.4)
    pad(song, [62, 66, 69, 74], 0, gain=0.05)
    return song.render(loop=False)


def keyitem(name):
    song = jingle_song(110, 2, name)
    for k, note in enumerate((67, 72, 76)):
        song.put(mallet(midi(note), 0.4, song.rng), 0, k / 3.0, 0.35, 0.2, 0.3)
    song.melody(fl(song), [(79, 1), (76, 0.5), (79, 0.5), (84, 4)], 0, 0.35, pan=-0.2, legato=1.0)
    song.melody(koto(song), [(67, 1), (72, 1), (76, 1), (79, 1), (84, 2)], 0, 0.18, pan=0.3)
    pad(song, [48, 55, 60, 64, 67], 1, gain=0.05)
    taiko(song, 0, 0, 0.5)
    taiko(song, 1, 0, 0.7)
    song.put(bell(midi(96), 2.0, decay=1.8), 1, 0, 0.15, 0.3, 0.5)
    return song.render(loop=False)


def victory(name):
    song = jingle_song(144, 3, name)
    for bar, root in ((0, "D"), (1, "C")):
        for step, note in enumerate(RIFF[root]):
            song.put(mallet(midi(note), 0.3, song.rng), bar, 0.5 * step, 0.18, 0.3, 0.2)
        pedal(song, BASS[root], bar, 0.35)
        groove(song, bar)
    song.melody(fl(song), [(69, 0.5), (69, 0.5), (74, 1), (76, 1), (78, 1), (79, 1), (78, 0.5), (79, 0.5), (81, 2), (86, 4)], 0, 0.34, pan=-0.2)
    pad(song, [50, 57, 62, 66, 69], 2, gain=0.06)
    taiko(song, 2, 0, 0.9)
    song.put(bell(midi(86), 2.5, decay=1.5), 2, 0, 0.2, 0.3, 0.5)
    return song.render(loop=False)


def levelup(name):
    song = jingle_song(140, 1, name)
    for k, note in enumerate((79, 81, 83, 86, 91)):
        song.put(bell(midi(note), 1.2, decay=3.0), 0, 0.25 * k, 0.2, -0.3 + 0.15 * k, 0.4)
    pad(song, [55, 62, 67, 71], 0, gain=0.05)
    song.put(pluck(midi(67), 1.5, song.rng, sustain=1.5), 0, 1.25, 0.3, 0.0, 0.3)
    song.put(pluck(midi(79), 1.5, song.rng, sustain=1.5), 0, 1.25, 0.2, 0.2, 0.3)
    return song.render(loop=False)


def caught(name):
    song = jingle_song(120, 2, name)
    song.melody(koto(song), [(81, 0.5), (79, 0.5), (76, 0.5), (74, 0.5), (76, 0.5), (79, 0.5), (86, 3)], 0, 0.3, pan=0.2)
    for beat in (0, 0.75, 1.5):
        song.put(wood(900, 0.08, song.rng, decay=60.0), 0, beat, 0.25, -0.3, 0.2)
    pad(song, [50, 57, 62, 66], 1, gain=0.05)
    song.put(bell(midi(86), 2.0, decay=2.0), 1, 0, 0.2, -0.2, 0.5)
    taiko(song, 1, 0, 0.5)
    return song.render(loop=False)


def heal(name):
    song = jingle_song(100, 2, name)
    for rep in range(2):
        for k, note in enumerate((84, 88, 91, 96)):
            song.put(bell(midi(note - 12 * rep), 1.4, decay=2.5), 0, 2 * rep + 0.5 * k, 0.18, -0.3 + 0.2 * k, 0.5)
    pad(song, [48, 55, 60, 64], 0, bars=2, gain=0.05)
    return song.render(loop=False)


# The motif of the Croquis : the degrees 1 2 5 6 8 (a new colour learned), in the colour of each season
MOTIF = (0, 2, 7, 9, 12)


def croquis(name, season):
    """A Croquis finished : the motif in the colours of the season it teaches (-1 : the run)."""
    song = jingle_song(96 if season != -1 else 132, 3, name)
    if season == -1:
        base = 67
        for step in range(16):
            shime(song, 0, 0.25 * step, 0.08 + 0.01 * step)
        song.melody(fl(song), [(base + d, 0.5) for d in MOTIF] + [(base + 14, 0.5), (base + 12, 2)], 1, 0.34, pan=-0.2)
        song.melody(ml(song), [(base + d, 0.5) for d in MOTIF] + [(base + 14, 0.5), (base + 12, 2)], 1, 0.14, pan=0.3, shift=12)
        groove(song, 1)
        pedal(song, 43, 1, 0.35)
        taiko(song, 2, 0, 0.9)
        pad(song, [55, 62, 67, 71], 2, gain=0.06)
        return song.render(loop=False)
    if season == 0:
        # The spring : the flute, birds of bells
        base = 67
        song.melody(fl(song), [(base + d, 1) for d in MOTIF] + [(base + 14, 1), (base + 12, 3)], 0, 0.34, pan=-0.2)
        for k in range(10):
            note = song.rng.choice((91, 93, 95, 98))
            song.put(bell(midi(note), 0.4, decay=9.0), 0, 0.3 + 0.55 * k, 0.07, song.rng.uniform(-0.6, 0.6), 0.4)
        chord = [55, 62, 67, 71]
    elif season == 1:
        # The summer : the koto bright, the mallet
        base = 62
        song.melody(koto(song, bright=0.8), [(base + 12 + d, 1) for d in MOTIF] + [(base + 26, 1), (base + 24, 3)], 0, 0.3, pan=0.2)
        song.melody(ml(song), [(base + 12 + d, 1) for d in MOTIF] + [(base + 26, 1), (base + 24, 3)], 0, 0.14, pan=-0.3)
        for bar in range(2):
            shime(song, bar, 1, 0.1)
            shime(song, bar, 3, 0.1)
        chord = [50, 57, 62, 66]
    elif season == 2:
        # The autumn : low, the koto and the flute in A dorian, slower
        base = 57
        song.melody(koto(song, bright=0.45, sustain=1.6), [(base + d, 1.25) for d in MOTIF] + [(base + 14, 1), (base + 12, 2)], 0, 0.3, pan=0.25)
        song.melody(fl(song, breath=0.16), [(base + 12 + d, 1.25) for d in MOTIF] + [(base + 26, 1), (base + 24, 2)], 0, 0.2, pan=-0.25)
        chord = [45, 52, 57, 60, 66]
    else:
        # The winter : bells, the mouth organ shimmering
        base = 64
        song.melody(bl(1.8), [(base + 12 + d, 1) for d in MOTIF] + [(base + 26, 1), (base + 24, 3)], 0, 0.2, pan=0.0)
        song.melody(bl(2.5), [(base + 24 + d, 1) for d in MOTIF], 0, 0.06, pan=0.4, legato=0.5)
        chord = [52, 59, 64, 66, 71]
    pad(song, chord, 0, bars=3, gain=0.05)
    song.put(bell(midi(chord[2] + 24), 2.5, decay=1.5), 2, 0, 0.12, 0.2, 0.6)
    return song.render(loop=False)


MUSICS = {
    "title": lambda: forest("title"),
    "tree": lambda: forest("tree", tree=True),
    "village": lambda: village("village"),
    "battle": lambda: battle("battle"),
    "champion": lambda: battle("champion", minor=True),
    "boss": lambda: abyss("boss"),
    "cave": lambda: abyss("cave", cave=True),
}
JINGLES = {
    "item": lambda: item("item"),
    "keyitem": lambda: keyitem("keyitem"),
    "victory": lambda: victory("victory"),
    "levelup": lambda: levelup("levelup"),
    "caught": lambda: caught("caught"),
    "heal": lambda: heal("heal"),
    "croquis_run": lambda: croquis("croquis_run", -1),
    "croquis_0": lambda: croquis("croquis_0", 0),
    "croquis_1": lambda: croquis("croquis_1", 1),
    "croquis_2": lambda: croquis("croquis_2", 2),
    "croquis_3": lambda: croquis("croquis_3", 3),
}


def seed(name):
    return sum((k + 1) * ord(c) for k, c in enumerate(name))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("names", nargs="*", help="these only (default : all)")
    parser.add_argument("--out", default="", help="into this folder (default : Music/ and Music/Jingles/)")
    args = parser.parse_args()
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    musics = args.out or os.path.join(root, "Music")
    jingles = args.out or os.path.join(root, "Music", "Jingles")
    os.makedirs(jingles, exist_ok=True)
    for name, make in list(MUSICS.items()) + list(JINGLES.items()):
        if args.names and name not in args.names:
            continue
        left, right = make()
        channels = loud([left, right], MUSIC_LEVEL if name in MUSICS else JINGLE_LEVEL)
        write(os.path.join(musics if name in MUSICS else jingles, name + ".ogg"), channels)
        print(f"{name}  {len(left) / RATE:.1f} s  {level(channels):.1f} dB", flush=True)


if __name__ == "__main__":
    sys.exit(main())
