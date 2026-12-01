"""What the cases share (tools/case, tools/cases/*.py) : where they are played, the player free, a team, no storm."""
from sadlib import Failure

PLACE = ("w_265_247", 20, 20)
ROOM = ("w_room_10127_9882", 11, 8)
FIRE, BIRD, SPARK, GROUND = 4, 16, 25, 27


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
        g.eval(f'Party.addPokemon({s})\nParty.setLevel({k}, {level})\nDev.reply("")')
    _quiet(g)


def _scene(g, seed):
    """No storm, nothing wild, its dice ; once the player is free."""
    for _ in range(60):
        _quiet(g)
        if g.eval(f"(Map.scene({seed}): string)") == "true":
            return
        g.wait(250)
    raise Failure("the player is not free")


def _place(g, distance):
    g.eval(f'Map.placeStorm({distance})\nDev.reply("")')
    g.wait(300)
    _quiet(g)
