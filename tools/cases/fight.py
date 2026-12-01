"""What a fight leaves on the map."""
import re

from caselib import BIRD, FIRE, PLACE, _quiet, _scene, _team


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0]:
        g.warp(*PLACE)
    _team(g, BIRD, FIRE)
    _scene(g, t.seed)
    g.set("orage_dernier", 100000)


def in_a_wall(g, t):
    """No wild Pokemon stays in a wall once a fight is over (put in pillars of a dungeon, where the physics leaves them)."""
    import subprocess
    from PIL import Image
    from sadlib import ROOT, Failure
    out = subprocess.run([f"{ROOT}/tools/dungeon-put", "forge:27", "--level", "10", "--run", g.run], capture_output=True, text=True).stdout
    m = re.search(r"(w_forge_\S+) :", out)
    if not m:
        raise Failure(out)
    floor = f"{m.group(1)}_1"
    world = f"{g.folder}/Saves/save1/World"
    middle = Image.open(f"{world}/{floor}/{floor}M.bmp").convert("RGB")
    log = Image.open(f"{ROOT}/Resources/Chipsets/corr.png").convert("RGB").getpixel((6 + 4, 0))
    logs = [(x, y) for y in range(2, middle.height - 3) for x in range(2, middle.width - 3) if middle.getpixel((x, y)) == log]
    x, y = logs[0]
    near = [p for p in logs if p[0] // 17 == x // 17 and p[1] // 13 == y // 13][:4]
    g.speed(10)
    g.warp(floor, x, y + 1)
    _quiet(g)
    for px, py in near:
        g.eval(f'Battle.ambush(66, 3, "ordinary", "passive", {px}, {py})\nDev.reply("")')
    g.wait(200)
    g.fight(19, 3)
    _quiet(g)
    g.wait(200)
    there = {tuple(int(v) for v in l.split()[2:4]) for l in g.script("tools/agent/wild.miniska").split("\n")[1:] if l}
    moved = t.logs("a wild pokemon was in a wall")
    t.check("none in a pillar", not there & set(near), (near, there))
    t.check("some were", moved)
    g.warp(*PLACE)
