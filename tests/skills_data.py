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
STAGES = {f"{who}_{stat}" for who in ("target", "self") for stat in ("attack", "defense", "speed", "spe_attack", "spe_defense", "evasion")}
KEYS = STAGES | {"stage_chance", "status", "status_chance", "duration", "fixed_damage", "drain", "recoil", "cost", "miss_cost", "spare", "pierce_guard",
                 "when", "boost", "chain", "rage", "rampage", "delay", "coins", "steal", "blind",
                 "damage_by", "riposte", "stockpile", "swallow",
                 "heal", "heal_by", "cure", "rest", "root",
                 "endure", "mist", "safeguard", "push", "haze", "teleport"}
PERCENTS = {"drain", "recoil", "cost", "miss_cost"}
STATUSES = {"poison", "burn", "paralysis", "sleep", "leech", "flinch", "guard", "freeze", "confusion", "bind"}
DASH_STYLES = {"rush", "leap", "roll", "burrow"}
WHEN = {"asleep", "target_asleep", "first", "target_preparing"}
BOOSTS = {"hurt", "target_hurt", "fleeing", "holding", "speed", "low_hp", "magnitude", "weight", "stockpile"}
DAMAGE_BY = {"level", "endeavor", "ohko"}
HEAL_BY = {"sun", "moon"}


def problems(path):
    skill = configparser.ConfigParser(strict=False, interpolation=None)
    skill.read(path, encoding="utf-8")
    picture = skill.get("Description", "id", fallback=None)
    if picture is None or not picture.isdigit():
        yield f"id={picture} : the number of its picture"
    elif not os.path.exists(os.path.join(ROOT, "Sprites/Fight", f"{picture}.png")):
        yield f"id={picture} : no picture Sprites/Fight/{picture}.png"
    path = skill.get("Particle", "path", fallback="straight")
    if path not in ("straight", "fall", "beam", "boomerang", "bounce"):
        yield f"path={path} : straight, fall, beam, boomerang or bounce"
    if path != "straight" and skill.get("Description", "style_2", fallback="") != "Projectile":
        yield f"path={path} : only for a Projectile"
    style = skill.get("Dash", "style", fallback="rush")
    if style not in DASH_STYLES:
        yield f"[Dash] style={style} : rush, leap, roll or burrow"
    if skill.has_section("Dash") and skill.get("Description", "style_2", fallback="") != "Dash":
        yield "[Dash] : only for a Dash"
    hits = skill.get("Particle", "hits", fallback="1")
    bounds = hits.split("-")
    if len(bounds) > 2 or not all(b.isdigit() and 1 <= int(b) <= 5 for b in bounds) or int(bounds[0]) > int(bounds[-1]):
        yield f"hits={hits} : 1 to 5, or a range (2-5)"
    elif int(bounds[-1]) > 1 and skill.get("Description", "style_2", fallback="") != "Contact":
        yield f"hits={hits} : only for a Contact"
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
        if key == "when":
            if value not in WHEN:
                yield f"when={value} : {', '.join(sorted(WHEN))}"
            continue
        if key == "boost":
            if value not in BOOSTS:
                yield f"boost={value} : {', '.join(sorted(BOOSTS))}"
            continue
        if key == "heal_by":
            if value not in HEAL_BY:
                yield f"heal_by={value} : {', '.join(sorted(HEAL_BY))}"
            continue
        if key == "damage_by":
            if value not in DAMAGE_BY:
                yield f"damage_by={value} : {', '.join(sorted(DAMAGE_BY))}"
            continue
        if key == "status":
            # (One of several : "burn|paralysis|freeze")
            for one in value.split("|"):
                if one not in STATUSES:
                    yield f"unknown status {one}"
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
        if key in PERCENTS and not 0 <= number <= 100:
            yield f"{key}={number} : a share is 0 to 100 %"
        if key in ("chain", "rampage", "rage") and not 0 <= number <= 4:
            yield f"{key}={number} : 0 to 4"
        if key in ("delay", "blind") and number < 0:
            yield f"{key}={number} : negative"
        if key == "heal" and not 0 <= number <= 100:
            yield f"{key}={number} : 0 to 100 %"
        if key in ("endure", "mist", "safeguard") and not 0 <= number <= 30000:
            yield f"{key}={number} : 0 to 30000 ms"
        if key == "push" and not 0 <= number <= 1500:
            yield f"{key}={number} : 0 to 1500"
        if key == "root" and not 0 <= number <= 30000:
            yield f"{key}={number} : 0 to 30000 ms"
        if key == "riposte" and not 0 <= number <= 5000:
            yield f"{key}={number} : 0 to 5000 ms"
        if key in ("spare", "pierce_guard", "coins", "steal", "stockpile", "swallow", "cure", "rest", "haze", "teleport") and number not in (0, 1):
            yield f"{key}={number} : 0 or 1"
    style2 = skill.get("Description", "style_2", fallback="")
    if "delay" in effects and style2 != "Projectile":
        yield "delay : only for a Projectile"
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
