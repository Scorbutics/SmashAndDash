"""What closes a way in the dungeons closes it : by the pixel, as the physics has it (Map.walked), and with the keys."""
import glob
import re
import subprocess

from caselib import BIRD, FIRE, PLACE, _quiet, _scene, _team

KINDS = ("arbre", "forge", "grotte", "atelier", "fleche")


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0]:
        g.warp(*PLACE)
    _team(g, BIRD, FIRE)
    _scene(g, t.seed)
    g.set("orage_dernier", 100000)


def _put(g, kind, seed):
    from sadlib import ROOT, Failure
    out = subprocess.run([f"{ROOT}/tools/dungeon-put", f"{kind}:{seed}", "--run", g.run], capture_output=True, text=True).stdout
    m = re.search(r"(w_\S+) :", out)
    if not m:
        raise Failure(out)
    return m.group(1), [(p.split("/")[-2], open(p).read()) for p in sorted(glob.glob(f"{g.folder}/Saves/save1/World/{m.group(1)}_[0-8]/{m.group(1)}_?E.txt"))]


def _walked(g, x, y, left, top, width, height):
    """The blocks the feet can be on."""
    v = [int(n) for n in g.eval(f'r = ""\nMap.walked({x}, {y}, {left}, {top}, {width}, {height}) | (v) do\nr = r + (v: string) + " "\nend\nDev.reply(r)').split()]
    return set(zip(v[::2], v[1::2]))


def closed(g, t):
    """The doors, the plants, the bars : nobody goes past them, nor onto the stairs they close."""
    kind = KINDS[(t.seed - 1) % len(KINDS)]
    _, floors = _put(g, kind, 2 + t.seed)
    seen = 0
    for floor, text in floors:
        g.warp(floor, 8, 11)
        g.wait(250)
        stairs = {(int(a), int(b)) for a, b in re.findall(r"^(\d+) (\d+) 2 Levels/teleport", text, re.M)}
        for what, x, y in re.findall(r"dungeon.miniska, place, (obstacle|door|bossdoor|gate|bar), (\d+), (\d+)", text):
            x, y = int(x), int(y)
            up = (x, y - 1) if (x, y - 1) in stairs else None
            sides = [((x, y + 1), up), ((x - 1, y), up), ((x + 1, y), up)] if up else [((x, y + 1), (x, y - 1)), ((x + 1, y), (x - 1, y))]
            for a, b in sides:
                reached = _walked(g, *a, x - 2, y - 2, 5, 5)
                if reached:
                    seen += 1
                    t.check(f"{floor} {what} {x} {y} : from {a} to {b}", b not in reached)
    t.check("some", seen > 3, seen)
    g.warp(*PLACE)


def brambles(g, t):
    """The thicket, the lianas : the feet are only where the blocks are open, no gap to slip or to be held in."""
    for seed in range(2 + t.seed, 12 + t.seed):
        _, floors = _put(g, "arbre", seed)
        found = [(floor, *map(int, m)) for floor, text in floors for m in re.findall(r"puzzle.miniska, room, ([01]), (\d+), (\d+)", text)]
        if found:
            break
    for floor, kind, x0, y0 in found:
        g.warp(floor, x0 + 8, y0 + 11)
        g.wait(400)
        things = set()
        for x in range(x0 + 1, x0 + 16):
            row = g.eval(f'r = ""\nfor(y = {y0 + 2}\n y < {y0 + 12}\n y = y + 1) do\nif Map.blockFree({x}, y)\nr = r + "."\nelse\nr = r + "#"\nend\nend\nDev.reply(r)')
            things |= {(x, y0 + 2 + k) for k, c in enumerate(row) if c == "#"}
        # (Where the player stands is not closed)
        things.discard((x0 + 8, y0 + 11))
        open_, queue = {(x0 + 8, y0 + 11)}, [(x0 + 8, y0 + 11)]
        for x, y in queue:
            for n in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if x0 < n[0] < x0 + 16 and y0 + 1 < n[1] < y0 + 12 and n not in things and n not in open_:
                    open_.add(n)
                    queue.append(n)
        reached = {b for b in _walked(g, x0 + 8, y0 + 11, x0, y0, 17, 13) if x0 < b[0] < x0 + 16 and y0 + 1 < b[1] < y0 + 12}
        # (Leaning on a thing from above, its feet are on its block : a block beside what is open)
        wrong = {b for b in reached - open_ if b not in things or not any((b[0] + dx, b[1] + dy) in open_ for dx, dy in ((0, -1), (0, 1), (1, 0), (-1, 0)))}
        t.check(f"{floor} {kind} at {x0} {y0}", not wrong, sorted(wrong)[:6])
        t.check("what is open is walked", open_ <= reached | things, sorted(open_ - reached)[:6])
    t.check("some", found)
    g.warp(*PLACE)
