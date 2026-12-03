"""The places of the world (WorldState::placeAt, Map.place : the valley, a land, the Beyond, a Blank island ; SCRIPTING.md "The places") : the
brush paints less far from the valley (8 blocks, 5 in the Beyond, 2 on a Blank island), the wild Pokemon of the Beyond and more those of a Blank
island are bolder (Data/Battle/encounters.miniska attitude, sight)."""
import subprocess

from caselib import _num, _quiet, _scene, _team, _warp
from sadlib import Failure

VALLEY, LAND, BEYOND, BLANK = 0, 1, 2, 3
SEED = 7
RATTATA = 19


def _islands():
    """The Blank islands of save1's world (tools/border-lab places : the 5 x 5 squares around the start), the nearest first."""
    out = subprocess.run(["tools/border-lab", "places", str(SEED)], capture_output=True, text=True, timeout=60).stdout
    spots = [tuple(int(v) for v in line.split()[-2:]) for line in out.split("\n") if line.startswith("blank island at")]
    if not spots:
        raise Failure("no Blank island")
    return sorted(spots, key=lambda p: (p[0] - 10140) ** 2 + (p[1] - 9900) ** 2)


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


def _bold(g, t, count=24):
    """Wild Pokemon brought near, ordinary ones (no pack, no alpha ; the dice of the case) : how many charge (by the log : those that charge
    start a fight, gone from the map)."""
    # (A team 2 levels below them, fresh, and big : those that charge fight it, the level of its first able one is theirs to weigh)
    _team(g, *[25] * 6, level=12)
    _scene(g, t.seed, quiet=True)
    before = len(_arrived(t))
    g.eval("\n".join([f'Battle.spawnGraded({RATTATA}, 10, "ordinary")'] * count) + '\nDev.reply("")')
    g.wait(2500)
    _quiet(g)
    came = _arrived(t)[before:]
    return sum(1 for line in came if line.endswith("aggressive")), sum(1 for line in came if line.endswith("fearful")), len(came)


def _arrived(t):
    return [line.strip() for line in t.logs(f"Wild pokemon {RATTATA} level 10 at block")]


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
    t.check("the valley", _stand(g, t, 10158, 9900) == VALLEY)


def hostile(g, t):
    """The same Pokemon, the same dice : more of them charge on a Blank island than in the Beyond around."""
    # (A team 2 levels below them : 10 % of them charge in a land, 20 % in the Beyond, 50 % on a Blank island)
    x, y = _islands()[0]
    _stand(g, t, x, y)
    island, shy, n = _bold(g, t)
    _stand(g, t, x + 60, y)
    beyond, shier, m = _bold(g, t)
    t.check("they came", n >= 20 and m >= 20, (n, m))
    # (The rule itself : tests/battle_encounters_test ; here, that the place reaches it : the dice of the case, a few seeds tried)
    t.check("bolder on the island", island > beyond and shy <= 3, (island, shy, n, beyond, shier, m))
