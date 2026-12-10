"""What the cases share (tools/case, tools/cases/*.py) : where they are played, the player free, a team, no storm."""
import math

import spots
from sadlib import Failure, species

# The places of save1, found in its world (tools/spots.py) : an open field out of the region of the start, the healing center of the village
# of the start, an open block by the start
S = spots.load()
PLACE = spots.at(S["place"])
ROOM = (S["room"], 11, 8)
VILLAGE = spots.at(S["village"])
# The species the cases play, by what they are for (tests/species.ini, a pack's own with SAD_PACKS : sadlib.species())
SP = species()
FIRE, BIRD, SPARK, GROUND, GRASS, MIND = SP["FIRE"], SP["BIRD"], SP["SPARK"], SP["GROUND"], SP["GRASS"], SP["MIND"]
FIRE2, FIGHT, ROCK = SP["FIRE2"], SP["FIGHT"], SP["ROCK"]
RAT, RAT2, SPLASHER, STURDY, CLAWS, BATTERY = SP["RAT"], SP["RAT2"], SP["SPLASHER"], SP["STURDY"], SP["CLAWS"], SP["BATTERY"]


def _num(g, code):
    return int(g.eval(f"({code}: string)"))


def _list(g, code):
    return [int(v) for v in g.eval(f'r = ""\n{code} | (v, k) do\nr = r + (v: string) + " "\nend\nDev.reply(r)').split()]


def _quiet(g):
    """Fights played to their end, messages closed."""
    for _ in range(120):
        if g.talking():
            g.press("Return", 3)
            g.wait(250)
        elif g.fighting():
            g.wait(500)
        else:
            return


def _wait(g, ms, step=500):
    for _ in range(0, ms, step):
        g.wait(step)
        _quiet(g)


def _until(g, ok, ms, step=500):
    for _ in range(0, ms, step):
        if ok():
            return True
        g.wait(step)
        _quiet(g)
    return ok()


def _team(g, *species, level=60):
    g.eval('for(i = 0\n i < 6\n i = i + 1) do\nParty.release(0)\nend\nDev.reply("")')
    for k, s in enumerate(species):
        g.eval(f'Party.addCreature({s})\nParty.setLevel({k}, {level})\nDev.reply("")')
    _quiet(g)


def _scene(g, seed, quiet=False):
    """No storm, nothing wild, its dice ; once the player is free. "quiet" : none comes of itself either (Map.quiet : a long walk, a prompt
    open, a wild chromis arriving would charge into the case)."""
    for _ in range(60):
        _quiet(g)
        if g.eval(f"(Map.scene({seed}): string)") == "true":
            g.eval(f'Map.quiet({"true" if quiet else "false"})\nDev.reply("")')
            return
        g.wait(250)
    raise Failure("the player is not free")


def _place(g, distance):
    g.eval(f'Map.placeStorm({distance})\nDev.reply("")')
    g.wait(300)
    _quiet(g)


def _has_etude(g, first, second):
    """Whether the world has an Etude between two lands (a layout without one : Data/World/etudes.miniska, the base's Marees an island)."""
    try:
        _etude(g, first, second)
        return True
    except Failure:
        return False


def _etude(g, first, second):
    """The Etude between two lands (the crossing of the borders, tools/cases dam, kiln) : its index, its middle, the stones of their banks."""
    lines = open(f"{g.folder}/Saves/save1/World/borders.txt").read().split("\n")
    top = next(i for i, line in enumerate(lines) if line.startswith("crossings")) + 1
    for k, line in enumerate(lines[top:top + int(lines[top - 1].split()[1])]):
        a, b, ax, ay, sax, say, sbx, sby = map(int, line.split()[:8])
        if {a, b} == {first, second}:
            stones = {a: (sax, say), b: (sbx, sby)}
            return k, (ax, ay), stones[first], stones[second]
    raise Failure(f"no Etude between {first} and {second}")


def _free(g, x, y):
    for r in range(0, 5):
        for j in range(-r, r + 1):
            for i in range(-r, r + 1):
                if max(abs(i), abs(j)) == r and g.eval(f"Dev.reply((Map.blockFree({x + i}, {y + j}): string))") == "true" \
                        and g.eval(f"Dev.reply((Map.blockHasProperty(0, {x + i}, {y + j}, 1): string))") == "false":
                    return x + i, y + j
    return x, y


def _etude_end(g, middle, stone, other):
    """The bank of a stone, on the way through : beyond its end (the way runs from a stone to the other)."""
    dx, dy = stone[0] - other[0], stone[1] - other[1]
    n = math.hypot(dx, dy) or 1
    return _free(g, round(middle[0] + dx / n * 11), round(middle[1] + dy / n * 11))


def _warp(g, x, y, seed=1):
    """A block of the world (the Etudes : their long walks, no wild chromis comes of itself meanwhile)."""
    g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
    g.wait(400)
    _scene(g, seed, quiet=True)


def _walk(g, x, y):
    # (Along the water, the trainer brushes it : the message of the surf, once a game (Levels/surf.miniska told), holds it ; closed, on)
    for _ in range(3):
        _quiet(g)
        got = g.eval(f"Dev.reply(Walker.to({x}, {y}))", timeout=120)
        if got == "arrived" or not g.talking():
            break
    _quiet(g)
    return got


def _closed(g, x, y):
    """No way to the block as things are (Walker.way, at once : Walker.to looks a minute for a way that opens, 8 to 10 s a check)."""
    _quiet(g)
    # (Its search reaches 90 blocks around the trainer : farther, "no way" would say nothing)
    px, py, _ = g.where()
    if max(abs(x - px), abs(y - py)) > 85:
        return False, f"too far for Walker.way : {x} {y} from {px} {py}"
    got = g.eval(f"Dev.reply(Walker.way({x}, {y}))")
    return got.startswith("no way"), got


def _use(g, x, y):
    _quiet(g)
    got = g.eval(f"Dev.reply(Walker.use({x}, {y}, -1))", timeout=120)
    _quiet(g)
    return got


def _stone(g, k, season, tints=15):
    """A stone of the crossing k painted a season, as chosen there (Levels/crossing.miniska paint : its first drop paid, the place entered
    again) : the order of the seasons at the stone tells nothing, the cases choose by name."""
    _quiet(g)
    g.eval(f'Engine.script("./Levels/crossing.miniska", ["paint", "{k}", "{tints}", "{season}"])\nDev.reply("")')
    for _ in range(20):
        g.wait(250)
        if g.talking():
            g.press("Return", 3)
        elif _num(g, f'Engine.variable("passage_{k}")') == season + 1:
            break
    # (The season is set first : then the place comes again, behind a transition, and the message after it)
    _wait(g, 1500, 250)
