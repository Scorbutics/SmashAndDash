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
- wild_strong (the packs, the alphas) : the battle at 156, its drums doubled, the koto under the riff and the theme all along
- guardian (the guardians of the small dungeons) : after "Abyss", shorter and faster (E minor at 164), its drums denser
- storm (under a storm) : E phrygian, the pedal of E with F over it, low taiko pulses as a heart, the koto in tremolo, gusts
- etude (the Etudes, a puzzle) : D mixolydian at 108, a wood tick each beat, the mallet asking with rests, the koto answering
- sketch (the Croquis) : G mixolydian at 60, the koto alone with much space, a few bells, a pencil's hiss (after "Forest Heart")
- beyond (the Beyond, unpainted) : open chords over D held wide (B flat with an E, a G#), a flute far away, scattered bells, wind
- white (the white tower, the last fight) : the boss's drone, ostinato and drums in D minor at 126 ; its middle on B flat, C and
  D major, its last part resolved in D major with the flat seventh (D, G, A, B flat, C, D), bells falling
- ending (the credits) : the title again (its chords, pedal, falling bells, koto and flute), built up to a full part and G held
- forge, atelier, fleche, glace, lac, hantee (the dungeons of those kinds ; the Tree : tree, the cave : cave) : one motif (it
  turns around the tonic, leaps an octave, falls by the flat seventh ; its answer down by steps), each in its own mode : forge
  D phrygian, the anvil, fire crackling ; atelier G mixolydian, plucked and playful ; fleche A dorian, chords and lines rising,
  wind ; glace E aeolian, bells, cold and sparse ; lac A mixolydian, slow, mallets rippling ; hantee D locrian, a wavering
  flute, bells out of tune
Each loops (its reverberation carried over its start). The jingles : once, a family : the koto, the bells, the mouth organ, a
taiko ; item, keyitem, victory, levelup, caught, heal, croquis_<season>, croquis_run ; lost (falling, soft), skill (a skill
learned), envoy, envoy_all (an envoy's task, all of them), etude (an Etude solved), dungeon (a dungeon finished : the motif of
the dungeons), masterpiece (the biggest), painted (a region all painted), land (a land entered), carnet (a new stage of a species),
tint (a new tint), dab (a new dab of the palette).

Usage : music.py [NAME ...] [--out DIR]   (default : all, into Music/ and Music/Jingles/ ; "etude" is both, "Jingles/etude"
the jingle only ; --out DIR : the jingles in DIR/Jingles ; about 15 min in one process, 2 when the names are given to several :
  printf '%s\n' storm etude ... | xargs -P 10 -n 1 python3 tools/assets/music.py)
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

    def render(self, size=1.15, loop=True, longest=None):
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
            if longest and end > count(longest):
                # (Held to "longest" seconds : its ringing faded over its last 0.8 s)
                end = count(longest)
                fade = count(0.8)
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
# The bells falling from up high (the top of each chord ; the title, the credits)
FALLS = {id(G): [86, 83, 79, 74], id(GSUS): [86, 84, 79, 74], id(CG): [88, 84, 79, 76], id(C): [88, 84, 79, 76],
         id(EM7): [86, 83, 79, 76], id(DM7): [86, 84, 81, 77], id(F): [89, 84, 81, 77], id(AM7): [88, 84, 81, 76]}
# The koto turning around a note, the flute of the second part (the title, the credits)
TURN = [(71, 0.5), (72, 0.5), (74, 1), (72, 0.5), (71, 0.5), (69, 1)]
TURN_C = [(72, 0.5), (74, 0.5), (76, 1), (74, 0.5), (72, 0.5), (67, 1)]
SECOND = [(74, 2), (72, 1), (71, 1), (72, 1.5), (74, 0.5), (79, 2), (76, 2), (74, 1), (72, 1), (67, 4),
          (69, 1), (71, 1), (72, 1), (76, 1), (77, 2), (76, 1), (74, 1), (72, 1), (74, 0.5), (72, 0.5), (69, 2), (67, 2), (74, 2)]


def forest(name, tree=False):
    """The title (and the dungeon of the Tree, "tree" : a plucked ostinato, darker, a drum far away) : G mixolydian, 70 a minute, a
    pedal of G ; bells falling from up high, the koto turning around a note, the flute in the second part."""
    song = Song(76 if tree else 70, 24, seed(name))
    intro = [G, GSUS, G, GSUS]
    a = [G, G, CG, G, EM7, DM7, C, F]
    b = [G, GSUS, C, C, AM7, DM7, F, GSUS]
    outro = [G, F, C, GSUS]
    chords = intro + a + b + outro
    falls = FALLS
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
    turn, turn_c = TURN, TURN_C
    for bar in range(4, 12):
        if not tree or bar % 2 == 1:
            song.melody(koto(song), turn_c if chords[bar] in (CG, C, AM7) else turn, bar, 0.2, pan=-0.3, room=0.35)
    # The flute, the second part
    second = SECOND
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


def battle(name, minor=False, strong=False):
    """A wild Pokemon : D mixolydian at 144 a minute (the champion : D minor at 152, heavier ; "strong", the packs and the alphas :
    the same at 156, the drums doubled, the koto under the riff and the theme all along)."""
    song = Song(152 if minor else 156 if strong else 144, 32, seed(name))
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
                if strong:
                    taiko(song, bar, 1.5, 0.45)
                    taiko(song, bar, 3.5, 0.5 if k % 2 else 0.35)
                    for step in range(16):
                        if step % 4:
                            shime(song, bar, 0.25 * step, 0.07 if step % 2 else 0.1, pan=-0.3)
                    if k % 4 == 3:
                        for step in range(4):
                            taiko(song, bar, 3 + 0.25 * step, 0.3 + 0.1 * step, room=0.25)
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
                        if strong:
                            song.put(pluck(midi(note + 12), 0.3, song.rng, bright=0.75, sustain=0.5), bar, 0.5 * step, 0.07, -0.35, 0.2)
                    if section == "A2":
                        pad(song, [RIFF[root][0] - 12, RIFF[root][1] - 12, RIFF[root][2] - 12], bar, gain=0.03)
            bar += 1
        if section in ("A", "A2"):
            song.melody(fl(song), theme, start, 0.32, pan=-0.2)
            if section == "A2" or strong:
                song.melody(koto(song, bright=0.7), theme, start, 0.14, pan=0.25, shift=-12)
        if section == "B":
            song.melody(fl(song), high, start, 0.3, pan=-0.2)
            song.melody(bl(2.0), high, start, 0.06, pan=0.3, shift=12)
            if strong:
                song.melody(koto(song, bright=0.7), high, start, 0.12, pan=0.25, shift=-12)
    return song.render()


# The flute of the bosses : crying around C, D and C# (the boss, the guardians)
ABYSS_A = [(74, 2), (72, 1), (74, 1), (69, 4), (72, 1), (74, 1), (75, 2), (74, 4), (77, 2), (76, 1), (74, 1), (73, 2), (74, 2),
           (70, 1), (69, 1), (68, 1), (69, 1), (62, 4)]
ABYSS_B = [(77, 2), (79, 2), (81, 4), (79, 2), (77, 1), (76, 1), (73, 4), (74, 2), (77, 2), (81, 2), (82, 2), (81, 1), (79, 1), (77, 1),
           (76, 1), (69, 4)]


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
    a, b = ABYSS_A, ABYSS_B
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


# --- The new places : the storms, the Etudes, the Croquis, the Beyond, the white tower, the credits ------------------------------------

# The modes (semitones of each degree) ; a degree of a mode from a root (7 : the octave, -1 : the seventh under)
DORIAN = (0, 2, 3, 5, 7, 9, 10)
PHRYGIAN = (0, 1, 3, 5, 7, 8, 10)
MIXOLYDIAN = (0, 2, 4, 5, 7, 9, 10)
AEOLIAN = (0, 2, 3, 5, 7, 8, 10)
LOCRIAN = (0, 1, 3, 5, 6, 8, 10)


def degree(mode, root, d):
    octave, k = divmod(d, len(mode))
    return root + 12 * octave + mode[k]


def in_mode(mode, root, line, slow=1.0):
    """A line of degrees (None a rest ; beats) in a mode from a root, its beats times "slow"."""
    return [(None if d is None else degree(mode, root, d), beats * slow) for d, beats in line]


def chord_at(song, chord, bar, beat, beats, gain=0.04, room=0.5, width=0.6):
    """The mouth organ holding a chord from a beat, its notes spread from left to right over "width"."""
    for k, note in enumerate(chord):
        pan = -width + 2 * width * k / max(1, len(chord) - 1)
        song.put(sho(midi(note), beats * song.beat + 0.3), bar, beat, gain, pan, room)


def gusts(song, bar, bars, gain, low=300, high=1400, pan=0.0):
    """The wind over some bars : a band of noise rising and falling, a swell."""
    seconds = bars * song.bar
    path = lambda u: 0.5 - 0.5 * math.cos(TAU * u)
    song.put(wind(seconds, song.rng, low, high, q=1.0, path=path), bar, 0, gain, pan, 0.6)


def scratch(song, bar, beat, gain=0.03, pan=0.3):
    """A pencil on the paper : a short high hiss that falls away."""
    stroke = wind(song.rng.uniform(0.18, 0.4), song.rng, 2600, 4600, q=0.9, swell=lambda u: min(1.0, u * 12) * (1 - u) ** 2)
    song.put(stroke, bar, beat, gain, pan, 0.2)


def far(song, breath=0.2, cut=1500):
    """The flute far away : more breath, its brightness gone."""
    return lambda note, seconds: lowpass(flute(midi(note), seconds, song.rng, breath=breath, bend=-1.0 if seconds > 0.9 else 0.0), cut)


def ghost(song):
    """The flute of the haunted cave : wavering, bent from far under."""
    return lambda note, seconds: flute(midi(note), seconds, song.rng, breath=0.22, bend=-2.0 if seconds > 0.7 else 0.0, vibrato=0.03)


def storm(name):
    """Under a storm : E phrygian (F, the flat second, over the pedal of E), 96 a minute ; low taiko pulses as a heart, the koto in
    tremolo, the flute by steps around E and F, gusts of wind ; a break of wind and a gong, the full part again with bells up high."""
    song = Song(96, 28, seed(name))
    em, fe, dme, ce, esus = [52, 59, 64, 67], [53, 57, 60, 65], [50, 57, 62, 65], [52, 55, 60, 64], [52, 57, 59, 64]
    cycle = [em, em, fe, fe, dme, ce, fe, esus]
    for bar in range(28):
        chord = cycle[bar % 8] if 4 <= bar < 24 else (em if bar % 2 == 0 else fe)
        pad(song, chord, bar, gain=0.03 if bar < 4 or bar >= 24 else 0.04, room=0.5)
        bass(song, 40, bar, [(0, 4)], gain=0.3, sustain=2.0)
        # The heart : two low beats, louder in the full parts
        strong = 4 <= bar < 12 or 16 <= bar < 24
        taiko(song, bar, 0, 0.6 if strong else 0.45, room=0.45, low=62)
        taiko(song, bar, 0.75, 0.4 if strong else 0.3, room=0.45, low=58)
        if strong:
            taiko(song, bar, 2.5, 0.35, room=0.45, low=66)
            for step in range(8):
                shime(song, bar, 0.5 * step, 0.06 if step % 2 else 0.04, pan=-0.35)
        # The koto in tremolo on the top of the chord (from the second bar of the intro ; the break : low)
        if bar >= 1:
            top = chord[-1] + (12 if strong else 0)
            for step in range(16):
                swell = 0.6 + 0.4 * math.sin(math.pi * step / 16)
                song.put(pluck(midi(top), 0.18, song.rng, bright=0.6, sustain=0.4, pick=0.15), bar, 0.25 * step,
                         (0.09 if step % 2 == 0 else 0.06) * swell, 0.35, 0.3)
        if 12 <= bar < 16:
            if bar == 12:
                song.put(gong(82.4, 5.0), bar, 0, 0.3, 0.0, 0.6)
            if bar == 15:
                for step in range(8):
                    taiko(song, bar, 2 + 0.25 * step, 0.25 + 0.06 * step, room=0.3, low=70)
        if 16 <= bar < 24 and bar % 2 == 0:
            for k, note in enumerate((89, 88, 84, 83)):
                song.put(bell(midi(note), 1.2, decay=3.0), bar, 1 + 0.5 * k, 0.05, -0.4, 0.6)
    for bar in range(0, 28, 4):
        gusts(song, bar, 4, 0.16 if 12 <= bar < 16 else 0.08, 250, 1500 if 12 <= bar < 16 else 1000, pan=-0.3 if bar % 8 else 0.3)
    first = [(64, 2), (65, 1), (64, 1), (62, 4), (64, 1), (65, 1), (67, 2), (65, 2), (64, 2)]
    line = first + [(71, 3), (69, 1), (67, 2), (65, 2), (67, 1), (65, 1), (64, 6)]
    high = first + [(76, 3), (77, 1), (76, 2), (74, 2), (72, 1), (71, 1), (69, 2), (64, 4)]
    song.melody(fl(song, breath=0.18), line, 4, 0.28, pan=-0.2, room=0.5)
    song.melody(fl(song, breath=0.18), high, 16, 0.26, pan=-0.2, room=0.5)
    song.melody(koto(song, bright=0.5), high, 16, 0.12, pan=0.25, room=0.35, shift=-12)
    return song.render(size=1.25)


def etude(name):
    """The Etudes (the crossings between two lands, a puzzle) : D mixolydian at 108, light and curious ; a pulse of wood ticking
    each beat, the mallet asking (a broken figure with rests), the koto answering by steps and an octave leap, sus chords over D."""
    song = Song(108, 24, seed(name))
    chords = ([50, 57, 62, 64], [48, 55, 60, 64], [52, 55, 59, 62], [48, 55, 60, 64], [47, 54, 57, 62], [45, 52, 55, 60],
              [43, 50, 55, 59], [45, 50, 52, 57])
    roots = (38, 38, 38, 38, 35, 33, 43, 45)
    for bar in range(24):
        k = bar % 8
        chord = chords[k]
        for beat in range(4):
            song.put(wood(1900 if beat % 2 == 0 else 1500, 0.06, song.rng, decay=80.0), bar, beat, 0.07 if beat == 0 else 0.05, 0.4, 0.15)
        figure = [0, None, 2, 3, None, 2, 1, None] if bar % 2 == 0 else [3, None, 2, None, 1, 2, None, 0]
        for step, index in enumerate(figure):
            if index is not None:
                song.put(mallet(midi(chord[index] + 12), 0.3, song.rng), bar, 0.5 * step, 0.13, -0.3, 0.3)
        if bar >= 4:
            bass(song, roots[k], bar, [(0, 2.5), (2.5, 1.5)], gain=0.3, sustain=1.4)
        if bar >= 12:
            pad(song, chord, bar, gain=0.025)
        if 12 <= bar < 16:
            for beat in (1.5, 3):
                song.put(bell(midi(chord[-1] + 24), 1.0, decay=3.5), bar, beat, 0.06, 0.2, 0.55)
        if bar >= 16 and bar % 2 == 1:
            shime(song, bar, 3.5, 0.08)
    answer = [(74, 0.5), (76, 0.5), (74, 1), (None, 1), (69, 1), (72, 0.5), (74, 0.5), (72, 1), (None, 1), (67, 1),
              (69, 0.5), (71, 0.5), (72, 0.5), (74, 0.5), (81, 1), (None, 1), (79, 0.5), (76, 0.5), (74, 2), (None, 1),
              (71, 0.5), (72, 0.5), (74, 1), (None, 1), (66, 1), (69, 0.5), (67, 0.5), (69, 1), (None, 1), (72, 1),
              (74, 0.5), (76, 0.5), (79, 1), (78, 1), (76, 1), (74, 2), (None, 2)]
    song.melody(koto(song, bright=0.7), answer, 4, 0.22, pan=0.2, room=0.35)
    song.melody(koto(song, bright=0.7), answer, 16, 0.2, pan=0.2, room=0.35)
    song.melody(fl(song), answer, 16, 0.16, pan=-0.2, room=0.45, shift=12, legato=0.8)
    return song.render()


def sketch(name):
    """The Croquis : a pencil sketch, G mixolydian at 60 ; the koto alone, a few notes and much space, a bell now and then, the hiss
    of a pencil, the mouth organ barely under (G, F, C over the pedal of G)."""
    song = Song(60, 20, seed(name))
    for bar in range(0, 20, 4):
        chord = ([55, 62, 67, 72], [53, 60, 65, 69], [48, 55, 62, 67], [55, 62, 65, 71], [55, 62, 67, 72])[bar // 4]
        pad(song, chord, bar, bars=4, gain=0.022, room=0.6)
        song.put(pluck(midi(43), 3.5, song.rng, bright=0.3, sustain=3.0, pick=0.05), bar, 0, 0.22, 0.0, 0.3)
    phrases = [[(74, 0.5), (72, 0.5), (74, 2)], [(71, 1), (72, 0.5), (67, 2.5)], [(79, 0.5), (77, 0.5), (74, 1), (72, 2)],
               [(69, 0.5), (71, 0.5), (72, 0.5), (74, 2.5)], [(86, 1), (84, 0.5), (79, 2.5)], [(77, 0.5), (76, 0.5), (74, 3)],
               [(67, 0.5), (74, 0.5), (79, 3)], [(72, 0.5), (71, 0.5), (69, 0.5), (67, 2.5)]]
    for k, bar in enumerate(range(1, 20, 2)):
        song.melody(koto(song, bright=0.8, sustain=1.6), phrases[k % len(phrases)], bar, 0.24, pan=0.15 if k % 2 else -0.15, room=0.45,
                    shift=12 if k == 4 else 0)
    for bar in range(20):
        if bar % 3 == 0:
            song.put(bell(midi(song.rng.choice((86, 91, 93, 98))), 2.0, decay=2.0), bar, song.rng.choice((1.5, 2.5, 3.0)), 0.05,
                     song.rng.uniform(-0.5, 0.5), 0.7)
        if bar % 2 == 0:
            for beat in sorted(song.rng.sample((0.5, 1.0, 1.25, 2.0, 3.25, 3.5), 2)):
                scratch(song, bar, beat, 0.025, song.rng.uniform(-0.4, 0.4))
    return song.render(size=1.3)


def beyond(name):
    """The Beyond (the unpainted lands past the borders) : wide and empty, 56 a minute ; the mouth organ held from far left to far
    right on open chords over D (sus2, B flat with an E over it, C, D with a G#), a flute far away, bells scattered, a little wind."""
    song = Song(56, 20, seed(name))
    dsus, bb11, csus, d4 = [38, 50, 57, 64, 69], [34, 46, 53, 57, 64], [36, 48, 55, 62, 67], [38, 50, 56, 57, 64]
    # (Its first bar, its chord, how many bars)
    plan = [(0, dsus, 4), (4, bb11, 2), (6, csus, 2), (8, d4, 1), (9, dsus, 3), (12, bb11, 2), (14, csus, 2), (16, d4, 1), (17, dsus, 3)]
    for first, chord, bars in plan:
        chord_at(song, chord, first, 0, 4 * bars, gain=0.045, room=0.7, width=0.85)
        song.put(sub(midi(chord[0]), bars * song.bar), first, 0, 0.12, 0.0, 0.0)
    for bar in range(20):
        chord = [c for first, c, bars in plan if first <= bar][-1]
        for _ in range(1 if bar < 2 else 2):
            note = song.rng.choice((81, 86, 88, 93, 92 if chord is d4 else 90))
            song.put(bell(midi(note), 2.5, decay=1.6), bar, song.rng.choice((0.5, 1.5, 2.5, 3.0)), 0.04, song.rng.uniform(-0.8, 0.8), 0.8)
    call = [(69, 4), (68, 2), (69, 2), (None, 4), (76, 3), (74, 1), (69, 4), (None, 4), (64, 2), (62, 2), (57, 4)]
    reply = [(74, 3), (76, 1), (81, 4), (None, 4), (80, 2), (81, 2), (76, 4), (None, 4), (69, 2), (64, 2), (62, 4)]
    song.melody(far(song), call, 2, 0.18, pan=-0.45, room=0.9)
    song.melody(far(song, cut=1900), reply, 10, 0.17, pan=0.45, room=0.9)
    song.put(wind(song.length, song.rng, 400, 900, q=0.7, path=lambda u: 0.5 - 0.5 * math.cos(TAU * 3 * u)), 0, 0, 0.05, 0.0, 0.5)
    return song.render(size=1.5)


# The white tower : its chords (the root first) and the ostinato on them
WHITE = {"Dm": [38, 45, 50, 53, 57], "Bb": [34, 46, 50, 53, 58], "C": [36, 48, 52, 55, 60], "A": [33, 45, 49, 52, 57],
         "D": [38, 45, 50, 54, 57], "G": [43, 50, 55, 59, 62], "D/F#": [42, 50, 54, 57, 62], "Esus": [40, 52, 57, 59, 64],
         "G/D": [38, 50, 55, 59, 62], "A/D": [38, 49, 52, 57, 64]}


def white(name):
    """The white tower, the last fight : D minor at 126, grand and solemn (the boss's drone, its ostinato and its drums, a gong) ;
    the middle opens on B flat, C and D major, and the last part resolves in D major (D, G, A over D, B flat, C, D : the flat seventh
    of the author's modes, bright), bells falling ; then the minor again."""
    song = Song(126, 40, seed(name))
    harmony = {"intro": ["Dm"] * 4, "A": ["Dm", "Dm", "Bb", "Bb", "C", "C", "A", "A"],
               "B": ["Bb", "C", "D", "D", "G", "D/F#", "Esus", "A"], "break": ["Dm"] * 4, "A2": ["Dm", "Dm", "Bb", "Bb", "C", "C", "A", "A"],
               "C": ["D", "G/D", "A/D", "D", "Bb", "C", "D", "D"]}
    a = [(62, 2), (64, 1), (65, 1), (69, 4), (67, 2), (65, 1), (64, 1), (65, 4), (70, 2), (69, 1), (67, 1), (69, 2), (74, 2),
         (72, 1), (70, 1), (69, 1), (67, 1), (69, 4)]
    b = [(74, 2), (77, 2), (79, 2), (76, 2), (78, 4), (81, 2), (78, 1), (76, 1), (74, 2), (79, 2), (78, 3), (76, 1), (76, 2), (74, 1),
         (71, 1), (73, 4)]
    c = [(74, 2), (78, 2), (79, 2), (83, 2), (81, 3), (79, 1), (78, 4), (77, 2), (74, 2), (76, 2), (79, 2), (81, 4), (86, 4)]
    bar = 0
    for section in ("intro", "A", "B", "break", "A2", "C"):
        start = bar
        for k, name_ in enumerate(harmony[section]):
            chord = WHITE[name_]
            root = chord[0]
            third = chord[3] - 12 if name_ != "Esus" else chord[2] - 12
            pad(song, chord[1:], bar, gain=0.04 if section != "C" else 0.05, room=0.45)
            if section != "break":
                ostinato = [root, root + 7, root + 12, root + 7, third, root + 12, root + 7, root + 12]
                for step, note in enumerate(ostinato):
                    song.put(pluck(midi(note), 0.35, song.rng, bright=0.5, sustain=0.7, pick=0.2), bar, 0.5 * step, 0.26, 0.0, 0.1)
                song.put(sub(midi(root), song.bar), bar, 0, 0.14, 0.0, 0.0)
            if section == "intro":
                if k == 0:
                    song.put(gong(73.4, 5.0), bar, 0, 0.35, 0.0, 0.5)
                taiko(song, bar, 0, 0.5 + 0.1 * k, room=0.5, low=68)
                if k == 3:
                    for step in range(8):
                        taiko(song, bar, 2 + 0.25 * step, 0.25 + 0.06 * step, room=0.3, low=78)
            elif section == "break":
                taiko(song, bar, 0, 0.85, room=0.5, low=68)
                taiko(song, bar, 1.5, 0.5, room=0.5, low=68)
                taiko(song, bar, 2, 0.7, room=0.5, low=68)
                for step in range(8):
                    song.put(bell(midi(chord[1 + step % 4] + 36), 0.6, decay=5.0), bar, 0.5 * step, 0.035, -0.3 + 0.1 * step, 0.5)
                if k == 0:
                    song.put(gong(73.4, 5.0), bar, 0, 0.35, 0.0, 0.5)
                if k == 3:
                    for step in range(8):
                        taiko(song, bar, 2 + 0.25 * step, 0.3 + 0.07 * step, room=0.3, low=80)
            else:
                taiko(song, bar, 0, 0.9, room=0.35, low=68)
                taiko(song, bar, 2, 0.7, room=0.35, low=68)
                if section in ("B", "C"):
                    taiko(song, bar, 3.5, 0.4, room=0.35, low=74)
                clap(song, bar, 1, 0.12)
                clap(song, bar, 3, 0.14)
                for step in range(8):
                    shime(song, bar, 0.5 * step, 0.1 if step % 2 else 0.06)
                if section in ("B", "C"):
                    for step in range(8):
                        note = (chord[1:] + [chord[2] + 12])[[0, 2, 1, 3, 4, 3, 2, 1][step]] + 12
                        song.put(pluck(midi(note), 0.5, song.rng, sustain=0.8), bar, 0.5 * step, 0.1, 0.35, 0.3)
                if section == "C" and k % 2 == 0:
                    for j, note in enumerate(sorted(chord[1:], reverse=True)):
                        song.put(bell(midi(note + 24), 1.6, decay=2.2), bar, 0.5 * j, 0.08 - 0.012 * j, 0.4, 0.55)
            bar += 1
        if section in ("A", "A2"):
            song.melody(fl(song, breath=0.14), a, start, 0.3, pan=-0.15, room=0.45)
            if section == "A2":
                song.melody(koto(song, bright=0.7), a, start, 0.14, pan=0.25, room=0.3, shift=12)
                song.melody(bl(2.2), a, start, 0.04, pan=0.4, room=0.5, shift=24)
        if section == "B":
            song.melody(fl(song, breath=0.14), b, start, 0.3, pan=-0.15, room=0.45)
        if section == "C":
            song.melody(fl(song, breath=0.12), c, start, 0.32, pan=-0.15, room=0.5)
            song.melody(koto(song, bright=0.7), c, start, 0.12, pan=0.25, room=0.3, shift=-12)
    return song.render(size=1.25)


def ending(name):
    """The credits : the harmony of the title again (G mixolydian, its chords, its pedal, its falling bells, the koto turning and the
    flute of its second part), 72 a minute, built up : the bells alone, the koto and the bass, the flute with the drums far away, the
    full part on A minor 7, D minor 7, F, G sus, and G resolved, held ; it joins its start."""
    song = Song(72, 26, seed(name))
    chords = [G, GSUS, G, GSUS] + [G, G, CG, G, EM7, DM7, C, F] + [G, GSUS, C, C, AM7, DM7, F, GSUS] + [AM7, DM7, F, GSUS] + [G, G]
    for bar, chord in enumerate(chords):
        full = 20 <= bar < 24
        pad(song, chord, bar, gain=0.02 if bar < 4 else 0.035 if bar < 20 else 0.045)
        if bar >= 4:
            bass(song, ROOT[id(chord)], bar, [(0, 4)] if bar < 12 or bar >= 24 else [(0, 2.5), (2.5, 1.5)], gain=0.4, sustain=3.0)
        for k, note in enumerate(FALLS[id(chord)]):
            song.put(bell(midi(note), 1.6, decay=2.2), bar, 0.5 * k, (0.12 if full else 0.1) - 0.015 * k, 0.4, 0.55)
        if 12 <= bar < 24:
            taiko(song, bar, 0, 0.3 if bar < 20 else 0.5, room=0.5, low=72)
            shime(song, bar, 3.5, 0.08)
            if bar >= 16:
                shime(song, bar, 1.5, 0.06)
        if bar >= 16 and bar < 24:
            base = chord[0] + 12
            for step, interval in enumerate((0, 7, 12, 14, 12, 7, 5, 7)):
                song.put(pluck(midi(base + interval), 0.6, song.rng, sustain=0.8, bright=0.55), bar, 0.5 * step, 0.1, 0.3, 0.3)
        if bar == 23:
            for step in range(8):
                taiko(song, bar, 2 + 0.25 * step, 0.2 + 0.05 * step, room=0.35, low=78)
        if bar == 24:
            song.put(gong(98.0, 5.0), bar, 0, 0.25, 0.0, 0.6)
    for bar in range(4, 12):
        song.melody(koto(song), TURN_C if chords[bar] in (CG, C, AM7) else TURN, bar, 0.2, pan=-0.3, room=0.35)
    song.melody(fl(song), SECOND, 12, 0.3, pan=-0.2, room=0.45)
    song.melody(koto(song, bright=0.7), SECOND[:10], 16, 0.12, pan=0.3, room=0.35, shift=-12)
    climax = [(76, 1), (79, 1), (81, 2), (84, 2), (81, 1), (77, 1), (81, 2), (84, 1), (86, 1), (84, 2), (86, 2), (83, 4), (79, 4)]
    song.melody(fl(song), climax, 20, 0.32, pan=-0.2, room=0.5)
    song.melody(bl(2.0), climax[:10], 20, 0.06, pan=0.35, room=0.6, shift=12)
    song.melody(koto(song), [(79, 1), (74, 1), (71, 2), (67, 4)], 24, 0.18, pan=0.2)
    return song.render()


def guardian(name):
    """The guardians of the small dungeons : the boss shorter and faster (E minor at 164) ; the same drone and ostinato (E E E' E D E
    B flat B), its flute crying around D, E and D#, the drums denser."""
    song = Song(164, 32, seed(name))
    ostinato = [40, 40, 52, 40, 50, 40, 46, 47]
    harmony = {"intro": ["Em"] * 4, "A": ["Em"] * 8, "B": ["C", "C", "D", "D#", "Em", "Em", "C", "B"], "break": ["Em"] * 4,
               "A2": ["Em"] * 8}
    drone = {"Em": [40, 47, 52, 55], "C": [36, 43, 52, 55], "D": [38, 45, 54, 57], "D#": [39, 46, 54, 57], "B": [35, 47, 51, 54]}
    shift = {"Em": 0, "C": -4, "D": -2, "D#": -1, "B": -5}
    bar = 0
    for section in ("intro", "A", "B", "break", "A2"):
        start = bar
        for k, chord in enumerate(harmony[section]):
            pad(song, drone[chord], bar, gain=0.045, room=0.4)
            if section != "break":
                for step, note in enumerate(ostinato):
                    song.put(pluck(midi(note + shift[chord]), 0.3, song.rng, bright=0.5, sustain=0.6, pick=0.2), bar, 0.5 * step, 0.3, 0.0, 0.1)
            if section == "intro":
                taiko(song, bar, 0, 0.5 + 0.1 * k, room=0.5, low=72)
                taiko(song, bar, 2, 0.35 + 0.1 * k, room=0.5, low=72)
                for step in range(8 if k < 2 else 16):
                    shime(song, bar, step * (0.5 if k < 2 else 0.25), 0.05 + 0.025 * k)
            elif section == "break":
                taiko(song, bar, 0, 0.85, room=0.45, low=72)
                taiko(song, bar, 0.75, 0.5, room=0.45, low=72)
                taiko(song, bar, 2, 0.7, room=0.45, low=72)
                clap(song, bar, 3, 0.16)
                if k == 0:
                    song.put(gong(123.5, 4.0), bar, 0, 0.3, 0.0, 0.5)
                if k == 3:
                    for step in range(8):
                        taiko(song, bar, 2 + 0.25 * step, 0.3 + 0.07 * step, room=0.3, low=82)
            else:
                taiko(song, bar, 0, 0.9, room=0.35, low=72)
                taiko(song, bar, 1.5, 0.5, room=0.35, low=72)
                taiko(song, bar, 2, 0.75, room=0.35, low=72)
                taiko(song, bar, 3.5, 0.45, room=0.35, low=78)
                clap(song, bar, 1, 0.12)
                clap(song, bar, 3, 0.16)
                for step in range(16):
                    shime(song, bar, 0.25 * step, 0.1 if step % 4 == 2 else 0.05)
                if section == "B" and k % 2 == 1:
                    for beat in (0, 1.5, 3):
                        for note in drone[chord][1:]:
                            song.put(bell(midi(note + 36), 0.8, decay=4.0), bar, beat, 0.03, 0.35, 0.5)
            bar += 1
        if section in ("A", "A2"):
            song.melody(fl(song, breath=0.16), ABYSS_A, start, 0.3, pan=-0.15, room=0.45, shift=2)
            if section == "A2":
                song.melody(koto(song, bright=0.7), ABYSS_A, start, 0.14, pan=0.25, room=0.3, shift=-10)
        if section == "B":
            song.melody(fl(song, breath=0.16), ABYSS_B, start, 0.3, pan=-0.15, room=0.45, shift=2)
    return song.render(size=1.2)


# --- The dungeons : one motif, a kind each ------------------------------------------------------------------------------------------

# The motif of the dungeons, in degrees of the mode of each : the call (it turns around the tonic, leaps an octave, falls by the
# flat seventh) and its answer (down by steps to the tonic), two bars each
CALL = [(0, 1), (1, 0.5), (0, 0.5), (-1, 1), (0, 1), (7, 2), (6, 1), (4, 1)]
ANSWER = [(3, 1), (2, 0.5), (3, 0.5), (4, 1), (2, 1), (1, 2), (0, 2)]


def anvil(song, bar, beat, gain=0.2, pan=0.3):
    """The hammer on the anvil : a hard knock, a metal ring over it."""
    song.put(wood(2400 + song.rng.uniform(-60, 60), 0.12, song.rng, decay=35.0), bar, beat, gain, pan, 0.3)
    song.put(bell(midi(song.rng.choice((93, 94))), 0.7, decay=8.0), bar, beat, gain * 0.35, pan, 0.4)


def crackle(song, bar, count_=5, gain=0.04):
    """The fire : sparks, short dry clicks at random."""
    for _ in range(count_):
        spark = envelope(highpass(noise(0.015, song.rng), 3000), 300.0, attack=0.0005)
        song.put(spark, bar, song.rng.uniform(0, 4), gain * song.rng.uniform(0.4, 1.0), song.rng.uniform(-0.7, 0.7), 0.15)


def forge(name):
    """The forge (fire) : D phrygian at 120 (E flat over the pedal of D) ; the hammer on the anvil (ka, kan-kan), the bass grinding
    D-E flat, the fire crackling ; the motif on the flute, then the koto and the bells ; a break of taiko and gong."""
    song = Song(120, 28, seed(name))
    mode, root = PHRYGIAN, 62
    for bar in range(28):
        section = "intro" if bar < 4 else "A" if bar < 12 else "break" if bar < 16 else "A2" if bar < 24 else "out"
        top = [50, 57, 62, 63] if bar % 4 == 2 else [50, 57, 62, 65] if bar % 4 == 3 else [50, 57, 62, 64 if bar % 2 else 60]
        pad(song, top, bar, gain=0.03 if section in ("intro", "out") else 0.04, room=0.4)
        crackle(song, bar, 6 if section == "break" else 4)
        anvil(song, bar, 0, 0.2)
        anvil(song, bar, 1.5, 0.13)
        anvil(song, bar, 2, 0.16)
        if section != "break":
            for step, note in enumerate((38, 38, 39, 38, 38, 50, 39, 36)):
                song.put(pluck(midi(note), 0.3, song.rng, bright=0.4, sustain=0.6, pick=0.2), bar, 0.5 * step, 0.3, 0.0, 0.1)
            song.put(sub(midi(38), song.bar), bar, 0, 0.12, 0.0, 0.0)
        if section in ("A", "A2"):
            taiko(song, bar, 0, 0.7, room=0.35, low=70)
            taiko(song, bar, 2.5, 0.45, room=0.35, low=70)
            for step in range(8):
                shime(song, bar, 0.5 * step, 0.08 if step % 2 else 0.04)
        elif section == "break":
            taiko(song, bar, 0, 0.8, room=0.5, low=66)
            taiko(song, bar, 0.75, 0.5, room=0.5, low=66)
            taiko(song, bar, 2, 0.65, room=0.5, low=66)
            if bar == 12:
                song.put(gong(73.4, 4.5), bar, 0, 0.3, 0.0, 0.5)
            if bar == 15:
                for step in range(8):
                    taiko(song, bar, 2 + 0.25 * step, 0.25 + 0.07 * step, room=0.3, low=80)
        else:
            taiko(song, bar, 0, 0.45, room=0.45, low=66)
    motif = in_mode(mode, root, CALL + ANSWER + CALL) + in_mode(mode, root, ANSWER[:-1]) + [(degree(mode, root, -1), 1), (root, 1)]
    song.melody(fl(song, breath=0.16), motif, 4, 0.28, pan=-0.2, room=0.45)
    song.melody(koto(song, bright=0.6), motif, 16, 0.2, pan=0.25, room=0.3)
    song.melody(fl(song, breath=0.16), motif, 16, 0.22, pan=-0.2, room=0.45, shift=12)
    song.melody(bl(3.0), motif[:8], 20, 0.05, pan=0.4, room=0.5, shift=24)
    return song.render(size=1.1)


def atelier(name):
    """The painter's workshop : G mixolydian at 116, playful ; the bass and the chords plucked on and off the beat, wood blocks, the
    motif bright and short on the koto, the mallet answering it a bar later, the flute in the middle part with a shaker."""
    song = Song(116, 28, seed(name))
    mode, root = MIXOLYDIAN, 67
    chords = ([55, 59, 62], [52, 55, 60], [53, 57, 60], [55, 59, 62], [52, 55, 59], [57, 60, 64], [53, 57, 60], [50, 53, 57])
    roots = (43, 36, 41, 43, 40, 45, 41, 38)
    for bar in range(28):
        k = bar % 8
        chord = chords[k]
        song.put(pluck(midi(roots[k]), 0.4, song.rng, bright=0.45, sustain=0.6, pick=0.15), bar, 0, 0.32, 0.0, 0.1)
        song.put(pluck(midi(roots[k] + 7), 0.4, song.rng, bright=0.45, sustain=0.6, pick=0.15), bar, 2, 0.26, 0.0, 0.1)
        for beat in (0.5, 1.5, 2.5, 3.5):
            for j, note in enumerate(chord):
                song.put(pluck(midi(note + 12), 0.25, song.rng, bright=0.5, sustain=0.35, pick=0.1), bar, beat + 0.01 * j, 0.06, 0.35, 0.2)
        song.put(wood(1400 if bar % 2 else 1700, 0.08, song.rng, decay=60.0), bar, 3, 0.1, -0.35, 0.25)
        if bar % 4 == 3:
            song.put(wood(2100, 0.06, song.rng, decay=70.0), bar, 3.5, 0.08, -0.35, 0.25)
        if 12 <= bar < 20:
            for step in range(8):
                song.put(shaker(song.rng), bar, 0.5 * step, 0.04 if step % 2 else 0.025, -0.3, 0.1)
            pad(song, chord, bar, gain=0.02)
    motif = in_mode(mode, root, CALL + ANSWER)
    for start in (4, 20):
        song.melody(koto(song, bright=0.8), motif, start, 0.24, pan=0.2, room=0.3, legato=0.55)
        song.melody(ml(song), motif, start + 4, 0.14, pan=-0.25, room=0.3, shift=12)
    middle = in_mode(mode, root, [(4, 1), (5, 0.5), (4, 0.5), (2, 1), (None, 1), (3, 0.5), (4, 0.5), (3, 1), (1, 2), (2, 1), (3, 0.5),
                                  (2, 0.5), (0, 1), (7, 1), (6, 1), (4, 1), (3, 2), (4, 1), (5, 0.5), (4, 0.5), (2, 1), (None, 1),
                                  (3, 0.5), (4, 0.5), (6, 1), (7, 2), (6, 1), (4, 1), (2, 1), (1, 1), (0, 2), (None, 2)])
    song.melody(fl(song), middle, 12, 0.24, pan=-0.2, room=0.4, legato=0.8)
    song.melody(koto(song, bright=0.8), [(n, b) for n, b in in_mode(mode, root, CALL)], 12, 0.12, pan=0.3, room=0.3, shift=-12, legato=0.5)
    return song.render()


def fleche(name):
    """The tower : A dorian at 100 ; the chords rising each bar (A minor, B minor, C, D), the koto running up two octaves, the wind
    climbing with them ; the motif sequenced, each time a step higher ; the full part an octave up."""
    song = Song(100, 28, seed(name))
    mode, root = DORIAN, 57
    chords = ([45, 52, 57, 60], [47, 54, 59, 62], [48, 55, 60, 64], [50, 57, 62, 66], [52, 59, 64, 67], [54, 57, 62, 66],
              [55, 62, 67, 71], [45, 52, 57, 62])
    for bar in range(28):
        k = bar % 8 if 4 <= bar < 24 else bar % 4
        chord = chords[k]
        section = "intro" if bar < 4 else "A" if bar < 12 else "break" if bar < 16 else "A2" if bar < 24 else "out"
        pad(song, chord, bar, gain=0.035 if section != "break" else 0.045, room=0.5)
        bass(song, chord[0] - 12, bar, [(0, 3), (3, 1)], gain=0.32, sustain=2.0)
        if section != "break":
            run = [chord[0], chord[1], chord[2], chord[3], chord[0] + 12, chord[1] + 12, chord[2] + 12, chord[3] + 12]
            for step, note in enumerate(run):
                song.put(pluck(midi(note + 12), 0.5, song.rng, bright=0.6, sustain=0.7), bar, 0.5 * step, 0.07 + 0.01 * step, 0.35 - 0.1 * (step % 3), 0.35)
        else:
            for step in range(8):
                song.put(bell(midi(chord[step % 4] + 24 + 12 * (step // 4)), 0.9, decay=3.5), bar, 0.5 * step, 0.05, -0.4 + 0.1 * step, 0.6)
        if section in ("A", "A2"):
            taiko(song, bar, 0, 0.5, room=0.4, low=74)
            for step in (1, 3, 5, 7):
                shime(song, bar, 0.5 * step, 0.07)
    for bar in range(0, 28, 4):
        gusts(song, bar, 4, 0.08 if 12 <= bar < 16 else 0.05, 400, 2200, pan=0.3 if bar % 8 else -0.3)
    for j, start in enumerate((4, 8)):
        song.melody(fl(song), in_mode(mode, root + 12, CALL), start, 0.28, pan=-0.2, room=0.45, shift=2 * j)
        song.melody(fl(song), in_mode(mode, root + 12, ANSWER), start + 2, 0.28, pan=-0.2, room=0.45, shift=2 * j)
    for j, start in enumerate((16, 20)):
        song.melody(fl(song), in_mode(mode, root + 12, CALL), start, 0.26, pan=-0.2, room=0.45, shift=12 + 2 * j)
        song.melody(fl(song), in_mode(mode, root + 12, ANSWER), start + 2, 0.26, pan=-0.2, room=0.45, shift=12 + 2 * j)
        song.melody(koto(song, bright=0.7), in_mode(mode, root + 12, CALL + ANSWER), start, 0.12, pan=0.25, room=0.3, shift=2 * j)
    return song.render(size=1.3)


def glace(name):
    """The ice : E aeolian at 66, cold and sparse ; the mouth organ high and thin, ice glinting (tiny bells at random), the motif on
    bells slowly, then on the koto low with the bells answering an octave up."""
    song = Song(66, 20, seed(name))
    mode, root = AEOLIAN, 64
    chords = ([52, 59, 66, 67], [48, 55, 59, 64], [45, 52, 59, 60], [47, 54, 59, 64])
    for bar in range(20):
        if bar % 2 == 0:
            chord = chords[(bar // 2) % 4]
            pad(song, [n + 12 for n in chord[1:]], bar, bars=2, gain=0.03, room=0.7)
            song.put(sub(midi(chord[0] - 12), 2 * song.bar), bar, 0, 0.1, 0.0, 0.0)
        for _ in range(3):
            song.put(bell(midi(song.rng.choice((95, 98, 100, 102, 103))), 0.8, decay=6.0), bar, song.rng.uniform(0, 4), 0.035,
                     song.rng.uniform(-0.8, 0.8), 0.7)
    song.melody(bl(1.8), in_mode(mode, root + 12, CALL + ANSWER), 4, 0.16, pan=-0.2, room=0.6)
    song.melody(bl(1.8), in_mode(mode, root + 12, CALL + ANSWER), 6, 0.05, pan=0.4, room=0.7, shift=12)
    song.melody(koto(song, bright=0.5, sustain=1.8), in_mode(mode, root, CALL + ANSWER), 12, 0.22, pan=0.2, room=0.5)
    song.melody(bl(2.2), in_mode(mode, root + 12, CALL + ANSWER), 14, 0.08, pan=-0.35, room=0.7)
    return song.render(size=1.4)


def lac(name):
    """The frozen lake : A mixolydian at 60, slow ; the mallets rippling up and down the chords like water under the ice, a deep
    thud far away now and then (the ice), the motif twice as slow on the flute, bells at its end."""
    song = Song(60, 18, seed(name))
    mode, root = MIXOLYDIAN, 69
    chords = ([45, 52, 57, 59, 64], [43, 50, 55, 59, 62], [50, 54, 57, 62, 66], [52, 55, 59, 62, 67])
    for bar in range(18):
        chord = chords[(bar // 2) % 4]
        if bar % 2 == 0:
            pad(song, chord[1:], bar, bars=2, gain=0.03, room=0.6)
            song.put(sub(midi(45), 2 * song.bar), bar, 0, 0.12, 0.0, 0.0)
        tones = [n + 12 for n in chord[1:]] + [chord[1] + 24]
        for beat in range(4):
            order = tones if beat % 2 == 0 else tones[::-1]
            for step in range(4):
                note = order[step + (1 if beat % 2 else 0)]
                song.put(mallet(midi(note), 0.5, song.rng), bar, beat + 0.25 * step, 0.06 + (0.03 if step == 0 else 0),
                         math.sin(TAU * (bar * 4 + beat + 0.25 * step) / 16) * 0.6, 0.55)
        if bar % 4 == 1:
            taiko(song, bar, 2.5, 0.25, room=0.8, low=48)
    motif = in_mode(mode, root, CALL + ANSWER, slow=2.0)
    song.melody(fl(song, breath=0.15), motif, 6, 0.26, pan=-0.2, room=0.6)
    for k, note in enumerate((93, 88, 86, 81)):
        song.put(bell(midi(note), 2.0, decay=1.8), 14, 0.5 + k, 0.07, 0.3, 0.7)
    return song.render(size=1.4)


def hantee(name):
    """The haunted cave : D locrian at 64 (E flat, A flat) ; a drone of D and A flat, bells in pairs out of tune, a heart beating far
    away, the motif on a wavering flute bent from under, whispers of wind, the koto under it the second time."""
    song = Song(64, 20, seed(name))
    mode, root = LOCRIAN, 62
    for bar in range(20):
        if bar % 4 == 0:
            pad(song, [38, 44, 50, 56] if bar % 8 == 0 else [37, 44, 49, 55], bar, bars=4, gain=0.04, room=0.6)
        if bar % 2 == 0:
            taiko(song, bar, 0, 0.3, room=0.7, low=55)
            taiko(song, bar, 0.6, 0.2, room=0.7, low=52)
        for _ in range(2):
            note = song.rng.choice((86, 87, 92, 93, 98))
            beat = song.rng.choice((0.5, 1.5, 2.0, 3.0))
            pan = song.rng.uniform(-0.7, 0.7)
            song.put(bell(midi(note), 1.5, decay=2.8), bar, beat, 0.05, pan, 0.7)
            song.put(bell(midi(note + 0.45), 1.5, decay=2.8), bar, beat + 0.12, 0.035, -pan, 0.7)
    for bar in (12, 16):
        song.put(wind(4 * song.bar, song.rng, 500, 1600, q=2.5, path=lambda u: 0.5 - 0.5 * math.cos(TAU * 2 * u)), bar, 0, 0.06, 0.0, 0.7)
    motif = in_mode(mode, root + 12, CALL + ANSWER)
    song.melody(ghost(song), motif, 4, 0.26, pan=-0.2, room=0.7)
    song.melody(ghost(song), motif, 14, 0.22, pan=0.2, room=0.7, shift=-12)
    song.melody(koto(song, bright=0.45, sustain=1.6), in_mode(mode, root - 12, CALL + ANSWER), 14, 0.16, pan=-0.3, room=0.5)
    return song.render(size=1.4)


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


def lost(name):
    """A battle lost : the koto falling slowly in D minor, B flat then D minor held, a low bell."""
    song = jingle_song(72, 1, name)
    song.melody(koto(song, bright=0.45, sustain=1.8), [(74, 0.5), (72, 0.5), (69, 0.5), (65, 0.5), (62, 2)], 0, 0.3, pan=0.15, room=0.45)
    song.melody(fl(song, breath=0.2), [(None, 2), (65, 0.5), (62, 1.5)], 0, 0.16, pan=-0.2, room=0.5)
    chord_at(song, [46, 53, 58, 62], 0, 0, 2, gain=0.05, width=0.3)
    chord_at(song, [50, 57, 62, 65], 0, 2, 2, gain=0.05, width=0.3)
    song.put(bell(midi(62), 2.0, decay=2.0), 0, 2, 0.1, 0.0, 0.5)
    return song.render(loop=False)


def skill(name):
    """A skill learned : the mallet up by fourths, the koto on G and D, a bell."""
    song = jingle_song(132, 1, name)
    for k, note in enumerate((62, 67, 72, 74)):
        song.put(mallet(midi(note + 12), 0.4, song.rng), 0, k / 3.0, 0.3, -0.2 + 0.15 * k, 0.3)
    for note in (74, 79):
        song.put(pluck(midi(note), 1.5, song.rng, sustain=1.4), 0, 1.33, 0.22, 0.2, 0.35)
    song.put(bell(midi(91), 1.4, decay=2.5), 0, 1.33, 0.15, -0.2, 0.45)
    pad(song, [55, 62, 67, 72], 0, gain=0.045)
    return song.render(loop=False)


def envoy(name):
    """An envoy's task done : two wooden knocks, the flute up to D, a bell."""
    song = jingle_song(120, 1, name)
    for beat in (0, 0.5):
        song.put(wood(1100, 0.08, song.rng, decay=60.0), 0, beat, 0.22, -0.3, 0.2)
    song.melody(fl(song), [(74, 0.5), (76, 0.5), (79, 0.5), (86, 2.5)], 0, 0.32, pan=-0.15, legato=1.0)
    song.melody(koto(song), [(None, 1), (67, 0.5), (74, 2.5)], 0, 0.16, pan=0.25)
    song.put(bell(midi(91), 1.6, decay=2.2), 0, 1.5, 0.14, 0.3, 0.5)
    pad(song, [55, 62, 67, 71], 0, gain=0.045)
    return song.render(loop=False)


def envoy_all(name):
    """All the envoys done : the envoy's call grown, a taiko roll, the flute to the high G, the falling bells, G held."""
    song = jingle_song(112, 2, name)
    for beat in (0, 0.5):
        song.put(wood(1100, 0.08, song.rng, decay=60.0), 0, beat, 0.22, -0.3, 0.2)
    for step in range(8):
        taiko(song, 0, 2 + 0.25 * step, 0.2 + 0.06 * step, room=0.3, low=80)
    song.melody(fl(song), [(74, 0.5), (76, 0.5), (79, 0.5), (81, 0.5), (83, 1), (81, 0.5), (83, 0.5), (86, 4)], 0, 0.34, pan=-0.15,
                legato=1.0)
    song.melody(koto(song), [(67, 0.5), (71, 0.5), (74, 0.5), (79, 0.5), (78, 1), (74, 1), (79, 4)], 0, 0.16, pan=0.25)
    pad(song, [53, 60, 65, 69], 0, gain=0.04)
    pad(song, [43, 55, 62, 67, 71], 1, gain=0.06)
    taiko(song, 1, 0, 0.9)
    for k, note in enumerate((91, 86, 83, 79)):
        song.put(bell(midi(note), 1.8, decay=2.0), 1, 0.5 * k, 0.14 - 0.02 * k, 0.35, 0.55)
    return song.render(loop=False, longest=4.8)


def etude_solved(name):
    """An Etude solved : the ticking of its theme, its mallet figure turned up and resolved on D, the koto and a bell."""
    song = jingle_song(108, 1, name)
    for beat in (0, 0.5):
        song.put(wood(1900 if beat == 0 else 1500, 0.06, song.rng, decay=80.0), 0, beat, 0.12, 0.4, 0.15)
    for k, note in enumerate((69, 72, 74, 76, 78)):
        song.put(mallet(midi(note + 12), 0.4, song.rng), 0, 0.25 * k, 0.26, -0.25, 0.3)
    song.put(pluck(midi(74), 1.8, song.rng, sustain=1.6), 0, 1.5, 0.22, 0.2, 0.35)
    song.put(pluck(midi(81), 1.8, song.rng, sustain=1.6), 0, 1.5, 0.16, 0.2, 0.35)
    song.put(bell(midi(93), 1.6, decay=2.2), 0, 1.5, 0.13, -0.2, 0.5)
    chord_at(song, [50, 57, 62, 64], 0, 1.5, 2.5, gain=0.05)
    return song.render(loop=False)


def dungeon_done(name):
    """A dungeon finished : the motif of the dungeons, its call in G major (the octave leap held), a taiko, a gong far away, the bells
    falling."""
    song = jingle_song(100, 2, name)
    call = in_mode(MIXOLYDIAN, 67, [(0, 0.5), (1, 0.25), (0, 0.25), (-1, 0.5), (0, 0.5), (4, 0.5), (7, 3.5)])
    song.melody(fl(song), call, 0, 0.32, pan=-0.15, legato=1.0)
    song.melody(koto(song), call, 0, 0.14, pan=0.25, shift=-12)
    taiko(song, 0, 0, 0.5)
    taiko(song, 0, 2, 0.8)
    song.put(gong(98.0, 3.5), 0, 2, 0.18, 0.0, 0.5)
    pad(song, [53, 60, 65, 69], 0, gain=0.035)
    chord_at(song, [43, 55, 62, 67, 71], 0, 2, 6, gain=0.055)
    for k, note in enumerate(FALLS[id(G)]):
        song.put(bell(midi(note), 1.6, decay=2.2), 0, 2.5 + 0.5 * k, 0.12 - 0.015 * k, 0.4, 0.55)
    return song.render(loop=False, longest=4.8)


def masterpiece(name):
    """A masterpiece finished, the biggest : a taiko roll, the flute climbing over F to G, the gong, the full G of the title with its
    bells falling twice, the koto broken over it."""
    song = jingle_song(96, 2, name)
    for step in range(12):
        taiko(song, 0, 1 + 0.25 * step, 0.15 + 0.05 * step, room=0.3, low=78)
    song.melody(fl(song), [(67, 0.5), (69, 0.5), (71, 0.5), (74, 0.5), (77, 1), (76, 0.5), (77, 0.5), (79, 4)], 0, 0.34, pan=-0.15,
                legato=1.0)
    song.melody(fl(song), [(None, 4), (86, 4)], 0, 0.16, pan=0.3, legato=1.0)
    chord_at(song, [53, 60, 65, 69, 72], 0, 0, 4, gain=0.045)
    chord_at(song, [43, 55, 62, 67, 71, 74], 1, 0, 4, gain=0.06, width=0.8)
    taiko(song, 1, 0, 1.0)
    song.put(gong(98.0, 4.0), 1, 0, 0.3, 0.0, 0.5)
    for rep in range(2):
        for k, note in enumerate(FALLS[id(G)]):
            song.put(bell(midi(note + 12 * (1 - rep)), 1.6, decay=2.2), 1, 2 * rep + 0.33 * k, 0.11 - 0.015 * k, 0.4 - 0.8 * rep, 0.55)
    for step, interval in enumerate((0, 7, 12, 14, 12, 7, 12, 19)):
        song.put(pluck(midi(55 + interval), 0.8, song.rng, sustain=0.9, bright=0.6), 1, 0.5 * step, 0.12, 0.3, 0.3)
    return song.render(loop=False, longest=5.4)


def painted(name):
    """A region all painted : the wind of a brush sweeping up, the bells running up G (the scale of the title), the mouth organ
    swelling, one bell high."""
    song = jingle_song(80, 1, name)
    song.put(wind(1.6, song.rng, 500, 4000, q=1.0, swell=lambda u: math.sin(math.pi * u) ** 2), 0, 0, 0.3, 0.0, 0.4)
    for k, note in enumerate((67, 69, 71, 74, 76, 79, 81, 83, 86, 88, 91)):
        song.put(bell(midi(note + 12), 0.9, decay=3.5), 0, 0.15 * k, 0.07 + 0.004 * k, -0.6 + 0.12 * k, 0.5)
    chord_at(song, [55, 62, 67, 69, 74], 0, 0.5, 3.5, gain=0.055, width=0.8)
    song.put(bell(midi(98), 2.4, decay=1.6), 0, 1.75, 0.14, 0.2, 0.6)
    song.put(pluck(midi(67), 2.0, song.rng, sustain=2.0), 0, 1.75, 0.2, -0.2, 0.4)
    return song.render(loop=False)


def land(name):
    """A land entered for the first time : a low taiko, three bells calling (D, G, high D), open fifths of the mouth organ."""
    song = jingle_song(90, 1, name)
    taiko(song, 0, 0, 0.6, room=0.5, low=70)
    for k, note in enumerate((74, 79, 86)):
        song.put(bell(midi(note), 2.0, decay=1.8), 0, 0.75 * k, 0.16 + 0.03 * k, -0.3 + 0.3 * k, 0.6)
    chord_at(song, [43, 50, 55, 62], 0, 0, 4, gain=0.05, width=0.7)
    song.put(pluck(midi(62), 2.0, song.rng, sustain=2.0, bright=0.5), 0, 1.5, 0.16, 0.2, 0.4)
    return song.render(loop=False)


def carnet(name):
    """A new stage in the Carnet : a pencil stroke, two soft plucks (G, D), a small bell."""
    song = jingle_song(160, 1, name)
    scratch(song, 0, 0, 0.12, -0.2)
    song.put(pluck(midi(79), 1.0, song.rng, sustain=1.0, bright=0.75), 0, 0.5, 0.22, 0.15, 0.3)
    song.put(pluck(midi(86), 1.0, song.rng, sustain=1.0, bright=0.75), 0, 1.0, 0.2, 0.25, 0.3)
    song.put(bell(midi(98), 0.9, decay=3.5), 0, 1.0, 0.08, -0.2, 0.4)
    return song.render(loop=False)


def tint(name):
    """A new tint known : bells shimmering on a G with an A in it (a trill up high), the mouth organ swelling under them."""
    song = jingle_song(100, 1, name)
    for k in range(12):
        note = (86, 88, 91)[k % 3]
        song.put(bell(midi(note), 0.9, decay=4.0), 0, 0.2 * k, 0.07 + 0.004 * k, -0.5 + 0.09 * k, 0.55)
    chord_at(song, [55, 62, 67, 69, 74], 0, 0, 4, gain=0.05, width=0.7)
    song.put(bell(midi(91), 2.0, decay=1.8), 0, 2.5, 0.14, 0.0, 0.6)
    return song.render(loop=False)


def dab(name):
    """A new dab of the palette : a drop falling into water, a pluck and its fifth, a small bell."""
    song = jingle_song(150, 1, name)
    song.put(glide(1600, 700, 0.12, 30.0, attack=0.001, shape=0.06), 0, 0, 0.25, 0.0, 0.4)
    song.put(pluck(midi(74), 1.2, song.rng, sustain=1.2), 0, 0.5, 0.24, -0.15, 0.3)
    song.put(pluck(midi(81), 1.2, song.rng, sustain=1.2), 0, 1.0, 0.22, 0.15, 0.3)
    song.put(bell(midi(93), 1.0, decay=3.0), 0, 1.0, 0.1, 0.3, 0.45)
    return song.render(loop=False)



MUSICS = {
    "title": lambda: forest("title"),
    "tree": lambda: forest("tree", tree=True),
    "village": lambda: village("village"),
    "battle": lambda: battle("battle"),
    "champion": lambda: battle("champion", minor=True),
    "boss": lambda: abyss("boss"),
    "cave": lambda: abyss("cave", cave=True),
    "wild_strong": lambda: battle("wild_strong", strong=True),
    "guardian": lambda: guardian("guardian"),
    "storm": lambda: storm("storm"),
    "etude": lambda: etude("etude"),
    "sketch": lambda: sketch("sketch"),
    "beyond": lambda: beyond("beyond"),
    "white": lambda: white("white"),
    "ending": lambda: ending("ending"),
    "forge": lambda: forge("forge"),
    "atelier": lambda: atelier("atelier"),
    "fleche": lambda: fleche("fleche"),
    "glace": lambda: glace("glace"),
    "lac": lambda: lac("lac"),
    "hantee": lambda: hantee("hantee"),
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
    "lost": lambda: lost("lost"),
    "skill": lambda: skill("skill"),
    "envoy": lambda: envoy("envoy"),
    "envoy_all": lambda: envoy_all("envoy_all"),
    "etude": lambda: etude_solved("etude_solved"),
    "dungeon": lambda: dungeon_done("dungeon_done"),
    "masterpiece": lambda: masterpiece("masterpiece"),
    "painted": lambda: painted("painted"),
    "land": lambda: land("land"),
    "carnet": lambda: carnet("carnet"),
    "tint": lambda: tint("tint"),
    "dab": lambda: dab("dab"),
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
    jingles = os.path.join(args.out or os.path.join(root, "Music"), "Jingles")
    os.makedirs(jingles, exist_ok=True)
    # (A name can be both, "etude" : a music and a jingle ; "Jingles/<name>" the jingle only)
    for name, make, jingle in [(n, m, False) for n, m in MUSICS.items()] + [(n, m, True) for n, m in JINGLES.items()]:
        if args.names and name not in args.names and not (jingle and "Jingles/" + name in args.names):
            continue
        left, right = make()
        channels = loud([left, right], JINGLE_LEVEL if jingle else MUSIC_LEVEL)
        write(os.path.join(jingles if jingle else musics, name + ".ogg"), channels)
        print(f"{'Jingles/' if jingle else ''}{name}  {len(left) / RATE:.1f} s  {level(channels):.1f} dB", flush=True)


if __name__ == "__main__":
    sys.exit(main())
