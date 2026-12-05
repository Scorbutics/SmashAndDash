#!/usr/bin/env python3
"""The effects of the skills (Data/Skills/*.ini, [Effects] : read by Fight/SkillFactory.cpp, applied by Fight/BattleEffects.cpp) : only
the keys the game knows, a status it knows, stages of -3 to 3, chances of 1 to 100 % ; a mistake would do nothing in a battle, silently. And
the picture of each ([Description] id : Sprites/Fight/<id>.png, 2 x 2 frames ; tools/assets/skill_sprites.py) is there.
Exit 1 with the skill and its key when one is wrong."""
import configparser
import glob
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STAGES = {f"{who}_{stat}" for who in ("target", "self") for stat in ("attack", "defense", "speed")}
KEYS = STAGES | {"stage_chance", "status", "status_chance", "duration", "fixed_damage"}
STATUSES = {"poison", "burn", "paralysis", "sleep", "leech", "flinch", "guard"}


def problems(path):
    skill = configparser.ConfigParser(strict=False, interpolation=None)
    skill.read(path, encoding="utf-8")
    picture = skill.get("Description", "id", fallback=None)
    if picture is None or not picture.isdigit():
        yield f"id={picture} : the number of its picture"
    elif not os.path.exists(os.path.join(ROOT, "Sprites/Fight", f"{picture}.png")):
        yield f"id={picture} : no picture Sprites/Fight/{picture}.png"
    path = skill.get("Particle", "path", fallback="straight")
    if path not in ("straight", "fall", "beam", "boomerang"):
        yield f"path={path} : straight, fall, beam or boomerang"
    if path != "straight" and skill.get("Description", "style_2", fallback="") != "Projectile":
        yield f"path={path} : only for a Projectile"
    for key in ("spacing", "spread", "number"):
        value = skill.get("Particle", key, fallback="0")
        if not value.lstrip("-").isdigit() or int(value) < 0:
            yield f"{key}={value} : a number, 0 or more"
    if not skill.has_section("Effects"):
        return
    effects = dict(skill.items("Effects"))
    for key, value in effects.items():
        if key not in KEYS:
            yield f"unknown key {key}"
            continue
        if key == "status":
            if value not in STATUSES:
                yield f"unknown status {value}"
            continue
        try:
            number = int(value)
        except ValueError:
            yield f"{key}={value} : not a number"
            continue
        if key in STAGES and not -3 <= number <= 3:
            yield f"{key}={number} : a stage is -3 to 3"
        if key.endswith("_chance") and not 1 <= number <= 100:
            yield f"{key}={number} : a chance is 1 to 100 %"
        if key in ("duration", "fixed_damage") and number < 0:
            yield f"{key}={number} : negative"
    if "status_chance" in effects and "status" not in effects:
        yield "status_chance without a status"
    if "stage_chance" in effects and not any(key in effects for key in STAGES):
        yield "stage_chance without a stage"


def main():
    found = []
    files = sorted(glob.glob(os.path.join(ROOT, "Data/Skills/*.ini")))
    for path in files:
        found += [f"{os.path.relpath(path, ROOT)} : {problem}" for problem in problems(path)]
    for line in found:
        print(line)
    if found:
        sys.exit(1)
    print(f"the effects of the {len(files)} skills are all known")


main()
