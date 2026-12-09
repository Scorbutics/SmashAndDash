"""The places of the world (WorldState::placeAt, Map.place : the valley, a land, the Beyond, a Blank island ; SCRIPTING.md "The places") : the
brush paints less far from the valley (8 blocks, 5 in the Beyond, 2 on a Blank island), the wild chromis of the Beyond and more those of a Blank
island are bolder (Data/Battle/encounters.miniska attitude, sight)."""
import subprocess

from caselib import RAT, _num, _quiet, _scene, _team, _warp, S
from sadlib import Failure

VALLEY, LAND, BEYOND, BLANK = 0, 1, 2, 3
SEED = 7
RATTATA = RAT


def _islands():
    """The Blank islands of save1's world (tools/border-lab places : the 5 x 5 squares around the start), the nearest first."""
    out = subprocess.run(["tools/border-lab", "places", str(SEED)], capture_output=True, text=True, timeout=60).stdout
    spots = [tuple(int(v) for v in line.split()[-2:]) for line in out.split("\n") if line.startswith("blank island at")]
    if not spots:
        raise Failure("no Blank island")
    return sorted(spots, key=lambda p: (p[0] - S["start"][0]) ** 2 + (p[1] - S["start"][1]) ** 2)


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    x, y = _islands()[0]
    return [(x, y), (x + 60, y)]


def _painted(g, x, y, r):
    """Of the blocks at r from (x, y) along the 4 sides, how many are painted."""
    return sum(1 for dx, dy in ((r, 0), (-r, 0), (0, r), (0, -r)) if g.eval(f"Dev.reply((Map.paintedAt({x + dx}, {y + dy}): string))") == "true")


def _stand(g, t, x, y):
    _warp(g, x, y, t.seed)
    g.wait(600)
    return _num(g, "Map.place()")


def _told(g, t):
    """A wild chromis brought near : the place the rules were told for it (its log : "Wild chromis <id> level <l> : place <p>, <attitude>")."""
    _scene(g, t.seed, quiet=True)
    before = len(t.logs(f"Wild chromis {RATTATA} level"))
    g.eval(f'Battle.spawnGraded({RATTATA}, 10, "ordinary")\nDev.reply("")')
    g.wait(300)
    told = [line for line in t.logs(f"Wild chromis {RATTATA} level")[before:] if " : place " in line]
    _quiet(g)
    return int(told[-1].split(" : place ")[1].split(",")[0]) if told else -1


def _fresh(g, t, x, y, place, far):
    """A block of that place around (x, y) with nothing painted up to "far" around it (a warm game keeps what the cases before painted) :
    the trainer there."""
    for r in range(0, 40, 8):
        for dx, dy in ((r, 0), (0, r), (-r, 0), (0, -r)):
            bx, by = x + dx, y + dy
            if all(_painted(g, bx, by, d) == 0 for d in range(0, far + 1)) and _stand(g, t, bx, by) == place:
                return bx, by
    raise Failure(f"no block of the place {place} unpainted around {x} {y}")


def brush(g, t):
    """Where the trainer stands, the brush paints : 8 blocks around in the valley, 5 in the Beyond, 2 on a Blank island."""
    x, y = _islands()[0]
    t.check("a Blank island", _stand(g, t, x, y) == BLANK, (x, y))
    x, y = _fresh(g, t, x, y - 8, BLANK, 4)
    t.check("its brush : 2 blocks", _painted(g, x, y, 1) == 4 and _painted(g, x, y, 4) == 0, (_painted(g, x, y, 1), _painted(g, x, y, 4)))
    t.shot("island")
    # (Out of the island, still in the Beyond)
    bx, by = _fresh(g, t, x + 60, y, BEYOND, 7)
    t.check("its brush : 5 blocks", _painted(g, bx, by, 4) == 4 and _painted(g, bx, by, 7) == 0, (_painted(g, bx, by, 4), _painted(g, bx, by, 7)))


def valley(g, t):
    """The start of save1 : the valley."""
    t.check("the valley", _stand(g, t, *S["village"]) == VALLEY)


def hostile(g, t):
    """The place reaches the rules of the wild chromis : one brought near on a Blank island is told the island, in the Beyond around it the
    Beyond (how bold they are by the place : tests/battle_encounters_test)."""
    x, y = _islands()[0]
    _stand(g, t, x, y)
    island = _told(g, t)
    _stand(g, t, x + 60, y)
    beyond = _told(g, t)
    t.check("told a Blank island", island == BLANK, island)
    t.check("told the Beyond", beyond == BEYOND, beyond)
