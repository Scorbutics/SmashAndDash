"""The instruments of the sounds and the musics of the game (tools/assets/audio.py : the sounds ; tools/assets/music.py : the
musics, the jingles), in the look of the game, ink and watercolour : plucked strings (a koto, Karplus-Strong), a breathy flute
(a shakuhachi), bells, a mouth organ (a sho), drums (the big taiko, the small shime), wooden clappers (hyoshigi), the wind of a
brush stroke (filtered noise), a room (a reverberation). Pure Python (no numpy), mono lists of floats at RATE ; ffmpeg encodes the
.ogg. Nothing sampled : nothing to credit."""
import math
import os
import subprocess
import tempfile
import wave
from array import array

RATE = 32000
TAU = 2.0 * math.pi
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
    """A wooden knock (hyoshigi, the capture item on the ground) : two partials, a click."""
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


# --- A music in the making ---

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
