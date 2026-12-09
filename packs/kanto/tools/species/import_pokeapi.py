#!/usr/bin/env python3
"""packs/kanto/tools/species/import_pokeapi.py <folder of the CSV files> [--write] [--overwrite] : the species of the game from a dataset
given by the user (the CSV files of PokeAPI, data/v2/csv, kept out of the repository). Run it with python3 -I.
It writes in the pack (packs/kanto) and reads the skills and their sprites of the base under it.

Without --write : a preview, nothing is written. What it makes, for the species 1 .. 151 :
  Data/Monsters/<id>.ini   its names (French), types (those of the first generation), base statistics, capture rate, evolution,
                           moves. A file already there is kept, unless --overwrite
  Data/Skills/<move>.ini   the damaging moves they learn that the game does not have : from their type, power and class
  Data/Battle/spawns.ini   the official rates of the wild encounters (Yellow, else FireRed and LeafGreen) : the mean share of a species in the
                           places it is met (a hundredth of a percent), the lowest level, if only met in the water
The Pokedex texts of the dataset are not copied (a line from the kind of the species instead). Then it checks every file of
the pack's Data/Monsters and of the Data/Skills of both (--check : only that, exit 1 when there is one)."""
import argparse
import collections
import csv
import glob
import os
import re
import sys
import unicodedata

# The pack (its species, their sheets, the skills only they learn), over the base (the skills, their sprites)
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BASE = os.path.dirname(os.path.dirname(ROOT))


def layered(pattern):
    """The files of the base and of the pack that match, the pack's over the base's : name -> path."""
    return {os.path.basename(f): f for root in (BASE, ROOT) for f in sorted(glob.glob(root + "/" + pattern))}


def found(rel):
    return os.path.exists(f"{ROOT}/{rel}") or os.path.exists(f"{BASE}/{rel}")
LAST = 151
FRENCH = "5"
MOVES_FROM = "7"                          # FireRed / LeafGreen
# The reference of the encounters : Yellow, then FireRed and LeafGreen for a species it does not have, then Red and Blue
REFERENCES = (("yellow",), ("firered", "leafgreen"), ("red", "blue"))
MAX_MOVES = 14
NO_LEVEL = 30                             # an evolution by a stone or a trade
STARTERS, FOSSILS = set(range(1, 10)), {138, 139, 140, 141, 142}
# (Never outside : the caves, the dungeons)
CAVES = {41, 42}
# (The single Pokemon of a place are not encounters)
WALK = {"walk"}
WATER = {"surf", "old-rod", "good-rod", "super-rod"}
TYPES = {"Normal": "plain", "Feu": "fire", "Eau": "water", "Plante": "grass", "Électrik": "electric", "Glace": "ice", "Combat": "fight",
         "Poison": "poison", "Sol": "ground", "Vol": "flying", "Psy": "mind", "Insecte": "bug", "Roche": "rock", "Spectre": "ghost",
         "Dragon": "dragon", "Acier": "steel", "Fée": "fairy", "Ténèbres": "dark"}
# The sprite of a move by its type (Sprites/Fight/<id>.png)
SPRITES = {"fire": 7, "water": 10, "grass": 8, "electric": 5, "flying": 2, "poison": 12, "ground": 3, "rock": 3, "bug": 11,
           "dragon": 14, "ice": 10, "mind": 13, "ghost": 14}


def key(text):
    return re.sub("[^a-z0-9]", "", unicodedata.normalize("NFD", text).encode("ascii", "ignore").decode().lower())


def read_ini(path):
    out, section = {}, ""
    for line in open(path, encoding="utf-8"):
        line = line.strip()
        if line.startswith("["):
            section = line[1:-1]
        elif "=" in line:
            k, v = line.split("=", 1)
            out[f"{section} {k}"] = v.strip()
    return out


class Dataset:
    def __init__(self, folder):
        found = [d for d, _, files in os.walk(folder) if "pokemon_species.csv" in files]
        if not found:
            sys.exit(f"no pokemon_species.csv in {folder}")
        self.folder = found[0]
        self.types = {r["type_id"]: TYPES.get(r["name"], r["name"]) for r in self.rows("type_names") if r["local_language_id"] == FRENCH}

    def rows(self, name):
        with open(os.path.join(self.folder, name + ".csv"), encoding="utf-8", newline="") as file:
            return list(csv.DictReader(file))

    def one(self, name, column):
        return {r[column]: r for r in self.rows(name)}


def species(data):
    """id -> what the files need."""
    out = {}
    pokemon = data.one("pokemon", "id")
    for r in data.rows("pokemon_species"):
        n = int(r["id"])
        if n <= LAST:
            out[n] = {"rate": int(r["capture_rate"]), "legend": r.get("is_legendary") == "1" or r.get("is_mythical") == "1",
                      "before": int(r["evolves_from_species_id"] or 0), "gender": int(r["gender_rate"]), "types": {}, "stats": {},
                      "weight": int(pokemon[r["id"]]["weight"]) / 10, "height": int(pokemon[r["id"]]["height"]) / 10,
                      "experience": int(pokemon[r["id"]]["base_experience"] or 60), "next": -1, "level": -1}
    for r in data.rows("pokemon_species_names"):
        if r["local_language_id"] == FRENCH and int(r["pokemon_species_id"]) in out:
            out[int(r["pokemon_species_id"])].update(name=r["name"].replace("♀", " F").replace("♂", " M"), genus=r["genus"])
    for r in data.rows("pokemon_types"):
        if int(r["pokemon_id"]) in out:
            out[int(r["pokemon_id"])]["types"][r["slot"]] = data.types[r["type_id"]]
    # (The types of the first generation : they are all of those of the oldest entry)
    past = collections.defaultdict(lambda: collections.defaultdict(dict))
    for r in data.rows("pokemon_types_past"):
        past[int(r["pokemon_id"])][int(r["generation_id"])][r["slot"]] = data.types[r["type_id"]]
    for n, generations in past.items():
        if n in out:
            out[n]["types"] = generations[min(generations)]
    names = {"1": "hp", "2": "attack", "3": "defense", "4": "spe_attack", "5": "spe_defense", "6": "speed"}
    for r in data.rows("pokemon_stats"):
        if int(r["pokemon_id"]) in out and r["stat_id"] in names:
            out[int(r["pokemon_id"])]["stats"][names[r["stat_id"]]] = int(r["base_stat"])
    # (Several evolutions : the first one, a file has one. One with no level : NO_LEVEL)
    for r in data.rows("pokemon_evolution"):
        into = int(r["evolved_species_id"])
        if into in out and out[into]["before"] in out:
            before = out[out[into]["before"]]
            if before["next"] in (-1, into):
                before["next"], level = into, int(r["minimum_level"] or 0)
                before["level"] = level or (before["level"] if before["level"] > 0 else NO_LEVEL)
    # (The babies came later : not in the game)
    for s in out.values():
        s["before"] = s["before"] if s["before"] in out else 0
    for n, s in out.items():
        s["first"] = n
        while out.get(out[s["first"]]["before"]):
            s["first"] = out[s["first"]]["before"]
    return out


def encounters(data, all_species):
    names = {r["id"]: r["identifier"] for r in data.rows("versions")}
    rank = {v: k for k, group in enumerate(REFERENCES) for v in group}
    methods = {r["id"]: r["identifier"] for r in data.rows("encounter_methods")}
    slots = data.one("encounter_slots", "id")
    share = collections.defaultdict(lambda: collections.defaultdict(float))
    lowest, how = {}, collections.defaultdict(set)
    found = []
    for r in data.rows("encounters"):
        n, slot = int(r["pokemon_id"]), slots[r["encounter_slot_id"]]
        method = methods[slot["encounter_method_id"]]
        if names[r["version_id"]] in rank and n in all_species and method in WALK | WATER:
            found.append((r, n, slot, method, rank[names[r["version_id"]]]))
    best = {}
    for _, n, _, _, k in found:
        best[n] = min(best.get(n, 9), k)
    for r, n, slot, method, k in found:
        if k != best[n]:
            continue
        share[n][r["version_id"], r["location_area_id"], method] += float(slot["rarity"] or 0)
        lowest[n] = min(lowest.get(n, 100), int(r["min_level"]))
        how[n].add(method)
    print("encounters :", ", ".join(f"{sum(1 for b in best.values() if b == k)} species from {' / '.join(g)}" for k, g in enumerate(REFERENCES)))
    out = {}
    for n, s in all_species.items():
        wild = n not in STARTERS and s["first"] not in STARTERS and n not in FOSSILS and n not in CAVES and not s["legend"]
        if not wild:
            out[n] = (0, 0, 0)
        elif n in share:
            places = [min(100., p) for p in share[n].values()]
            # (A species of one or two places, ex a cave, does not fill the biomes)
            mean = min(35., sum(places) / len(places) * len(places) / (len(places) + 4))
            out[n] = (max(1, round(100 * mean)), lowest[n], 0 if how[n] & WALK else 1)
        elif s["before"]:
            # Never met in those games : an evolution, rarely, where it could have evolved
            out[n] = (15, max(1, all_species[s["before"]]["level"]), 1 if "water" in s["types"].values() else 0)
        else:
            out[n] = (20, 20, 1 if s["types"].get("1") == "water" else 0)
    return out


def moves(data, all_species):
    """The damaging moves and those the game has, by level : species -> [(level, file)] ; the skills to make."""
    french = {r["move_id"]: r["name"] for r in data.rows("move_names") if r["local_language_id"] == FRENCH}
    info = data.one("moves", "id")
    have = {name[:-4] for name in layered("Data/Skills/*.ini")}
    learned, made = collections.defaultdict(dict), {}
    for r in data.rows("pokemon_moves"):
        n = int(r["pokemon_id"])
        if n not in all_species or r["version_group_id"] != MOVES_FROM or r["pokemon_move_method_id"] != "1" or r["move_id"] not in french:
            continue
        file, move = key(french[r["move_id"]]), info[r["move_id"]]
        if file not in have:
            if int(move["power"] or 0) < 10 or move["damage_class_id"] not in "23":
                continue
            made[file] = {"name": french[r["move_id"]], "type": data.types[move["type_id"]], "power": int(move["power"]), "physical": move["damage_class_id"] == "2"}
        level = int(r["level"])
        learned[n][file] = min(level, learned[n].get(file, 100))
    out = {n: sorted(((max(1, lv), f) for f, lv in learned[n].items())) for n in all_species}
    return out, made


def skill_text(m):
    damage, contact = max(6, min(21, round(7 + m["power"] * 0.14))), m["physical"]
    # The timings spread out : a poke is quick, a heavy one is seen coming (long to prepare, stronger)
    heavy = damage >= 20
    if heavy:
        damage, startup, recovery = damage * 4 // 3, 550, 450
    elif contact:
        startup, recovery = (180, 250) if damage <= 14 else (260, 300)
    else:
        startup, recovery = (280 if damage <= 14 else 340), 250
    weight = "\nweight=heavy" if heavy else ""   # ([Stats] hold : a few moves hold their blow, set by hand)
    cooldown = max(5000 if heavy else 1400, min(8000, 1000 + m["power"] * 40))
    sprite = SPRITES.get(m["type"], 1)
    return f"""[Description]
name={m['name']}
type={m['type']}
style_1=Aucun
style_2={'Contact' if contact else 'Projectile'}
description=Une attaque de type {{type.{m['type']}}}.
class={'Physique' if contact else 'Speciale'}
context=0
id={sprite}

[Stats]
cooldown={cooldown}
blocks_range={2 if contact else 6}
startup={startup}
recovery={recovery}{weight}

[Particle]
damage={damage}
number=1
speed={0 if contact else 6}
slope_noise=0
noise=0
knockback={25 if contact else 15}
amplitude=0.1
show_sprite=1
"""


# The Water types that live on the land too (the others never leave the water : WorldState::waterOnly)
AMPHIBIOUS = {7, 8, 9, 54, 55, 60, 61, 62, 79, 80, 86, 87, 98, 99, 134, 140, 141}


def species_text(n, s, known):
    types, b = s["types"], s["stats"]
    kind = s.get("genus", "Pokémon")
    lines = ["[Description]", f"name={s['name']}", f"type1={types['1']}", f"type2={types.get('2', 'Aucun')}",
             *(["lives=both"] if int(n) in AMPHIBIOUS else []),
             f"pokedex={kind}.", f"capture_rate={s['rate']}", "class=mob", "", "[BaseStats]"]
    lines += [f"{k}={b[k]}" for k in ("hp", "attack", "defense", "spe_attack", "spe_defense", "speed")]
    lines += [f"hp_max={2 * b['hp'] + 141}"] + [f"{k}_max={2 * b[k] + 36}" for k in ("attack", "defense", "spe_attack", "spe_defense", "speed")]
    lines += ["type=linear", "", "[Evolution]", f"level={s['level']}", f"next_pokemon_id={s['next']}", "item_id=-1", "", "[Experience]",
              f"level_1_exp_needed={max(7, min(40, round(4 + s['experience'] * 0.15)))}", f"level_1_exp_dropped={max(2, round(s['experience'] / 17))}",
              "type=linear", "", "[Skills]"]
    # The first ones a level 1 knows, then the others, spread over its levels
    kept = known if len(known) <= MAX_MOVES else [known[round(i * (len(known) - 1) / (MAX_MOVES - 1))] for i in range(MAX_MOVES)]
    if not kept or kept[0][0] > 1:
        kept = [(1, "charge")] + [k for k in kept if k[1] != "charge"]
    for i, (level, file) in enumerate(kept):
        lines += [f"{i}=./Data/Skills/{file}.ini", f"{i}_level={level}"]
    male = 50 if s["gender"] < 0 else 100 - s["gender"] * 12.5
    lines += ["", "[Random]", f"weight_min={s['weight'] * 0.85:.1f}", f"weight_max={s['weight'] * 1.15:.1f}", f"height_min={s['height'] * 0.85:.1f}",
              f"height_max={s['height'] * 1.15:.1f}", f"gender_male_probability={male:g}"]
    return "\n".join(lines) + "\n"


# Listed, waiting for an effect the battles do not have (healing itself, a weather, the move of another...) : passed over
WAITING = {"soucigraine", "synthese", "atterrissage", "mimique", "dansepluie", "effort"}


def check():
    """What is missing or wrong in the files : a line each."""
    problems = []
    skills = {name: read_ini(f) for name, f in layered("Data/Skills/*.ini").items()}
    for name, s in skills.items():
        for k in ("Description name", "Description type", "Description style_2", "Description context", "Description id", "Stats cooldown", "Particle damage"):
            if k not in s:
                problems.append(f"Data/Skills/{name} : no [{k.replace(' ', '] ')}")
        sprite = s.get("Description id", "0")
        if s.get("Particle show_sprite") == "1" and not found(f"Sprites/Fight/{sprite}.png"):
            problems.append(f"Data/Skills/{name} : no Sprites/Fight/{sprite}.png")
    count = 0
    for path in sorted(glob.glob(ROOT + "/Data/Monsters/*.ini")):
        name = os.path.basename(path)[:-4]
        if not name.isdigit():
            continue
        count += 1
        s = read_ini(path)
        for k in ("Description name", "Description type1", "Description capture_rate", "BaseStats hp", "BaseStats speed", "Experience level_1_exp_needed"):
            if k not in s:
                problems.append(f"Data/Monsters/{name}.ini : no [{k.replace(' ', '] ')}")
        if not found(f"Sprites/Charsets/{name}.png"):
            problems.append(f"Data/Monsters/{name}.ini : no sheet Sprites/Charsets/{name}.png")
        known = [k for k in s if re.fullmatch(r"Skills \d+", k)]
        there = [k for k in known if os.path.basename(s[k]) in skills]
        missing = [os.path.basename(s[k])[:-4] for k in known if k not in there and os.path.basename(s[k])[:-4] not in WAITING]
        if missing:
            problems.append(f"Data/Monsters/{name}.ini : no skill {', '.join(missing)}")
        if not any(int(s.get(k + "_level", "1")) <= 1 for k in there):
            problems.append(f"Data/Monsters/{name}.ini : no skill at level 1")
        into = s.get("Evolution next_pokemon_id", "-1") or "-1"
        if int(into) > 0 and not os.path.exists(f"{ROOT}/Data/Monsters/{into}.ini"):
            problems.append(f"Data/Monsters/{name}.ini : evolves into {into}, which has no file")
    return count, len(skills), problems


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("folder", nargs="?")
    p.add_argument("--write", action="store_true")
    p.add_argument("--overwrite", action="store_true")
    p.add_argument("--check", action="store_true")
    a = p.parse_args()
    if not a.check:
        if not a.folder:
            p.error("the folder of the CSV files")
        data = Dataset(a.folder)
        everyone = species(data)
        rates, (known, made) = encounters(data, everyone), moves(data, everyone)
        new = [n for n in everyone if a.overwrite or not os.path.exists(f"{ROOT}/Data/Monsters/{n}.ini")]
        print(f"species : {len(everyone)} in the dataset, {len(new)} to write, {len(everyone) - len(new)} kept ; skills to make : {len(made)}")
        poor = [everyone[n]["name"] for n in new if len(known[n]) < 2]
        print(f"fewer than 2 moves : {', '.join(poor) or 'none'}")
        print("wild :", sum(1 for r in rates.values() if r[0] > 0), "; never :", sum(1 for r in rates.values() if r[0] == 0))
        if a.write:
            for file, m in made.items():
                os.makedirs(f"{ROOT}/Data/Skills", exist_ok=True)
                with open(f"{ROOT}/Data/Skills/{file}.ini", "w", encoding="utf-8") as out:
                    out.write(skill_text(m))
            for n in new:
                with open(f"{ROOT}/Data/Monsters/{n}.ini", "w", encoding="utf-8") as out:
                    out.write(species_text(n, everyone[n], known[n]))
            with open(f"{ROOT}/Data/Battle/spawns.ini", "w", encoding="utf-8") as out:
                for n, (rate, level, water) in sorted(rates.items()):
                    out.write(f"[{n}]\nrate={rate}\nfrom={level}\nwater={water}\n")
            print("written")
        else:
            print("a preview : nothing written (--write)")
    count, skills, problems = check()
    print(f"checked : {count} species, {skills} skills, {len(problems)} problems")
    for line in problems:
        print("  " + line)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
