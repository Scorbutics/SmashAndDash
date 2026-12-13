#!/usr/bin/env python3
"""tools/spots.py [--find] [sh] : the places of the test worlds the checks go to, found in the worlds themselves. A spot is said by what
it is (an open field, a terrace one climbs, a nook, the cave of the Marees), never by its numbers : they are found with the border lab
(build/bin/sad_border_lab) and by asking a running game (what it is tried : the climb is climbed), then kept in build/spots/<key>.json.
The key is made of the sources of the generator and of this file : a world that changes is searched again by itself, the first time
a spot is asked (about 1 min). --find : searched again now. "sh" : the spots as shell variables (tools/doctor). A spot not found : it
fails, with its name.

In Python : import spots ; S = spots.load() ; S["village"] ..."""
import fcntl
import glob
import hashlib
import json
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sadlib import ROOT, Failure, Game, down, mine, up  # noqa: E402

SEED = 7            # save1
CHUNK, REGION = 40, 320
BED = 64            # the property of a dry bed (chunks::BedProperty)
_loaded = None


def key():
    h = hashlib.sha1(open(os.path.abspath(__file__), "rb").read())
    for d in ("Generation", "Dungeon", "Borders"):
        for p in sorted(glob.glob(f"{ROOT}/src/src/Game/Gameplay/World/{d}/*")):
            h.update(open(p, "rb").read())
    for p in sorted(glob.glob(f"{ROOT}/Resources/Worldgen/*.txt") + glob.glob(f"{ROOT}/Resources/Worldgen/rooms/*")):
        h.update(open(p, "rb").read())
    return h.hexdigest()[:10]


def load(again=False):
    """The spots of the world as it is generated now (searched the first time, whoever asks first)."""
    global _loaded
    if _loaded and not again:
        return _loaded
    os.makedirs(f"{ROOT}/build/spots", exist_ok=True)
    path = f"{ROOT}/build/spots/{key()}.json"
    with open(f"{ROOT}/build/spots/lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if again or not os.path.exists(path):
            print("spots : the world changed, its places searched (about 1 min)", file=sys.stderr, flush=True)
            # (The spots are the base's : its world, whatever the packs of the game that asks, SAD_PACKS left out of the search)
            packs = os.environ.pop("SAD_PACKS", None)
            try:
                found = find()
            finally:
                if packs is not None:
                    os.environ["SAD_PACKS"] = packs
            with open(path + ".part", "w") as out:
                json.dump(found, out, indent=1)
            os.replace(path + ".part", path)
        _loaded = json.load(open(path))
    return _loaded


def at(block):
    """A block of the world as a warp wants it : its map, its block there."""
    return f"w_{block[0] // CHUNK}_{block[1] // CHUNK}", block[0] % CHUNK, block[1] % CHUNK


def _lab(*args):
    out = subprocess.run([f"{ROOT}/tools/border-lab", *[str(a) for a in args]], capture_output=True, text=True, timeout=120)
    if out.returncode:
        raise Failure(f"border-lab {args} : {out.stdout} {out.stderr}")
    return out.stdout


_LABS = {}


def _start_labs():
    """The route lab's answers the search needs (its show, the Beyond's peak map), started at once beside the game's search."""
    for name, args in (("show", ["show", str(SEED)]), ("peakmap", ["peakmap", str(SEED), "Beyond", "0"]), ("ring", ["ring", str(SEED), "1"])):
        if name not in _LABS:
            # (The rings of the peaks : their kinds are the packs', laid as the game lays them, the packs that come with it at least)
            env = dict(os.environ, SAD_PACKS=os.environ.get("SAD_PACKS", "")) if name == "ring" else None
            _LABS[name] = subprocess.Popen([f"{ROOT}/tools/route-lab", *args], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, env=env)


def _route(name):
    """The output of one of them (waited for ; read once)."""
    _start_labs()
    lab = _LABS[name]
    if not isinstance(lab, str):
        _LABS[name] = lab.communicate(timeout=300)[0]
    return _LABS[name]


def _peak(land):
    """The summit of the peak of a land (World/Dungeon/Places peaks, tools/route-lab show) : x, y."""
    out = _route("show")
    m = re.search(rf"^  {land} peak : (-?\d+) (-?\d+)", out, re.M)
    if not m:
        raise Failure(f"route-lab : no peak of the {land}")
    return int(m.group(1)), int(m.group(2))


def _volcano():
    """The volcano of the Forges (its kind of peak packs/forges/Data/World/peaks/lava.ini : World/Dungeon/Places rings, tools/route-lab ring) :
    its spring, a block before the arc its stream floods
    (outside, closed off in another season), one inside reached across it only, its summit (the middle of its rings, its crater near it) :
    {what : [x, y]}."""
    out = _route("ring")
    spring = re.search(r"spring (-?\d+) (-?\d+)", out)
    summit = re.search(r"summit (-?\d+) (-?\d+)", out)
    by = re.search(r"^by the arc : (-?\d+) (-?\d+)", out, re.M)
    inside = re.search(r"^inside : (-?\d+) (-?\d+)", out, re.M)
    if not spring or not by or not inside or not summit:
        raise Failure(f"route-lab : the volcano {out}")
    return {"spring": [int(v) for v in spring.groups()], "by": [int(v) for v in by.groups()], "inside": [int(v) for v in inside.groups()],
            "summit": [int(v) for v in summit.groups()]}


def _haunted():
    """The door of the haunted house of the Pinceaux (a hook of their pack, its need "haunt" : packs/pinceaux/Data/World/regions/haunted.miniska ;
    tools/biome-lab hooks : the region it asks, then that region built as the game does) : x, y."""
    lab = [f"{ROOT}/tools/biome-lab", "hooks", str(SEED)]
    out = subprocess.run(lab, capture_output=True, text=True, timeout=120).stdout
    m = re.search(r"^  region (-?\d+) (-?\d+) \(\w+\) : haunted asks", out, re.M)
    if not m:
        raise Failure(f"biome-lab : no haunted house asked {out[-400:]}")
    out = subprocess.run(lab + [m.group(1), m.group(2)], capture_output=True, text=True, timeout=180).stdout
    door = re.search(r"\(world (-?\d+) (-?\d+)\) : Levels/teleport\.miniska, w_hantee_", out)
    if not door:
        raise Failure(f"biome-lab : the haunted house not built in its region {out[-400:]}")
    return int(door.group(1)), int(door.group(2))


def _valley():
    """The valley's outpost, camp and lookout tower (World/Dungeon/Places valleyNeutrals, tools/route-lab show) : {what : [x, y]}."""
    out = _route("show")
    found = {what: [int(x), int(y)] for what, x, y in re.findall(r"^  Valley (\w+) : (-?\d+) (-?\d+)", out, re.M)}
    if set(found) != {"outpost", "camp", "lookout"}:
        raise Failure(f"route-lab : the valley's places {found}")
    return found


def _beyond_summit():
    """The summit of the peak of the Beyond of the square of the start (Places beyondPeak, the cairn's block : tools/route-lab peakmap) : x, y."""
    out = _route("peakmap")
    m = re.search(r"summit (-?\d+) (-?\d+)", out)
    if not m:
        raise Failure(f"route-lab : no summit of the Beyond's peak : {out}")
    return int(m.group(1)), int(m.group(2))


class Area:
    """The blocks of a window as the game has them : "~" water, "." free, "#" not."""

    def __init__(self, x0, y0, rows):
        self.x0, self.y0, self.rows = x0, y0, rows
        self.w, self.h = len(rows[0]), len(rows)

    def at(self, x, y):
        if 0 <= x - self.x0 < self.w and 0 <= y - self.y0 < self.h:
            return self.rows[y - self.y0][x - self.x0]
        return "#"

    def free(self, x, y):
        return self.at(x, y) == "."

    def clear(self, x, y, rx, ry):
        return all(self.free(x + i, y + j) for i in range(-rx, rx + 1) for j in range(-ry, ry + 1))

    def blocks(self, near):
        """Its blocks, the nearest to "near" first."""
        all_ = [(self.x0 + i, self.y0 + j) for j in range(self.h) for i in range(self.w)]
        return sorted(all_, key=lambda p: (abs(p[0] - near[0]) + abs(p[1] - near[1]), p[1], p[0]))


class Search:
    def __init__(self, g):
        self.g, self.last = g, time.time()

    def told(self, what):
        """A line as each is found, with its time (where a search is slow)."""
        print(f"spots : {what} ({time.time() - self.last:.0f} s)", file=sys.stderr, flush=True)
        self.last = time.time()

    def go(self, block):
        """There, its chunks loaded, nothing wild around."""
        for _ in range(60):
            if self.g.talking():
                self.g.press("Return", 3)
            elif not self.g.fighting():
                break
            self.g.wait(250)
        self.g.warp(*at(block))
        self.g.wait(500)
        for _ in range(20):
            if self.g.eval("(Map.scene(1): string)") == "true":
                break
            self.g.wait(250)
        self.g.eval('Map.quiet(true)\nDev.reply("")')

    def look(self, x0, y0, w, h):
        code = (f'r = ""\nfor(y = {y0}\n y < {y0 + h}\n y = y + 1) do\nfor(x = {x0}\n x < {x0 + w}\n x = x + 1) do\n'
                'if Map.blockHasProperty(0, x, y, 1)\nr = r + "~"\nelse if Map.blockFree(x, y)\nr = r + "."\nelse\nr = r + "#"\nend\n'
                'end\nr = r + "|"\nend\nDev.reply(r)')
        return Area(x0, y0, [row for row in self.g.eval(code).split("|") if row])

    def where(self, area, test):
        """The blocks of a window that "test" (skalang, of x and y) says, all asked at once."""
        code = (f'r = ""\nfor(y = {area.y0}\n y < {area.y0 + area.h}\n y = y + 1) do\nfor(x = {area.x0}\n x < {area.x0 + area.w}\n x = x + 1) do\n'
                f'if {test}\nr = r + "1"\nelse\nr = r + "0"\nend\nend\nend\nDev.reply(r)')
        got = self.g.eval(code)
        return {(area.x0 + i % area.w, area.y0 + i // area.w) for i, v in enumerate(got) if v == "1"}

    def chunk(self, cx, cy):
        """The 3 x 3 chunks around one, the trainer at its middle."""
        self.go((cx * CHUNK + 20, cy * CHUNK + 20))
        return self.look((cx - 1) * CHUNK, (cy - 1) * CHUNK, 3 * CHUNK, 3 * CHUNK)

    def first(self, what, chunks, ok, test=None):
        """The first block ok(area, x, y) says (and "test" in the game : where), in these chunks (and those around each), the nearest to its
        middle first."""
        for cx, cy in chunks:
            area = self.chunk(cx, cy)
            said = self.where(area, test) if test else None
            for x, y in area.blocks((cx * CHUNK + 20, cy * CHUNK + 20)):
                if (said is None or (x, y) in said) and ok(area, x, y):
                    self.told(what)
                    return [x, y]
        raise Failure(f"spots : no {what} around the chunks {chunks}")


def _rings(cx, cy, reach, step=2):
    out = [(cx, cy)]
    for r in range(1, reach + 1):
        out += [(cx + i * step, cy + j * step) for j in range(-r, r + 1) for i in range(-r, r + 1) if max(abs(i), abs(j)) == r]
    return out


def _places():
    """The dungeons and the places of save1 (tools/border-lab places)."""
    text = _lab("places", SEED)
    masterpieces = {m[0]: [int(m[1]), int(m[2])] for m in re.findall(r"^masterpiece (\w+) : region (\d+) (\d+)", text, re.M)}
    holes = [[int(a), int(b)] for a, b in re.findall(r"^blank hole at (\d+) (\d+)", text, re.M)]
    lake = re.search(r"^frozen lake at (\d+) (\d+)", text, re.M)
    tower = re.search(r"^white tower at (\d+) (\d+)", text, re.M)
    return masterpieces, holes, [int(v) for v in lake.groups()], [int(v) for v in tower.groups()]


def _border(search, start, valley):
    """Out of the valley across its paper, east of the start, else west (a land of the ring behind a moat has none on its side) : a row
    of the valley, its paper, the land beyond (a block of each, 14 and 29 past the first of the paper)."""
    why = []
    for d in (1, -1):
        for dy in (0, -4, 4, -8, 8, -14, 14, -22, 22, -30, 30):
            y = start[1] + dy
            x0 = start[0] + valley - 60 if d > 0 else start[0] - valley - 70
            row = _lab("land", SEED, x0, y, 130, 1).split("\n")[0]
            m = re.search(r"\.(#{12,22})[RFPM]{16}", row) if d > 0 else re.search(r"[RFPM]{16}(#{12,22})\.", row)
            if not m:
                why.append(f"{y} {'east' if d > 0 else 'west'} : no paper in the lab")
                continue
            # (Its first block of paper from the valley's side)
            paper = x0 + m.start(1) if d > 0 else x0 + m.end(1) - 1
            base, middle, beyond = paper - 6 * d, paper + 8 * d, paper + 23 * d
            search.go((base - 4 * d, y))
            area = search.look(min(base - 4 * d, base + 36 * d), y, 40, 1)
            if not area.free(base, y) or area.free(middle, y):
                why.append(f"{y} : before drawing, base {area.at(base, y)} paper {area.at(middle, y)}")
                continue
            search.g.set("bords_dessines", 1)
            search.go((base - 20 * d, y))
            search.go((base, y))
            drawn = search.look(min(base, base + 29 * d), y, 30, 1)
            walked = search.g.eval(f"Dev.reply(Walker.to({beyond}, {y}))", timeout=120) if drawn.free(middle, y) and drawn.free(beyond, y) else "not tried"
            # (Across the paper, on the land, but that block of it behind a tree, a cliff : the block reached, past the paper, is the land's)
            reached = re.match(r"no way : from (-?\d+) (-?\d+)", walked)
            past = x0 + m.end(1) if d > 0 else x0 + m.start(1) - 1
            if reached and (int(reached.group(1)) - past) * d >= 0:
                land = (int(reached.group(1)), int(reached.group(2)))
                search.go((base, y))
                walked = search.g.eval(f"Dev.reply(Walker.to({land[0]}, {land[1]}))", timeout=120)
            else:
                land = (beyond, y)
            search.g.set("bords_dessines", 0)
            search.go((start[0], start[1]))
            if walked == "arrived":
                return {"base": [base, y], "paper": [middle, y], "beyond": list(land)}
            why.append(f"{y} : drawn, paper {drawn.at(middle, y)} beyond {drawn.at(beyond, y)}, walked {walked}")
    raise Failure("spots : no way out of the valley across the paper, east nor west of the start (" + " ; ".join(why) + ")")


def _climbable(search, chunks, old=None, within=None):
    """A block at the foot of a terrace, 3 blocks of it, climbed to try ; "within" : (x, y, r), r blocks of that block at most."""
    g = search.g
    log = lambda: open(f"{g.folder}/stdout.log", errors="replace").read().count("Climb : up a terrace")
    foot = lambda area, x, y: (area.free(x, y) and area.free(x, y + 1) and area.at(x, y - 1) == "#" and area.free(x, y - 3) and area.free(x, y - 4)
                               and area.at(x - 1, y - 1) == "#" and area.at(x + 1, y - 1) == "#")

    def climbed(x, y):
        search.go((x, y))
        before = log()
        g.eval('Character.setDirection(Engine.entity("trainer"), 2)\nDev.reply("")')
        g.press("w", 40)
        g.wait(900)
        return log() > before and g.where()[1] <= y - 3

    # (The one of the search before, first : still among the chunks searched, the peak may have moved since)
    chunks = list(chunks)
    near = lambda x, y: within is None or abs(x - within[0]) + abs(y - within[1]) <= within[2]
    if old and (old[0] // CHUNK, old[1] // CHUNK) in chunks and near(*old) and foot(search.chunk(old[0] // CHUNK, old[1] // CHUNK), *old) and climbed(*old):
        return list(old)
    tried = 0
    for cx, cy in chunks:
        area = search.chunk(cx, cy)
        for x, y in [(x, y) for x, y in area.blocks((cx * CHUNK + 20, cy * CHUNK + 20)) if near(x, y) and foot(area, x, y)][:12]:
            tried += 1
            if climbed(x, y):
                return [x, y]
    raise Failure(f"spots : no terrace climbed of {tried} tried")


def _nook(area, x, y):
    # (Walls above, below and on its right : its only way out on its left, 3 blocks free)
    return area.free(x, y) and all(area.free(x - k, y) for k in (1, 2, 3)) and area.at(x + 1, y) == "#" and area.at(x, y - 1) == "#" and area.at(x, y + 1) == "#"


def _shore(search, chunks, old=None):
    """A block of a bank with water on its right half only : not free to a swimmer, the ground free beside it, water on its right ; stood
    on (not on the water), pushed right from there the middle of the hitbox of its drawing goes over the water (tools/cases/walk.py shore)."""
    g = search.g
    bank = lambda area, x, y: area.at(x, y) == "#" and area.at(x + 1, y) == "~" and area.free(x - 1, y) and (area.free(x, y - 1) or area.free(x, y + 1))

    def tried(x, y):
        search.go((x, y))
        if g.where()[:2] != (x, y) or g.variable("surfing") != 0:
            return False
        g.press("D", 10)
        at = g.position()
        return g.eval(f"(Map.blockHasProperty(0, {(at[0] + 36) // 48}, {(at[1] + 24) // 48}, 1): string)") == "true" and g.variable("surfing") == 0

    # (The one of the search before, first : a change of the generator moves few of them)
    if old and bank(search.chunk(old[0] // CHUNK, old[1] // CHUNK), *old) and tried(*old):
        search.told("end of a channel, as before")
        return list(old)
    for cx, cy in chunks:
        area = search.chunk(cx, cy)
        for x, y in [(x, y) for x, y in area.blocks((cx * CHUNK + 20, cy * CHUNK + 20)) if bank(area, x, y)][:6]:
            if tried(x, y):
                search.told("end of a channel")
                return [x, y]
    raise Failure("spots : no end of a channel")


def _sea(area, x, y):
    return all(area.at(x + i, y + j) == "~" for i in range(-4, 5) for j in range(-3, 4))


def _trunk(area, x, y):
    # (A trunk alone : free around it, 3 blocks west, 6 east)
    return area.at(x, y) == "#" and all(area.free(x + i, y + j) for i in range(-3, 7) for j in range(-2, 3) if (i, j) != (0, 0))


def _across(search, start):
    """A row of the chunk of the start walked from its block 38 into the next chunk, 20 blocks."""
    cx, cy = start[0] // CHUNK, start[1] // CHUNK
    for dcx, dcy in ((0, 0), (0, -1), (0, 1), (-1, 0), (1, 0), (-1, -1), (1, 1)):
        area = search.chunk(cx + dcx, cy + dcy)
        left = (cx + dcx) * CHUNK
        for j in sorted(range(2, CHUNK - 2), key=lambda j: abs(j - 20)):
            y = (cy + dcy) * CHUNK + j
            if all(area.free(left + k, y) for k in range(36, 60)):
                return [left + 38, y]
    raise Failure("spots : no row walked across two chunks")


def _dried(search, start):
    """In the region of the start : a block of water in spring that is a walked bed in summer, a block of the ground by it, and a chunk
    near that has a heap of leaves in autumn."""
    g = search.g
    rx, ry = start[0] // REGION, start[1] // REGION
    variable = f"season_{rx}_{ry}"
    home = (start[0], start[1])
    chunks = [(cx, cy) for cx, cy in _rings(start[0] // CHUNK, start[1] // CHUNK, 3) if cx // 8 == rx and cy // 8 == ry]
    for cx, cy in chunks:
        season = lambda s: (g.set(variable, s), search.go((rx * REGION + 5, ry * REGION + 5)), search.chunk(cx, cy))[-1]
        spring = season(1)
        water = [p for p in spring.blocks((cx * CHUNK + 20, cy * CHUNK + 20)) if spring.at(*p) == "~" and p[0] // REGION == rx and p[1] // REGION == ry]
        if not water:
            continue
        summer = season(2)
        beds = [p for p in water if summer.free(*p)]
        for bed in beds[:40]:
            if g.eval(f"(Map.blockHasProperty(0, {bed[0]}, {bed[1]}, {BED}): string)") != "true":
                continue
            ground = next((p for p in spring.blocks(bed) if spring.clear(p[0], p[1], 1, 1) and p[0] // REGION == rx and p[1] // REGION == ry), None)
            if ground is None or abs(ground[0] - bed[0]) + abs(ground[1] - bed[1]) > 30:
                continue
            season(3)
            search.go(ground)
            heap = None
            for hx, hy in _rings(ground[0] // CHUNK, ground[1] // CHUNK, 1, 1):
                if g.eval(f'(Engine.exists(Engine.entity("feuilles_w_{hx}_{hy}")): string)') == "true":
                    heap = f"feuilles_w_{hx}_{hy}"
                    break
            g.set(variable, 0)
            search.go(home)
            if heap:
                return {"variable": variable, "water": bed, "ground": ground, "heap": heap}
            break
    g.set(variable, 0)
    raise Failure("spots : no shallow water of the region of the start with a heap by it")


def _ink(search, start, old=None):
    """A chunk with a mark of invisible ink, far from the start, where nothing is painted : seen with the lantern."""
    g = search.g
    g.eval('Bag.add(18, 1)\nDev.reply("")')
    cx, cy = (start[0] - 2000) // CHUNK, (start[1] - 150) // CHUNK
    # (The chunk of the search before, first)
    rings = _rings(cx, cy, 4)
    if old:
        rings = [(old[0] // CHUNK, old[1] // CHUNK)] + rings
    for x, y in rings:
        search.go((x * CHUNK + 20, y * CHUNK + 20))
        for i in range(-1, 2):
            for j in range(-1, 2):
                if g.eval(f'(Engine.exists(Engine.entity("encre_{x + i}_{y + j}")): string)') == "true":
                    g.eval('Bag.remove(18, 1)\nDev.reply("")')
                    return [(x + i) * CHUNK + 20, (y + j) * CHUNK + 20]
    raise Failure("spots : no mark of invisible ink far from the start")


def _healing_center(world, near):
    """The room of the healing center of the village of the start : the one of the nurse (Levels/nurse, the rack), nearest."""
    rooms = []
    for path in glob.glob(f"{world}/w_room_*/*E.txt"):
        if "nurse" in open(path, errors="replace").read():
            name = os.path.basename(os.path.dirname(path))
            x, y = [int(v) for v in name.split("_")[2:]]
            rooms.append((abs(x - near[0]) + abs(y - near[1]), name))
    if not rooms:
        raise Failure("spots : no healing center written around the start")
    return min(rooms)[1]


def _floor(search, name):
    """A block of a floor of a dungeon with free ground 3 blocks around it (tools/reach-sweep puts an object there) : its block there."""
    g = search.g
    g.warp(name, 20, 20)
    g.wait(800)
    ox, oy = [int(v) for v in g.eval('Dev.reply((Map.originX(): string) + " " + (Map.originY(): string))').split()]
    area = search.look(ox, oy, 70, 60)
    for x, y in area.blocks((ox + 35, oy + 30)):
        if area.clear(x, y, 3, 3):
            return [x - ox, y - oy]
    raise Failure(f"spots : no room for an object on the floor {name}")


def _before():
    """The places of the search before (the newest other one in build/spots) : each slow finder tries its answer first."""
    others = [p for p in glob.glob(f"{ROOT}/build/spots/*.json") if os.path.basename(p) != f"{key()}.json"]
    if not others:
        return {}
    try:
        return json.load(open(max(others, key=os.path.getmtime)))
    except (OSError, ValueError):
        return {}


def find():
    before = _before()
    _start_labs()
    masterpieces, holes, lake, tower = _places()
    draw = _lab("draw", SEED, f"{ROOT}/build/spots/borders{SEED}.png")
    m = re.search(r"start \((\d+), (\d+)\) moved \d+ valley (\d+)", draw)
    centre, valley = (int(m.group(1)), int(m.group(2))), int(m.group(3))
    run = mine("spots")
    down(run)
    up(run, "--env", "SAD_BATTLE_AUTOPLAY=1", "--env", "SKA_VSYNC=0")
    g = Game(run)
    try:
        g.speed(20)
        g.eval("Walker.settle()")
        search = Search(g)
        x, y, name = g.where()
        start = [x, y]
        world = f"{g.folder}/Saves/save1/World"
        cx, cy = x // CHUNK, y // CHUNK
        s = {"seed": SEED, "start": start, "start_map": name, "centre": list(centre), "valley": valley, "lake": lake, "tower": tower}
        s["room"] = _healing_center(world, centre)
        s["village"] = search.first("open block of the village of the start", [(cx, cy), (cx, cy + 1), (cx, cy - 1)], lambda a, i, j: a.clear(i, j, 2, 2),
                                    "Map.village(x, y)")
        s["meadow"] = search.first("open meadow near the start", _rings(cx, cy, 3), lambda a, i, j: a.clear(i, j, 3, 3),
                                   "Map.biome(x, y) == 0 && Map.biome(x - 6, y) == 0 && Map.biome(x + 6, y) == 0")
        s["across"] = _across(search, start)
        # (Out of the region of the start, 12 chunks east ; the others from there)
        out = (cx + 12, cy)
        s["place"] = search.first("open field out of the region of the start", [out, (cx + 12, cy + 2), (cx + 12, cy - 2)],
                                  lambda a, i, j: a.clear(i, j, 4, 4) and all(a.free(i, j + k) for k in range(30)))
        s["beside"] = search.first("open block east of it", [(s["place"][0] // CHUNK + 1, s["place"][1] // CHUNK)],
                                   lambda a, i, j: a.clear(i, j, 3, 3) and i // CHUNK == s["place"][0] // CHUNK + 1)
        s["far"] = search.first("open block far south west", [(cx - 3, cy + 6), (cx - 5, cy + 6)], lambda a, i, j: a.clear(i, j, 3, 3))
        s["farther"] = search.first("open block far south east", [(cx + 23, cy + 29), (cx + 25, cy + 27)], lambda a, i, j: a.clear(i, j, 3, 3))
        s["trunk"] = search.first("trunk alone", [(s["place"][0] // CHUNK, s["place"][1] // CHUNK)] + _rings(cx + 12, cy, 4) + _rings(cx, cy, 4), _trunk)
        s["nook"] = search.first("nook", _rings(cx, cy, 3), _nook)
        s["sea"] = search.first("open water", _rings(cx, cy, 6), _sea)
        # (By that water first : a shore is found at once there, else in minutes)
        wx, wy = s["sea"][0] // CHUNK, s["sea"][1] // CHUNK
        s["shore"] = _shore(search, _rings(wx, wy, 2, 1) + _rings(cx, cy, 5), before.get("shore"))
        s["pit"] = _climbable(search, _rings(cx - 2, cy - 1, 5) + _rings(cx + 12, cy, 4), before.get("pit"))
        search.told("the climb")
        s["dried"] = _dried(search, start)
        search.told("the dried water")
        s["border"] = _border(search, centre, valley)
        search.told("the way east")
        s["ink"] = _ink(search, start, before.get("ink"))
        search.told("the ink")
        s["hole"] = min(holes, key=lambda p: abs(p[0] - x) + abs(p[1] - y))
        rx, ry = centre[0] // REGION, centre[1] // REGION
        s["dungeons"] = {"tree": f"w_arbre_{rx}_{ry}"}
        for kind, (i, j) in masterpieces.items():
            s["dungeons"][kind] = f"w_{kind}_{i}_{j}"
        s["object"] = _floor(search, f"{s['dungeons']['tree']}_0")
        # (A terrace on the peak of the Racines : found climbing with the crampons ; tools/cases/peak.py climbs it without, then with them)
        px, py = _peak("Racines")
        g.eval("Bag.add(51, 1)\nDev.reply(\"\")")
        inside = [(i, j) for i, j in _rings(px // CHUNK, py // CHUNK, 4, 1) if (i * CHUNK) // REGION == px // REGION and (j * CHUNK) // REGION == py // REGION]
        # (Under its eternal snow : about 42 blocks around its summit, Infinite::InSnow, its line wavy)
        s["peak_climb"] = _climbable(search, inside, before.get("peak_climb"), (px, py, 36))
        g.eval("Bag.remove(51, 1)\nCharacter.setEndurance(1100)\nDev.reply(\"\")")
        s["peak"] = [px, py]
        s["beyond_summit"] = list(_beyond_summit())
        s["valley"] = _valley()
        s["volcano"] = _volcano()
        s["haunted"] = list(_haunted())
        search.told("the climb of a peak")
    finally:
        down(run)
    return s


def shell(s):
    """The spots tools/doctor wants, as shell variables."""
    room = s["room"]
    chunk, lx, ly = at(s["across"])
    nx = f"w_{s['across'][0] // CHUNK + 1}_{s['across'][1] // CHUNK}"
    ground, gx, gy = at(s["dried"]["ground"])
    values = {
        "START_MAP": s["start_map"], "ROOM": room,
        "ACROSS_MAP": chunk, "ACROSS_X": lx, "ACROSS_Y": ly, "ACROSS_WX": s["across"][0], "ACROSS_WY": s["across"][1], "NEXT_MAP": nx,
        "GROUND_MAP": ground, "GROUND_X": gx, "GROUND_Y": gy, "WATER_X": s["dried"]["water"][0], "WATER_Y": s["dried"]["water"][1],
        "SEASON_VAR": s["dried"]["variable"], "HEAP": s["dried"]["heap"],
        "TREE": s["dungeons"]["tree"], "OBJECT_X": s["object"][0], "OBJECT_Y": s["object"][1],
    }
    return "\n".join(f"{k}={v}" for k, v in values.items())


if __name__ == "__main__":
    begun = time.time()
    found = load("--find" in sys.argv)
    if "sh" in sys.argv:
        print(shell(found))
    else:
        print(json.dumps(found, indent=1))
        print(f"({time.time() - begun:.0f} s)", file=sys.stderr)
