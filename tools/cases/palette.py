"""The endurance of the trainer, its palette (Gameplay/Control/Endurance, Graphic/GUI/PaletteGauge ; SCRIPTING.md "The endurance") : running
uses its dabs up (5 s a dab) ; empty, the run key only walks until a whole dab is back ; a terrace takes a whole dab, refused with less ;
full in the villages and indoors. The run key held beside a direction : tools/agent/hold.miniska."""
import spots
from caselib import ROOM, _quiet, _scene, PLACE, S

SEEDS = 1
# Out of the villages (save1) : an open field, 30 blocks free south of it ; the foot of a terrace, as tools/cases/climb.py
FIELD = PLACE
PIT = spots.at(S["pit"])


def _endurance(g):
    """Its level (hundredths of a dab), its dabs, winded."""
    level, dabs, winded, refused = g.eval("Dev.reply(Character.endurance())").split()
    return int(level), int(dabs), winded == "1", int(refused)


def _y(g):
    return int(g.eval('Dev.reply((Map.blockY(Engine.entity("trainer")): string))'))


def _run_south(g, steps):
    """The run key held, south : the blocks covered."""
    before = _y(g)
    g.eval(f'Engine.script("./tools/agent/hold.miniska", ["Left Shift", "{steps + 10}"])\nDev.press("S", {steps})\nDev.reply("")')
    return _y(g) - before


def setup(g, t):
    g.speed(4)
    g.eval('Character.give("run")\nDev.reply("")')


def running(g, t):
    """5 s a dab ; empty : walking, no faster than a walk, the paint coming back."""
    g.warp(*FIELD)
    g.wait(500)
    _scene(g, t.seed, quiet=True)
    g.eval("Character.setEndurance(300)")
    ran = _run_south(g, 150)
    level, dabs, winded, _ = _endurance(g)
    t.check("3 s running : 0.6 of a dab", 225 <= level <= 255, level)
    g.warp(*FIELD)
    g.wait(300)
    g.eval("Character.setEndurance(0)")
    walked = _run_south(g, 150)
    level, _, winded, _ = _endurance(g)
    t.check("empty : the run key walks", ran >= 16 and walked * 3 <= ran * 2, (ran, walked))
    t.check("the paint comes back meanwhile", level >= 80 and not winded, level)
    t.shot("walking")


def climb(g, t):
    """Less than a dab : the trainer stays at the foot of the terrace, the palette refuses (shown) ; a dab : up."""
    g.warp(*PIT)
    g.wait(600)
    _quiet(g)
    g.eval("Character.setEndurance(60)")
    g.press("w", 40)
    _, _, _, refused = _endurance(g)
    t.check("refused : at the foot", _y(g) > S["pit"][1] - 3 and bool(t.logs("Climb : refused")), _y(g))
    t.check("the palette shakes", refused > 0 or len(t.logs("Climb : refused")) > 0)
    t.shot("refused")
    g.eval("Character.setEndurance(150)")
    g.press("w", 40)
    g.wait(800)
    t.check("a dab : up", _y(g) <= S["pit"][1] - 3 and bool(t.logs("Climb : up a terrace")), _y(g))


def safe(g, t):
    """Indoors : full."""
    g.warp(*FIELD)
    g.wait(300)
    g.eval("Character.setEndurance(50)")
    g.warp(*ROOM)
    g.wait(400)
    level, dabs, _, _ = _endurance(g)
    t.check("indoors : full", level == dabs * 100, (level, dabs))
