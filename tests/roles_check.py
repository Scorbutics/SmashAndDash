#!/usr/bin/env python3
"""The roles of the species (Data/Roster/roles.miniska : the logic names a role, a pack its species) name species the game has.

- every species a role names has its data (Data/Monsters/<id>.ini), in the base or a pack laid over it ;
- the guardians of the lairs live out of the water (a lair is on dry ground : the rule of WorldState::waterOnly, its first type
  Eau and not "lives=both") ;
- every species a faction's file names (Data/World/factions/<key>.ini : starters=, champions=, hint=<id> ... ; Data/Roster/factions.miniska)
  has its data, in the layers or in the pack of that file ;
- the tables that go together have the same length (the hints and the starters hinted, the pages of the Carnet and their names,
  their keys), each table of the lairs at most 16 (worldgen LairPicks : picked exactly).

And the logic of the base names no species, only roles (the scripts of Levels, Data, tools/agent ; not the data files) : no verb that
takes a species given a number (Battle.start(25, ...), Carnet.see(150)...), no species compared with a number (monster == 19), no
list of numbers asked whether it holds a species ([98, 99].contains(monster)).

Usage : roles_check.py [<pack folder>...]   the packs laid over the base, the last on top (the roles of the top one)
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROLES = "Data/Roster/roles.miniska"
# The values that are not species
NOT_SPECIES = {"HINTS", "CARNET_NAMES", "CARNET_KEYS"}


def find(path, layers):
    for root in reversed(layers):
        if os.path.exists(os.path.join(root, path)):
            return os.path.join(root, path)
    return None


def roles(text):
    """The constants of the roles : name -> a number, or a list (of lists) of numbers or texts."""
    values = {}
    for line in text.split("\n"):
        m = re.match(r"^([A-Za-z_]\w*) = (.+)$", line)
        if not m:
            continue
        value = m.group(2).strip()
        try:
            values[m.group(1)] = eval(value, {"__builtins__": {}}, {})
        except Exception as e:
            values[m.group(1)] = e
    return values


def flat(value):
    if isinstance(value, list):
        for v in value:
            yield from flat(v)
    else:
        yield value


def monster(id_, layers):
    path = find(f"Data/Monsters/{id_}.ini", layers)
    if path is None:
        return None
    data, section = {}, ""
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if line.startswith("["):
                section = line[1:line.find("]")]
            elif "=" in line:
                key, value = line.split("=", 1)
                data[f"{section} {key.strip()}"] = value.strip()
    return data


def check(layers):
    path = find(ROLES, layers)
    if path is None:
        return [f"{ROLES} : not found"]
    values = roles(open(path, encoding="utf-8").read())
    errors = [f"{name} : not read ({v})" for name, v in values.items() if isinstance(v, Exception)]
    for name, value in values.items():
        if name in NOT_SPECIES or isinstance(value, Exception):
            continue
        ids = list(flat(value))
        if name == "SEASONAL":
            ids = [i for row in value for i in row[0::2]]
        for id_ in ids:
            if not isinstance(id_, int):
                errors.append(f"{name} : {id_!r} is not a species")
            elif monster(id_, layers) is None:
                errors.append(f"{name} : the species {id_} has no data (Data/Monsters/{id_}.ini)")
    for name in ("LAIR_CHAMPIONS", "LAIR_BOSSES"):
        tables = values.get(name, [])
        if len(tables) != 5:
            errors.append(f"{name} : a table for each kind of place (worldgen LairKinds : 5), {len(tables)}")
        for k, table in enumerate(tables):
            if not 1 <= len(table) <= 16:
                errors.append(f"{name}[{k}] : 1 to 16 species (worldgen LairPicks), {len(table)}")
            for id_ in table:
                data = monster(id_, layers) or {}
                if data.get("Description type1") == "water" and data.get("Description lives") != "both":
                    errors.append(f"{name}[{k}] : {id_} lives only in the water (a lair is on dry ground)")
    pairs = [("HINTED", "HINTS"), ("CARNET_PAGES", "CARNET_NAMES"), ("CARNET_PAGES", "CARNET_KEYS")]
    for a, b in pairs:
        if len(values.get(a, [])) != len(values.get(b, [])):
            errors.append(f"{a} ({len(values.get(a, []))}) and {b} ({len(values.get(b, []))}) : the same length")
    return errors


# The verbs whose first argument is a species
VERBS = r"(?:Battle\.(?:start|startGraded|startFrom|spawnWild|spawnGraded|guard|guardLair|ambush|land|emerge|drop|walkIn)|" \
        r"Carnet\.(?:see|stage|seen|caught)|Party\.(?:speciesOf|add[A-Z]\w*))"
NAMED = [re.compile(VERBS + r"\(\s*\d+\s*[,)]"),
         re.compile(r"\b(?:monster|species|opponent)\w*\s*(?:==|!=|<=|>=|<|>)\s*[1-9]\d*\b"),
         re.compile(r"\[\s*\d+(?:\s*,\s*\d+)*\s*\]\.contains\(\s*(?:monster|species)\w*\s*\)")]


def logic():
    """The lines of the scripts of the base that name a species by its number."""
    found = []
    folders = ["Levels", "Data", os.path.join("tools", "agent")]
    for folder in folders:
        for base, _, names in os.walk(os.path.join(ROOT, folder)):
            for name in names:
                path = os.path.join(base, name)
                if not name.endswith(".miniska") or os.path.relpath(path, ROOT) == ROLES:
                    continue
                with open(path, encoding="utf-8") as f:
                    for number, line in enumerate(f, 1):
                        code = line.split("#", 1)[0]
                        if any(r.search(code) for r in NAMED):
                            found.append(f"{os.path.relpath(path, ROOT)}:{number}: a species by its number (a role : {ROLES}) : {line.strip()[:100]}")
    return found


def factions(layers):
    """The species the files of the factions name (the base's, the packs that come with the game, the layers) have their data."""
    import glob
    errors = []
    roots = list(dict.fromkeys(layers + sorted(glob.glob(os.path.join(ROOT, "packs", "*")))))
    for root in roots:
        for path in sorted(glob.glob(os.path.join(root, "Data/World/factions/*.ini"))):
            for number, line in enumerate(open(path, encoding="utf-8"), 1):
                key, _, value = line.strip().partition("=")
                if key not in ("starters", "champions", "hint"):
                    continue
                ids = re.findall(r"\d+", value) if key != "hint" else re.findall(r"^\s*(\d+)\b", value)
                if key == "hint" and not ids:
                    errors.append(f"{os.path.relpath(path, ROOT)}:{number} : a hint begins with its species")
                for id_ in ids:
                    if monster(int(id_), layers + [root]) is None:
                        errors.append(f"{os.path.relpath(path, ROOT)}:{number} : {key} names the species {id_}, which has no data")
    return errors


def main():
    layers = [ROOT] + [os.path.abspath(p) for p in sys.argv[1:]]
    errors = check(layers) + factions(layers) + logic()
    for e in errors:
        print(e)
    print(f"roles : {'ok' if not errors else str(len(errors)) + ' wrong'} ({', '.join(os.path.relpath(l, ROOT) for l in layers)})")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
