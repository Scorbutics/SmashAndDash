#!/usr/bin/env python3
"""The base factions for the headless script tests (tests/fakes/test.factions.miniska, read by the fake Map.faction of
tests/fakes/game.map.miniska) : each key of each file of Data/World/factions, of the base and of the packs that come with the game
(Data/Packs/base.ini packs=), as the game reads them. python3 tests/fakes/factions.py --write after a change of one ; without it : checks
that the module is current (ctest -R sad_factions_fake)."""
import glob
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "tests", "fakes", "test.factions.miniska")


def layers():
    out = [ROOT]
    for line in open(os.path.join(ROOT, "Data", "Packs", "base.ini"), encoding="utf-8"):
        if line.startswith("packs="):
            out += [os.path.join(ROOT, p.strip()) for p in line[len("packs="):].split(",") if p.strip()]
    return out


def module():
    files = {}
    for layer in layers():
        for path in sorted(glob.glob(os.path.join(layer, "Data", "World", "factions", "*.ini"))):
            files[os.path.basename(path)] = path
    rows = []
    for name in sorted(files):
        pairs = []
        for line in open(files[name], encoding="utf-8"):
            line = line.rstrip("\r\n").rstrip(" ")
            if not line or line[0] in "#;" or "=" not in line:
                continue
            key, value = line.split("=", 1)
            if '"' in value:
                sys.exit(f"{files[name]} : {key} : a value of a faction holds no \" (a string of the scripts cannot)")
            pairs.append((key, value))
        number = next(v for k, v in pairs if k == "number")
        rows += [f'\t["{number}", "{k}", "{v}"]' for k, v in pairs]
    return ("# The base factions of the base and of the packs that come with the game, as the game reads them : made by tests/fakes/factions.py\n"
            "# (--write), never by hand. [number, key, value] each (Data/World/factions/<key>.ini)\n"
            "ENTRIES = [\n" + ",\n".join(rows) + "\n]\n")


if __name__ == "__main__":
    text = module()
    if "--write" in sys.argv:
        open(OUT, "w", encoding="utf-8").write(text)
        print(f"written {os.path.relpath(OUT, ROOT)}")
    elif not os.path.exists(OUT) or open(OUT, encoding="utf-8").read() != text:
        sys.exit("tests/fakes/test.factions.miniska is not the factions as they are : python3 tests/fakes/factions.py --write")
    else:
        print("the fake factions are current")
