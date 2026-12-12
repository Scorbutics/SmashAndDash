#!/usr/bin/env python3
"""The puzzles of the rooms of every pack, solved without the game (SCRIPTING.md "The PC, the edges", the puzzles of the rooms) : for the
base and each pack (packs/*, tests/packs/* : a folder with a pack.ini), played over the base and the packs it requires (requires=, in
their order), each puzzle it adds (its Data/Dungeons/puzzles/<name>.ini) :

- its rules (Levels/puzzles/<name>.miniska) run : solution(seed) is not empty, for several seeds ; when they have check(seed, moves) : bool,
  the moves of solution(seed) solve layout(seed) by it (an independent replay of the rules) ;
- its room (Levels/puzzles/play/<name>.miniska) compiles against the functions of the game (the templates : what the game gives) ;
- its .ini has the keys the generator reads (spot) ;
- a theme of the layers (Data/Dungeons/<theme>.ini, puzzles=) names it : else it is never met ; a puzzle of a key (key=small|big) is not
  named : drawn in the rooms of the keys.

And its other scripts : its hooks of the regions (Data/World/regions/*.miniska, SCRIPTING.md "The hooks of the regions") compile with no function
of the game (pure : the generator runs them with no engine, in the web worker too), the scripts of its Levels and of its Data compile against
the templates, and a script of the game's data it replaces (Data/World/lands.miniska...) leaves the game's scripts that import it compiling ;
its structures (SCRIPTING.md "The structures of the packs") have their drawings, of their size, and their rooms ; its kinds of dungeons
their tileset and landmark, its abilities their script, sprite and tool ; its Etudes (Data/World/etudes.miniska) their rules and their drawings.

The scripts read as the game reads them : the packs laid over the base (skalang_check --layer). The base's own puzzles have their deeper
checks in tests/puzzles_test.miniska ; here only that they solve.

Usage : pack_puzzles.py <skalang_check> <bind directory>...    exit 1 with each problem
"""
import configparser
import glob
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SEEDS = {"base": 3}
PACK_SEEDS = 24
BASE_THEMES = ("atelier", "arbre", "forge", "grotte", "fleche", "glace", "nests")


def ini(path):
    data = configparser.ConfigParser(strict=False, interpolation=None)
    data.optionxform = str
    with open(path, encoding="utf-8") as f:
        data.read_string(f.read())
    return data


def packs():
    """{id : (its folder relative to ROOT, the ids it requires)}, the base included (folder "")."""
    found = {"base": ("", [])}
    for path in sorted(glob.glob(f"{ROOT}/packs/*/pack.ini") + glob.glob(f"{ROOT}/tests/packs/*/pack.ini")):
        section = ini(path)["Pack"]
        folder = os.path.relpath(os.path.dirname(path), ROOT)
        found[section.get("id", os.path.basename(folder))] = (folder, [r.strip() for r in section.get("requires", "").split(",") if r.strip()])
    return found


def built_in():
    """The packs that come with the game (Data/Packs/base.ini packs=), always laid first, in their order."""
    line = ini(f"{ROOT}/Data/Packs/base.ini")["Pack"].get("packs", "")
    return [f.strip().rstrip("/") for f in line.split(",") if f.strip()]


def layers(all_packs, pack):
    """The folders laid over the base for a pack : the packs that come with the game under it (up to itself, when it is one), what it
    requires, itself on top."""
    folder, requires = all_packs[pack]
    first = built_in()
    out = first[:first.index(folder)] if folder in first else first
    out = list(out)
    for required in requires:
        out += [f for f in layers(all_packs, required) if f not in out]
    return out + ([folder] if folder else [])


def structures(path):
    """The [Structure <name>] sections of a biomes.ini : {name : {key : value}}."""
    out, current = {}, None
    for line in open(path, encoding="utf-8"):
        line = line.strip()
        if line.startswith("["):
            name = line.strip("[]").strip()
            current = out.setdefault(name[len("Structure "):].strip(), {}) if name.startswith("Structure ") else None
        elif current is not None and "=" in line and not line.startswith(";"):
            key, value = line.split("=", 1)
            current[key.strip()] = value.strip()
    return out


def binds(directories):
    out = []
    for directory in directories:
        for template in sorted(glob.glob(f"{directory}/*.miniska")):
            out += ["--bind", f"{os.path.splitext(os.path.basename(template))[0]}={template}"]
    return out


def themes_naming(over):
    """The puzzles the themes name, read as the game reads them (the top layer that has the theme's file)."""
    named = set()
    files = {os.path.basename(p) for d in [""] + over for p in glob.glob(f"{ROOT}/{d}/Data/Dungeons/*.ini".replace("//", "/"))}
    for name in files - {"nests.ini"}:
        path = next((f"{ROOT}/{d}/Data/Dungeons/{name}" for d in reversed(over) if os.path.exists(f"{ROOT}/{d}/Data/Dungeons/{name}")), f"{ROOT}/Data/Dungeons/{name}")
        theme = ini(path)
        if theme.has_section("Theme"):
            named |= {p.strip() for p in theme["Theme"].get("puzzles", "").split(",") if p.strip()}
    return named


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    check, bind = sys.argv[1], binds(sys.argv[2:])
    wrong = []
    all_packs = packs()
    with tempfile.TemporaryDirectory() as work:
        for pack, (folder, _) in all_packs.items():
            over = layers(all_packs, pack)
            layer_args = [a for f in over for a in ("--layer", f)]
            named = themes_naming(over)
            seeds = SEEDS.get(pack, PACK_SEEDS)
            for path in sorted(glob.glob(f"{ROOT}/{folder}/Data/Dungeons/puzzles/*.ini".replace("//", "/"))):
                name = os.path.splitext(os.path.basename(path))[0]
                where = f"{pack} : the puzzle {name}"
                if not ini(path).has_section("Puzzle") or "spot" not in ini(path)["Puzzle"]:
                    wrong.append(f"{where} : no [Puzzle] spot= ({os.path.relpath(path, ROOT)})")
                key = ini(path)["Puzzle"].get("key", "") if ini(path).has_section("Puzzle") else ""
                if key and key not in ("small", "big"):
                    wrong.append(f"{where} : key={key} : small or big")
                if key and name in named:
                    wrong.append(f"{where} : a puzzle of a key (key={key}) named by a theme : it is drawn in the rooms of the keys")
                if not key and name not in named:
                    wrong.append(f"{where} : no theme names it (Data/Dungeons/<theme>.ini puzzles=)")
                rules = f"{ROOT}/{folder}/Levels/puzzles/{name}.miniska".replace("//", "/")
                play = f"{ROOT}/{folder}/Levels/puzzles/play/{name}.miniska".replace("//", "/")
                for need in (rules, play):
                    if not os.path.exists(need):
                        wrong.append(f"{where} : no {os.path.relpath(need, ROOT)}")
                if not os.path.exists(rules) or not os.path.exists(play):
                    continue
                checked = "\ncheck = function(" in "\n" + open(rules, encoding="utf-8").read()
                test = f"{work}/{pack}_{name}_test.miniska"
                with open(test, "w", encoding="utf-8") as f:
                    f.write(f'P = import "wd:Levels/puzzles/{name}"\nTest = import "bind:std.native.test"\n'
                            f'run = function(args: string[]) do\n'
                            f'\tfor(k = 1\n\t k <= {seeds}\n\t k = k + 1) do\n'
                            f'\t\tseed = k * 131\n\t\tmoves = P.solution(seed)\n'
                            f'\t\tTest.equal(((moves.size() > 0): string), "true", "{where}, seed " + (seed: string) + " : a solution")\n'
                            + (f'\t\tTest.equal((P.check(seed, moves): string), "true", "{where}, seed " + (seed: string) + " : its solution solves it (check)")\n' if checked else "")
                            + '\tend\nend\n')
                for args, what in (([test], "its rules"), ([play], "its room")):
                    run = ["--run"] if args == [test] else []
                    out = subprocess.run([check, *run, *bind, "--wd", ROOT, *layer_args, *args], capture_output=True, text=True, timeout=600)
                    if out.returncode:
                        wrong.append(f"{where} : {what} : {(out.stderr or out.stdout).strip()}")
                print(f"ok    {where}{' (check)' if checked else ''}" if not any(w.startswith(where + " :") for w in wrong) else f"FAIL  {where}", flush=True)
            if not folder:
                continue
            puzzles = {os.path.splitext(os.path.basename(p))[0] for p in glob.glob(f"{ROOT}/{folder}/Data/Dungeons/puzzles/*.ini")}
            others = [(p, ["--module", *bind], "a hook of the regions") for p in sorted(glob.glob(f"{ROOT}/{folder}/Data/World/regions/*.miniska"))]
            # (The data a pack replaces as scripts : Data/World/lands.miniska, the recipes... compiled against the templates)
            for path in sorted(glob.glob(f"{ROOT}/{folder}/Data/**/*.miniska", recursive=True)):
                if "/Data/World/regions/" in path:
                    continue
                kind = lambda script: bind if "\nrun = function(" in "\n" + open(script, encoding="utf-8").read() else ["--module", *bind]
                others.append((path, kind(path), "a script of its data"))
                # (One the base has, replaced : the base's scripts that import it, over the pack, still compile)
                relative = os.path.relpath(path, f"{ROOT}/{folder}")
                if os.path.exists(f"{ROOT}/{relative}"):
                    wanted = f'import "wd:{os.path.splitext(relative)[0]}"'
                    for user in sorted(glob.glob(f"{ROOT}/Levels/**/*.miniska", recursive=True) + glob.glob(f"{ROOT}/Data/**/*.miniska", recursive=True)):
                        if wanted in open(user, encoding="utf-8").read():
                            others.append((user, kind(user), f"a script of the game over its {relative} :"))
            for path in sorted(glob.glob(f"{ROOT}/{folder}/Levels/**/*.miniska", recursive=True)):
                relative = os.path.relpath(path, f"{ROOT}/{folder}/Levels/puzzles")
                if relative.startswith("..") or os.path.splitext(os.path.basename(path))[0] not in puzzles:
                    others.append((path, bind, "a script"))
            for path, binding, what in others:
                where = f"{pack} : {what} {os.path.relpath(path, ROOT)}"
                out = subprocess.run([check, *binding, "--wd", ROOT, *layer_args, path], capture_output=True, text=True, timeout=600)
                if out.returncode:
                    wrong.append(f"{where} : {(out.stderr or out.stdout).strip()}")
                print(f"ok    {where}" if not out.returncode else f"FAIL  {where}", flush=True)
            # Its structures ([Structure <name>] in its Data/World/biomes.ini) : their drawings, w x h blocks of 48 pixels ; their rooms
            biomes = f"{ROOT}/{folder}/Data/World/biomes.ini"
            if os.path.exists(biomes):
                from PIL import Image
                tops = [ROOT] + [f"{ROOT}/{f}" for f in layers(all_packs, pack)]
                for name, keys in structures(biomes).items():
                    where = f"{pack} : the structure {name}"
                    image = next((f"{t}/Resources/Worldgen/structures/{name}.png" for t in reversed(tops) if os.path.exists(f"{t}/Resources/Worldgen/structures/{name}.png")), None)
                    w, h = (int(v) for v in keys.get("size", "0 0").split())
                    room = keys.get("room", "")
                    if image is None:
                        problem = f"no Resources/Worldgen/structures/{name}.png"
                    elif Image.open(image).size != (w * 48, h * 48):
                        problem = f"its drawing is {Image.open(image).size}, size={w} {h} wants {(w * 48, h * 48)}"
                    elif room and not any(glob.glob(f"{t}/Resources/Worldgen/rooms/{room}_*.txt") for t in tops):
                        problem = f"no room template Resources/Worldgen/rooms/{room}_<n>.txt"
                    else:
                        problem = ""
                    if problem:
                        wrong.append(f"{where} : {problem}")
                    print(f"ok    {where}" if not problem else f"FAIL  {where}", flush=True)
            # Its kinds of dungeons (Data/Dungeons/<name>.ini but the base's : SCRIPTING.md "The kinds of the packs") : their tileset, their
            # landmark (and that of their small dungeons) ; its abilities (Data/Dungeons/abilities/<name>.ini) : their script, their sprite, their tool (the generator checks the rest)
            tops = [ROOT] + [f"{ROOT}/{f}" for f in layers(all_packs, pack)]
            found = lambda relative: any(os.path.exists(f"{t}/{relative}") for t in tops)
            for path in sorted(glob.glob(f"{ROOT}/{folder}/Data/Dungeons/*.ini")):
                name = os.path.splitext(os.path.basename(path))[0]
                if name in BASE_THEMES:
                    continue
                theme = ini(path)["Theme"] if ini(path).has_section("Theme") else {}
                chipset = theme.get("chipset", name)
                needs = [f"Resources/Dungeon/{chipset}.png", f"Menu/landmarks/{name}.png"]
                # (small= : its small dungeons have their own picture ; a tower of a pack may have its ground, <name>_ground.png, else the fleche's)
                if theme.get("small", "0").strip() not in ("", "0"):
                    needs.append(f"Menu/landmarks/{name}_petit.png")
                problem = ", ".join(f"no {n}" for n in needs if not found(n))
                if theme.get("like", "") not in ("atelier", "arbre", "forge", "grotte", "fleche"):
                    problem = (problem + ", " if problem else "") + "like= : atelier, arbre, forge, grotte or fleche"
                where = f"{pack} : the kind {name}"
                if problem:
                    wrong.append(f"{where} : {problem}")
                print(f"ok    {where}" if not problem else f"FAIL  {where}", flush=True)
            for path in sorted(glob.glob(f"{ROOT}/{folder}/Data/Dungeons/abilities/*.ini")):
                name = os.path.splitext(os.path.basename(path))[0]
                keys = ini(path)["Ability"] if ini(path).has_section("Ability") else {}
                needs = [f"Levels/abilities/{name}.miniska", f"Sprites/Charsets/pnj{keys.get('sprite', '?')}.png", f"Data/Items/{keys.get('tool', '?')}.ini"]
                problem = ", ".join(f"no {n}" for n in needs if not found(n))
                where = f"{pack} : the ability {name}"
                if problem:
                    wrong.append(f"{where} : {problem}")
                print(f"ok    {where}" if not problem else f"FAIL  {where}", flush=True)
            # Its Etudes (SCRIPTING.md "The Etudes") : each one its pairs name (Data/World/etudes.miniska, the top layer's, or its LANDS) has its rules
            # (Data/World/etudes/<name>.miniska ; cave : built in) ; each cell of its own rules its drawing (Resources/Etude/<drawing>.png)
            top = lambda relative: next((f"{t}/{relative}" for t in reversed(tops) if os.path.exists(f"{t}/{relative}")), None)
            pairs = top("Data/World/etudes.miniska")
            mine = sorted(glob.glob(f"{ROOT}/{folder}/Data/World/etudes/*.miniska"))
            if os.path.exists(f"{ROOT}/{folder}/Data/World/etudes.miniska") or mine:
                # (The pairs : the list of the top layer, "<key a> <key b> <name>" ; none : the LANDS of each Etude, its own here)
                named = re.findall(r'"\s*\w+\s+\w+\s+(\w+)\s*"', open(pairs, encoding="utf-8").read()) if pairs else []
                named += [os.path.splitext(os.path.basename(p))[0] for p in mine if re.search(r"^LANDS\s*=", open(p, encoding="utf-8").read(), re.M)]
                problem = ", ".join(f"no Data/World/etudes/{n}.miniska" for n in named if n != "cave" and not found(f"Data/World/etudes/{n}.miniska"))
                for path in mine:
                    text = open(path, encoding="utf-8").read()
                    cells = re.search(r"^CELLS\s*=\s*\[(.*)\]", text, re.M)
                    for line in re.findall(r'"([^"]*)"', cells.group(1)) if cells else []:
                        words = line.split()
                        if len(words) == 3 and words[1] != "obstacle" and not found(f"Resources/Etude/{words[2]}.png"):
                            problem = (problem + ", " if problem else "") + f"no Resources/Etude/{words[2]}.png ({os.path.basename(path)})"
                where = f"{pack} : its Etudes ({', '.join(named)})"
                if problem:
                    wrong.append(f"{where} : {problem}")
                print(f"ok    {where}" if not problem else f"FAIL  {where}", flush=True)
    for w in wrong:
        print(w)
    sys.exit(1 if wrong else 0)


if __name__ == "__main__":
    main()
