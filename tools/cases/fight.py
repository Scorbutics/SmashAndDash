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
    """A wild Pokemon left in a wall is back on free ground once a fight is over."""
    px, py, _ = g.where()
    wall = next(((px + dx, py + dy) for dy in range(-6, 7) for dx in range(-6, 7)
                 if g.eval(f"(Map.blockFree({px + dx}, {py + dy}): string)") == "false" and abs(dx) + abs(dy) > 2
                 and any(g.eval(f"(Map.blockFree({px + dx + a}, {py + dy + b}): string)") == "true" for a, b in ((1, 0), (-1, 0), (0, 1)))), None)
    if not t.check("a wall near", wall):
        return
    g.eval(f'Battle.ambush(43, 3, "ordinary", "passive", {wall[0]}, {wall[1]})\nDev.reply("")')
    g.wait(300)
    _quiet(g)
    g.fight(19, 3)
    _quiet(g)
    g.wait(300)
    out = t.logs("a wild pokemon was in a wall")
    m = re.search(r"at block (\d+), (\d+), now at (\d+), (\d+)", out[0]) if out else None
    if t.check("moved", m, (wall, out, g.script("tools/agent/wild.miniska"))):
        t.check("onto free ground beside", abs(int(m.group(3)) - wall[0]) + abs(int(m.group(4)) - wall[1]) <= 6, m.groups())
