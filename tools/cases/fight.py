"""What a fight leaves on the map."""
import re

import spots
from caselib import BIRD, FIRE, PLACE, _quiet, _scene, _team, S


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0]:
        g.warp(*PLACE)
    _team(g, BIRD, FIRE)
    _scene(g, t.seed)
    g.set("orage_dernier", 100000)


def in_a_wall(g, t):
    """No wild chromis stays in a wall once a fight is over (put in the mushrooms of a dungeon, the braziers of the forge, where the physics leaves them)."""
    import subprocess
    from PIL import Image
    from sadlib import ROOT, Failure
    world = f"{g.folder}/Saves/save1/World"
    # (Something solid in its middle only, as a pillar once was : the first floor of a forge that has one, its seed 27 or after)
    log = Image.open(f"{ROOT}/Resources/Chipsets/corr.png").convert("RGB").getpixel((6 + 9, 0))
    logs = []
    for seed in range(27, 47):
        out = subprocess.run([f"{ROOT}/tools/dungeon-put", f"forge:{seed}", "--level", "10", "--run", g.run], capture_output=True, text=True).stdout
        m = re.search(r"(w_forge_\S+) :", out)
        if not m:
            raise Failure(out)
        for k in range(1, 6):
            floor = f"{m.group(1)}_{k}"
            try:
                middle = Image.open(f"{world}/{floor}/{floor}M.bmp").convert("RGB")
            except FileNotFoundError:
                break
            logs = [(x, y) for y in range(2, middle.height - 3) for x in range(2, middle.width - 3) if middle.getpixel((x, y)) == log]
            if logs:
                break
        if logs:
            break
    if not logs:
        raise Failure("no forge with a log")
    x, y = logs[0]
    g.speed(10)
    g.warp(floor, x, y + 1)
    # (The fight in another room : beside it, one that lasts pushes it out of there before its end)
    rows = g.script("tools/agent/walls.miniska", str(middle.width), str(middle.height), "0", "0").split("\n")[-middle.height:]
    open_ = [(cx, cy) for cy in range(2, middle.height - 2) for cx in range(2, middle.width - 2)
             if (cx // 17, cy // 13) != (x // 17, y // 13) and all(row[cx - 2:cx + 3] == "....." for row in rows[cy - 2:cy + 3])]
    if not open_:
        raise Failure("no room to fight in")
    g.warp(floor, *max(open_, key=lambda p: abs(p[0] - x) + abs(p[1] - y)))
    _quiet(g)
    g.eval(f'Battle.ambush(66, 3, "ordinary", "passive", {x}, {y})\nDev.reply("")')
    g.wait(200)
    g.fight(19, 3)
    _quiet(g)
    g.wait(200)
    there = {tuple(int(v) for v in l.split()[2:4]) for l in g.script("tools/agent/wild.miniska").split("\n")[1:] if l}
    moved = t.logs("a wild chromis was in a wall")
    t.check("none in them", (x, y) not in there, (x, y, there))
    t.check("it was", len(moved) == 1 and f"at block {x}, {y}," in moved[0], moved)
    g.warp(*PLACE)


def in_a_nook(g, t):
    """A fight begun in a nook (walls on three sides), a chromis in its only way out, that ends in the open : the trainer is back where it began."""
    # (One of save1 : its only way out is on its left, tools/spots.py nook)
    nook = (*S["nook"], -1, 0)
    x, y, dx, dy = nook
    to = (x + dx * 3, y + dy * 3)
    g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
    _quiet(g)
    g.eval(f'Battle.ambush(43, 3, "ordinary", "passive", {x + dx}, {y + dy})\nDev.reply("")')
    g.wait(150)
    g.eval('Engine.script("./tools/agent/battle.miniska", ["129", "40"])\nDev.reply("")')
    for _ in range(80):
        g.wait(100)
        if g.talking():
            g.press("Return", 3)
        if g.fighting():
            break
    for _ in range(400):
        if not g.fighting():
            break
        g.eval(f'if Engine.exists(Engine.entity("trainer"))\nCharacter.place(Engine.entity("trainer"), {to[0]}, {to[1]})\nend\nDev.reply("")')
        if g.talking():
            g.press("Return", 3)
        g.wait(120)
    _quiet(g)
    t.check("back where it began", g.where()[:2] == (x, y), (g.where(), nook))
    g.warp(*PLACE)


def in_a_door(g, t):
    """A fight that leaves the trainer in a closed door : back on the side it came from (else it is stuck, or past the door)."""
    import subprocess
    from sadlib import ROOT, Failure
    out = subprocess.run([f"{ROOT}/tools/dungeon-put", "fleche:3", "--level", "10", "--run", g.run], capture_output=True, text=True).stdout
    m = re.search(r"(w_fleche_\S+) :", out)
    if not m:
        raise Failure(out)
    floor = f"{m.group(1)}_1"
    events = open(f"{g.folder}/Saves/save1/World/{floor}/{floor}E.txt").read()
    x, y = map(int, re.search(r"place, door, (\d+), (\d+)", events).groups())
    g.speed(10)
    _team(g, BIRD, FIRE)
    # (From its right ; left a little on its left, in it)
    g.warp(floor, x + 1, y)
    _quiet(g)
    g.eval('Engine.script("./tools/agent/battle.miniska", ["129", "40"])\nDev.reply("")')
    for _ in range(80):
        g.wait(100)
        if g.talking():
            g.press("Return", 3)
        if g.fighting():
            break
    for _ in range(400):
        if not g.fighting():
            break
        g.eval(f'if Engine.exists(Engine.entity("trainer"))\nCharacter.place(Engine.entity("trainer"), {x}, {y})\nend\nDev.reply("")')
        if g.talking():
            g.press("Return", 3)
        g.wait(120)
    _quiet(g)
    at = g.where()
    t.check("on its side of the door", at[0] > x and at[1] == y, (at, (x, y)))
    g.warp(*PLACE)


def behind_bars(g, t):
    """A fight that leaves the trainer in the block of a closed door, against its frame, at every depth : back on the side it came from."""
    import subprocess
    from sadlib import ROOT, Failure
    out = subprocess.run([f"{ROOT}/tools/dungeon-put", "fleche:3", "--level", "10", "--run", g.run], capture_output=True, text=True).stdout
    m = re.search(r"(w_fleche_\S+) :", out)
    if not m:
        raise Failure(out)
    floor = f"{m.group(1)}_1"
    events = open(f"{g.folder}/Saves/save1/World/{floor}/{floor}E.txt").read()
    x, y = map(int, re.search(r"place, door, (\d+), (\d+)", events).groups())
    g.speed(10)
    _team(g, BIRD, FIRE)
    for dx, dy in ((8, -18), (0, -22), (-8, -14), (-18, 0), (-14, -18), (0, 0), (-26, -8), (14, -18), (16, -20)):
        # (From its right ; left there, by the pixel : above its middle, beyond it)
        g.warp(floor, x + 1, y)
        _quiet(g)
        g.eval('Engine.script("./tools/agent/battle.miniska", ["129", "40"])\nDev.reply("")')
        for _ in range(80):
            g.wait(100)
            if g.talking():
                g.press("Return", 3)
            if g.fighting():
                break
        for _ in range(400):
            if not g.fighting():
                break
            g.eval(f'if Engine.exists(Engine.entity("trainer"))\nCharacter.placeAt(Engine.entity("trainer"), {x * 48 + dx}, {y * 48 + dy})\nend\nDev.reply("")')
            if g.talking():
                g.press("Return", 3)
            g.wait(120)
        _quiet(g)
        g.wait(100)
        at = g.where()
        t.check(f"on its side, from {dx} {dy}", at[0] > x and at[1] == y, (at, (x, y)))
    g.warp(*PLACE)


def gone(g, t):
    """A wild chromis removed in the very step its fight would start (a second after the map appears), another arriving in that step : no
    fight with what is not there any more (it froze the game)."""
    for wait in range(715 + t.seed % 5, 770, 5):
        _scene(g, t.seed)
        g.warp(PLACE[0], PLACE[1], PLACE[2] + (wait // 10) % 2)
        x, y, _ = g.where()
        g.eval(f'Battle.ambush(100, 13, "ordinary", "aggressive", {x}, {y - 1})\nBattle.ambush(100, 13, "ordinary", "aggressive", {x + 1}, {y})\nEngine.wait({wait + 1})\n'
               f'Map.scene(1)\nBattle.land(16, 5, "passive", {x + 6}, {y + 3}, 0)\nBattle.land(16, 5, "passive", {x + 7}, {y + 3}, 0)\nDev.reply("")')
        g.wait(300)
        # (A real fight can be long ; frozen, it never begins : no arena)
        for k in range(400):
            if not g.fighting():
                break
            if k == 40 and len(t.logs("fight in the arena")) < len(t.logs("against creature")):
                t.check("a fight with what is gone", False, wait)
                return
            if g.talking():
                g.press("Return", 3)
            g.wait(500)
    t.check("no fight with what is gone", True)


def around(g, t):
    """A trunk between the wild chromis and the player's, held there : it goes around it (two of them once pushed against a trunk for ever)."""
    tx, ty = S["trunk"]
    g.warp(*spots.at((tx - 1, ty)))
    _quiet(g)
    _scene(g, t.seed)
    # (Level 26 : before Destruction, learned at 27 ; it would end the fight before it walks around)
    g.eval('Engine.script("./tools/agent/battle.miniska", ["100", "26"])\nDev.reply("")')
    for _ in range(200):
        if t.logs("fight in the arena"):
            break
        if g.talking():
            g.press("Return", 3)
        g.wait(30)
    # (Level with a trunk alone (tools/spots.py trunk), on its left ; the player's far on its right)
    hold = f'Dev.reply((Battle.put(0, {tx * 48 + 232}, {ty * 48 + 18}): string))'
    g.eval(f'Dev.reply((Battle.put(1, {tx * 48 - 44}, {ty * 48 + 12}): string))')
    g.eval(hold)
    came = False
    g.wait(200)
    before = len(t.logs("wild at"))
    for _ in range(120):
        g.wait(100)
        if not g.fighting():
            break
        seen = [int(m.group(1)) for m in (re.search(r"wild at (\d+), \d+ distance", line) for line in t.logs("wild at")[before:][-1:]) if m]
        if seen and seen[0] > tx * 48 + 42:
            came = True
            break
        g.eval(hold)
    t.check("it goes around", came)
    _quiet(g)
    g.warp(*PLACE)


def charge_once(g, t):
    """A chromis that knows Charge has it once (every chromis has it, the basic one : not a second time)."""
    _team(g, 143, level=3)
    _scene(g, t.seed)
    for _ in range(3):
        g.eval('Party.heal(0, 999)')
        g.fight(143, 5)
        _quiet(g)
    slots = {}
    for line in t.logs("the chromis of the player uses its skill"):
        m = re.search(r"uses its skill (\d) \((.*?)\)", line)
        slots.setdefault(m.group(2), set()).add(m.group(1))
    t.check("Charge, once", len(slots.get("Charge", ())) == 1, slots)


def close_waits(g, t):
    """The close skills of a chromis are not played one as the other ends : after one, the others wait too."""
    _team(g, 53, level=40)
    _scene(g, t.seed)
    for _ in range(3):
        g.eval('Party.heal(0, 999)')
        g.fight(143, 60)
        _quiet(g)
    from sadlib import ROOT
    import glob
    skills = {}
    for path in glob.glob(f"{ROOT}/Data/Skills/*.ini"):
        d = dict(line.strip().split("=", 1) for line in open(path) if "=" in line)
        skills[d["name"]] = (int(d["cooldown"]), "Contact" in (d["style_1"], d["style_2"]) or d["style_2"] == "Dash" or (d["style_2"] == "Area" and int(d.get("damage", 0)) > 0))
    last, seen, short = {}, 0, []
    for line in t.logs("Battle"):
        # (Another fight ; a clash : the blow it gives does not wait)
        if "step start" in line or "Sound clash_" in line:
            last = {}
        m = re.search(r"Battle t=(\d+) : the (\S+) chromis.*uses its skill \d \((.*?)\)", line) or re.search(r"Battle t=(\d+) : the (chromis) of the player uses its skill \d \((.*?)\)", line)
        if not m or not skills[m.group(3)][1]:
            continue
        at, who, name = int(m.group(1)), m.group(2), m.group(3)
        if who in last and at > last[who][0]:
            seen += 1
            if at - last[who][0] < skills[last[who][1]][0] * 3 // 4:
                short.append((who, last[who][1], name, at - last[who][0]))
        last[who] = (at, name)
    t.check("one after the other", seen >= 3, seen)
    t.check("with a wait", not short, short[:4])


def new_skills(g, t):
    """The skills of the starters and of the first wild ones, each used in a fight, by its name ; each learned at its level."""
    from sadlib import ROOT
    wanted = {"hydroqueue": 7, "murdefer": 7, "hydrocanon": 7, "canongraine": 1, "rebondifeu": 4, "lanceflammes": 4, "danseflammes": 4, "feudenfer": 4, "cruailes": 16, "hate": 16,
              "ventarriere": 16, "lamedair": 16, "ventviolent": 16, "crocfatal": 19, "ruse": 25, "coupdjus": 25, "murlumiere": 25}
    names = {f: re.search(r"(?m)^name=(.*)", open(f"{ROOT}/Data/Skills/{f}.ini").read()).group(1).strip() for f in wanted}
    missing = []
    for file, species in list(wanted.items())[t.seed % 3::3]:
        data = open(f"{ROOT}/Data/Monsters/{species}.ini").read()
        index = int(re.search(rf"(?m)^(\d+)=\./Data/Skills/{file}\.ini", data).group(1))
        level = int(re.search(rf"(?m)^{index}_level=(\d+)", data).group(1))
        _team(g, species, level=1)
        learnable = g.eval(f'r = ""\nParty.learnable(0, {level - 1}, {level}) | (v, k) do\nr = r + Party.skillName(0, v) + ";"\nend\nDev.reply(r)').split(";")
        if names[file] not in learnable:
            missing.append((file, "not learned", learnable))
        g.eval(f'(Party.setLevel(0, 60): string)')
        for slot in range(4):
            g.eval(f'(Party.learn(0, {index}, {slot}): string)')
        g.eval(f'Party.learn(0, {index}, 0)\nDev.reply("")')
        for _ in range(4):
            g.eval('Party.heal(0, 999)')
            g.fight(143, 40)
            _quiet(g)
            if any(f"({names[file]})" in l for l in t.logs("the chromis of the player uses its skill")):
                break
        else:
            missing.append((file, "never used"))
    t.check("learned and used", not missing, missing)


def back(g, t):
    """The trainer is back where the fight found it, to the pixel, however far it walked."""
    walked = 0
    for dx, dy in ((0, 0), (9, -7), (-14, 5), (20, 20)):
        g.warp(*PLACE)
        _scene(g, t.seed)
        g.heal()
        x, y, _ = g.where()
        g.eval(f'Character.placeAt(Engine.entity("trainer"), {x * 48 + dx}, {(y + 2) * 48 + dy})\nDev.reply("")')
        g.wait(60)
        found, over = len(t.logs("the fight found the trainer")), len(t.logs("Battle over : the trainer at"))
        g.eval('Engine.script("./tools/agent/battle.miniska", ["143", "45"])\nDev.reply("")')
        seen = []
        for _ in range(600):
            g.wait(120)
            if g.talking():
                g.press("Return", 3)
            if g.fighting():
                seen.append(g.position())
            if len(t.logs("Battle over : the trainer at")) > over:
                break
        _quiet(g)
        pixels = lambda line: tuple(int(v) for v in re.search(r"trainer at (-?\d+); (-?\d+)", line).groups())
        began, ended = pixels(t.logs("the fight found the trainer")[found]), pixels(t.logs("Battle over : the trainer at")[over])
        t.check(f"back, from {dx} {dy}", max(abs(a - b) for a, b in zip(began, ended)) <= 1, (began, ended))
        walked = max([walked] + [abs(a - began[0]) + abs(b - began[1]) for a, b in seen])
    t.check("it walked", walked > 60, walked)


def touched_then_removed(g, t):
    """A wild chromis touched, removed before its fight is there (a storm that ends, the tools) : the fight begins all the same (it waited for ever)."""
    g.warp(PLACE[0], PLACE[1], PLACE[2] + 2)
    _scene(g, t.seed)
    x, y, _ = g.where()
    g.eval(f'Battle.ambush(81, 13, "ordinary", "aggressive", {x}, {y + 2})\nDev.reply("")')
    for _ in range(300):
        g.wait(17)
        if t.logs("wild chromis touch"):
            break
    t.check("touched", t.logs("wild chromis touch"))
    g.eval('(Map.scene(1): string)')
    for _ in range(80):
        if t.logs("fight in the arena"):
            break
        if g.talking():
            g.press("Return", 3)
        g.wait(250)
    t.check("the fight begins", t.logs("fight in the arena"))
    _quiet(g)
    g.warp(*PLACE)


def _flee(g, t, outdoors):
    """Walks the player's chromis out of the arena, by the keys : fled or not."""
    g.heal()
    begun = len(t.logs("fight in the arena"))
    # (Sturdy : the fight lasts while it walks away)
    g.eval('Engine.script("./tools/agent/battle.miniska", ["143", "60"])\nDev.reply("")')
    for _ in range(300):
        if g.eval('(Battle.keys(true): string)') == "true" and len(t.logs("fight in the arena")) > begun:
            break
        if g.talking():
            g.press("Return", 3)
        g.wait(20)
    fled, told = len(t.logs("the player flees")), len(t.logs("cannot flee this one"))
    # (Against an edge of the arena, away from the wild one : it walks out of it at once)
    x, y, w, h = (int(v) for v in re.search(r"arena (-?\d+), (-?\d+) \((\d+) x (\d+)\)", t.logs("fight in the arena")[-1]).groups())
    for key, px, py in (("A", x + 30, y + h // 2), ("W", x + w // 2, y + 30), ("D", x + w - 30, y + h // 2), ("S", x + w // 2, y + h - 30)):
        g.eval(f'Dev.reply((Battle.put(0, {px}, {py}): string))')
        g.press(key, 80)
        if len(t.logs("the player flees")) > fled or len(t.logs("cannot flee this one")) > told:
            t.shot("outdoors" if outdoors else "dungeon")
            g.press(key, 80)
            break
    result = len(t.logs("the player flees")) > fled, len(t.logs("cannot flee this one")) > told
    g.eval('(Battle.keys(false): string)')
    _quiet(g)
    return result


def no_flee(g, t):
    """Outdoors a wild chromis is fled from by leaving the arena ; not in a dungeon : the player is told so."""
    g.warp(*PLACE)
    _scene(g, t.seed)
    fled, told = _flee(g, t, True)
    t.check("outdoors : fled", fled and not told, (fled, told))
    import subprocess
    from sadlib import ROOT, Failure
    out = subprocess.run([f"{ROOT}/tools/dungeon-put", ["arbre", "forge", "grotte", "atelier", "fleche"][t.seed % 5] + ":3", "--level", "60", "--run", g.run], capture_output=True, text=True).stdout
    m = re.search(r"(w_\S+) :", out)
    if not m:
        raise Failure(out)
    g.warp(f"{m.group(1)}_0", 8, 8)
    _quiet(g)
    fled, told = _flee(g, t, False)
    t.check("in a dungeon : not fled, told", not fled and told, (fled, told))
    g.warp(*PLACE)


def flee_longer(g, t):
    """Fleeing a wild chromis far above the player's takes longer out of the arena than one at its level (a run past the zones is a risk)."""
    g.warp(*PLACE)
    _scene(g, t.seed)
    found = {}
    # (A sturdy chromis alone, its fight under the keys : no companion nor skill of its own ends the fight before it is fled.
    # A rat at its level (60), one far above it)
    _team(g, 143, level=60)
    for monster, level in (("19", "60"), ("20", "80")):
        g.heal()
        begun = len(t.logs("fight in the arena"))
        g.eval(f'Engine.script("./tools/agent/battle.miniska", ["{monster}", "{level}"])\nDev.reply("")')
        for _ in range(300):
            if g.eval('(Battle.keys(true): string)') == "true" and len(t.logs("fight in the arena")) > begun:
                break
            if g.talking():
                g.press("Return", 3)
            g.wait(20)
        delay = int(re.search(r"fleeing takes (\d+) ms", t.logs("fleeing takes")[-1]).group(1))
        fled = len(t.logs("the player flees"))
        x, y, w, h = (int(v) for v in re.search(r"arena (-?\d+), (-?\d+) \((\d+) x (\d+)\)", t.logs("fight in the arena")[-1]).groups())
        # (Walked out of it by the keys at an edge, as pack_back does, long enough for 4 s out)
        for key, px, py in (("A", x + 30, y + h // 2), ("W", x + w // 2, y + 30), ("D", x + w - 30, y + h // 2), ("S", x + w // 2, y + h - 30)):
            g.eval(f'Battle.put(1, {x + w // 2}, {y + h // 2})\nDev.reply((Battle.put(0, {px}, {py}): string))')
            g.press(key, 400)
            if len(t.logs("the player flees")) > fled:
                break
        g.eval('(Battle.keys(false): string)')
        _quiet(g)
        out = t.logs("the player flees")[fled:]
        found[monster] = (delay, int(re.search(r"(\d+) ms out", out[0]).group(1)) if out else None)
    t.check("fled both", found["19"][1] is not None and found["20"][1] is not None, found)
    t.check("the rule : longer far above", found["19"][0] < found["20"][0], found)
    t.check("in the game : that long out of the arena", all(v[1] is None or v[0] <= v[1] < v[0] + 500 for v in found.values()), found)
    g.warp(*PLACE)


def _pack(g):
    """The wild chromis of the map : (monster, level, x, y, attitude)."""
    return [tuple(l.split()[:5]) for l in g.script("tools/agent/wild.miniska").split("\n")[1:] if l]


def pack_back(g, t):
    """A pack fought, then fled (or lost) : all its chromis are on the map again, not only its leader."""
    g.warp(*PLACE)
    _scene(g, t.seed)
    g.heal()
    g.eval('(Battle.spawnGraded(19, 3, "pack"): string)')
    for _ in range(40):
        g.wait(250)
        if len(_pack(g)) >= 4:
            break
    before = _pack(g)
    t.check("a pack of 4", len(before) >= 4, before)
    if len(before) < 4:
        return
    # One of them touched (any : the pack joins), where it is now
    for _ in range(12):
        if t.logs("fight in the arena"):
            break
        _, _, x, y, _ = _pack(g)[0]
        g.eval(f'Character.place(Engine.entity("trainer"), {x}, {int(y) + 1})\nDev.reply("")')
        g.press("W", 12)
        for _ in range(20):
            if t.logs("fight in the arena"):
                break
            if g.talking():
                g.press("Return", 1)
            g.wait(100)
    t.check("a fight", t.logs("fight in the arena"))
    t.check("its pack joins it", t.logs("others of its pack join it"))
    fled, told = _flee_now(g, t)
    t.check("fled", fled, told)
    _quiet(g)
    # (Near : one set aside far away and forgotten there would be counted, then leave ; after the despawns had their say)
    g.wait(4000)
    hx, hy, _ = g.where()
    after = [w for w in _pack(g) if abs(int(w[2]) - hx) + abs(int(w[3]) - hy) < 30]
    # (Those K.O. or caught in the fight do not come back)
    beaten = len(t.logs("a wild chromis is K.O.")) + len(t.logs("is captured"))
    t.check("all of them back on the map, near", len(after) == len(before) - beaten, (before, _pack(g), (hx, hy), beaten))
    g.warp(*PLACE)


def _flee_now(g, t):
    """The fight going on, left by the keys at an edge of its arena."""
    for _ in range(100):
        if g.eval('(Battle.keys(true): string)') == "true":
            break
        g.wait(20)
    fled, told = len(t.logs("the player flees")), len(t.logs("cannot flee this one"))
    x, y, w, h = (int(v) for v in re.search(r"arena (-?\d+), (-?\d+) \((\d+) x (\d+)\)", t.logs("fight in the arena")[-1]).groups())
    for key, px, py in (("A", x + 30, y + h // 2), ("W", x + w // 2, y + 30), ("D", x + w - 30, y + h // 2), ("S", x + w // 2, y + h - 30)):
        g.eval(f'Dev.reply((Battle.put(0, {px}, {py}): string))')
        g.press(key, 80)
        if len(t.logs("the player flees")) > fled:
            break
    g.eval('(Battle.keys(false): string)')
    return len(t.logs("the player flees")) > fled, len(t.logs("cannot flee this one")) > told
