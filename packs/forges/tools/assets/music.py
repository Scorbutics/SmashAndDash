"""The music of the dungeons of the Forges, the sunken forge (the base's tools/assets/music.py loads it : register(base) -> {name: make}, written into this pack's Music/ ; which
plays where : its Data/Music/music.ini, merged with the base's)."""


def register(base):
    # (The instruments and the tools of the base's music.py, as if written there)
    globals().update({k: v for k, v in vars(base).items() if not k.startswith("__")})
    return {"forge": lambda: forge("forge")}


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
