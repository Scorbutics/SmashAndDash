#!/usr/bin/env python3
"""The packs hold together (src/src/Game/Packs/Packs.h : pack.ini, the base's Data/Packs/base.ini) : for the base and each pack of packs/ (and the samples of tests/packs/),
played over the base and the packs it requires (requires=, in their order), the last on top :

- each species it adds names skills that one of those layers has (Data/Skills/<key>.ini) : its own, the base's, a required pack's ;
  but those it says the game leaves out (pack.ini unplayed=<keys> : the game skips a skill with no file, as the baseline did) ;
- each skill it has shows a picture one of those layers has (Sprites/Fight/<id>.png, its [Description] id) ;
- a picture of skill it adds itself (Sprites/Fight/<id>.png in its folder, not one a layer under it has : that one it replaces) is one
  of its ids (sprites=) ;
- a skill it adds (a key no layer under it has) shows one of its own pictures, or one of a layer under it ;
- each word of the lexicon its texts use ({creature}, {skill.<key>}...) is one of the lexicons of those layers ;
- what it requires is a pack of packs/ ;
- each kind of peak a land's file names (PEAK "<kind>", Data/World/lands/*.miniska) is "snow" or brought by one of them
  (Data/World/peaks/<kind>.ini : a land whose pack is not in play has the snow, borders::SetLandSetup ; this catches a kind no pack has) ;
- a land pack (one with a land no layer under it has, Data/World/lands/<key>.miniska : packs::LandPacks) adds no item (a file no layer
  under it has) ; its species and its skills write their words plainly, no {word} of a lexicon : a world is made of some of them only
  (the Tomes, packs::Pick), one apart is laid for what its chromis are made of only (packs::UseWorld : its species, its skills, their
  pictures and cries, not its lexicon), so a chromis that crossed from a world where it was keeps all it is made of.

Usage : packs_check.py            exit 1 with each problem
"""
import configparser
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORD = re.compile(r"\{([A-Za-z][\w.]*)\}")
TEXTS = ("Data", "Levels")
# The files whose braces are not words of the lexicon : the lexicons ; the title, filled by the game ({save}, {map}...)
NOT_WORDS = ("lexicon.ini", "Data/Ui/title.ini")


def ranges(text):
    out = []
    for part in (text or "").split(","):
        part = part.strip()
        if not part:
            continue
        first, _, last = part.partition("-")
        try:
            out.append((int(first), int(last or first)))
        except ValueError:
            pass
    return out


def within(value, spans):
    return any(a <= value <= b for a, b in spans)


def ini(path):
    data = configparser.ConfigParser(strict=False, interpolation=None)
    data.optionxform = str
    with open(path, encoding="utf-8") as f:
        data.read_string(f.read())
    return data


class Pack:
    def __init__(self, root, ini_path):
        self.root = root
        data = ini(ini_path)
        section = data["Pack"] if data.has_section("Pack") else {}
        self.id = section.get("id", os.path.basename(root) or "base")
        self.species = ranges(section.get("species", ""))
        self.sprites = ranges(section.get("sprites", ""))
        self.requires = [r.strip() for r in section.get("requires", "").split(",") if r.strip()]
        self.unplayed = {u.strip() for u in section.get("unplayed", "").split(",") if u.strip()}

    def path(self, relative):
        return os.path.join(self.root, relative)


def packs():
    base = Pack(ROOT, os.path.join(ROOT, "Data/Packs/base.ini"))
    found = {"base": base}
    for ini_path in sorted(glob.glob(os.path.join(ROOT, "packs/*/pack.ini")) + glob.glob(os.path.join(ROOT, "tests/packs/*/pack.ini"))):
        pack = Pack(os.path.dirname(ini_path), ini_path)
        found[pack.id] = pack
    return base, found


def has(layers, relative):
    return any(os.path.exists(layer.path(relative)) for layer in layers)


def words(layers):
    known = set()
    for layer in layers:
        path = layer.path("Data/Ui/lexicon.ini")
        if os.path.exists(path):
            data = ini(path)
            if data.has_section("Words"):
                known |= set(data["Words"].keys())
    return known


def check(pack, base, found):
    problems = []
    layers = [base]
    for need in pack.requires:
        if need not in found:
            problems.append(f"{pack.id} requires {need}, no pack of packs/")
        elif found[need] not in layers:
            layers.append(found[need])
    if pack is not base:
        layers.append(pack)
    below = layers[:-1]
    # Its species : their skills
    for path in sorted(glob.glob(pack.path("Data/Monsters/*.ini"))):
        name = os.path.basename(path)[:-4]
        if not name.isdigit() or not within(int(name), pack.species):
            continue
        data = ini(path)
        if not data.has_section("Skills"):
            continue
        for key, value in data["Skills"].items():
            if key.endswith("_level"):
                continue
            relative = value.strip().lstrip("./")
            if os.path.basename(relative)[:-4] in pack.unplayed:
                continue
            if not has(layers, relative):
                problems.append(f"{pack.id} : the species {name} names the skill {value.strip()}, which none of {[l.id for l in layers]} has")
    # Its skills : their pictures
    for path in sorted(glob.glob(pack.path("Data/Skills/*.ini"))):
        key = os.path.basename(path)
        data = ini(path)
        picture = data.get("Description", "id", fallback=None)
        if picture is None:
            continue
        relative = f"Sprites/Fight/{picture.strip()}.png"
        if not has(layers, relative):
            problems.append(f"{pack.id} : the skill {key} shows the picture {relative}, which none of its layers has")
        elif pack is not base and not has(below, f"Data/Skills/{key}") and not has(below, relative) and not within(int(picture), pack.sprites):
            problems.append(f"{pack.id} : its skill {key} shows its picture {picture}, not one of its ids (sprites=)")
    # Its own pictures of skills
    for path in sorted(glob.glob(pack.path("Sprites/Fight/*.png"))):
        name = os.path.basename(path)[:-4]
        # (One a layer under it has too : it replaces it, its own look of that skill ; not an id it adds)
        if name.isdigit() and not within(int(name), pack.sprites) and not has(below, f"Sprites/Fight/{name}.png"):
            problems.append(f"{pack.id} : the picture of skill {name} is not one of its ids (sprites=)")
    # Its words
    known = words(layers)
    for folder in TEXTS:
        for path in sorted(glob.glob(pack.path(f"{folder}/**/*"), recursive=True)):
            if not path.endswith((".ini", ".miniska", ".txt")) or path.endswith(NOT_WORDS):
                continue
            with open(path, encoding="utf-8", errors="replace") as f:
                for word in set(WORD.findall(f.read())):
                    if word not in known:
                        problems.append(f"{pack.id} : {os.path.relpath(path, pack.root)} says {{{word}}}, a word no lexicon of its layers has")
    return problems


PEAK = re.compile(r'^PEAKS?\s*=\s*(.*)$', re.M)


def peaks(found):
    """The kinds of peak the lands name that no pack (nor the base) brings."""
    kinds = {os.path.basename(p)[:-4] for pack in found.values() for p in glob.glob(pack.path("Data/World/peaks/*.ini"))}
    problems = []
    for pack in found.values():
        for path in sorted(glob.glob(pack.path("Data/World/lands/*.miniska")) + glob.glob(pack.path("Data/World/lands.miniska"))):
            with open(path, encoding="utf-8") as f:
                for line in PEAK.findall(f.read()):
                    for kind in re.findall(r'"([^"]*)"', line):
                        if kind != "snow" and kind not in kinds:
                            problems.append(f"{pack.id} : {os.path.relpath(path, pack.root)} names the kind of peak {kind}, which no pack brings (Data/World/peaks/{kind}.ini)")
    return problems


def lands(pack, base, found):
    """A land pack adds nothing a chromis or a bag carries from one world to the next."""
    if pack is base:
        return []
    layers = [base] + [found[n] for n in pack.requires if n in found]
    own = {os.path.basename(p) for p in glob.glob(pack.path("Data/World/lands/*.miniska"))}
    if not any(not has(layers, f"Data/World/lands/{name}") for name in own):
        return []
    problems = []
    for path in sorted(glob.glob(pack.path("Data/Items/*.ini"))):
        relative = f"Data/Items/{os.path.basename(path)}"
        if not has(layers, relative):
            problems.append(f"{pack.id} : a land pack adds {relative}, which no layer under it has : a land pack adds no item (the Tomes)")
    for folder in ("Data/Monsters", "Data/Skills"):
        for path in sorted(glob.glob(pack.path(f"{folder}/*.ini"))):
            relative = f"{folder}/{os.path.basename(path)}"
            if has(layers, relative):
                continue
            with open(path, encoding="utf-8") as f:
                found = WORD.findall(f.read())
            if found:
                problems.append(f"{pack.id} : {relative} says {{{found[0]}}} : the species and skills of a land pack write their words plainly (laid apart of its world without its lexicon, the Tomes)")
    return problems


def main():
    base, found = packs()
    problems = []
    for pack in found.values():
        problems += check(pack, base, found)
        problems += lands(pack, base, found)
    problems += peaks(found)
    for problem in problems:
        print(problem)
    print(f"packs : {'ok' if not problems else str(len(problems)) + ' problems'} ({', '.join(found)})")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
