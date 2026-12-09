"""The fossils (Levels/fossil.miniska ; the ability Dig, Levels/abilities.miniska) : a fossil put in a cliff above the open field (as the generator puts
one, `face`), talked to without the trowel (a note in the Carnet, not taken), with the trowel and no Sol (not taken), with both : taken, once."""
from caselib import GROUND, GRASS, PLACE, _quiet, _scene

SEEDS = 1
Trowel, Fossil = 50, 3
# (Molettin : a ground ; Pousseau : not)
SOL, OTHER = GROUND, GRASS


def _team(g, species):
    g.eval(f'Party.addCreature({species})\nfor(i = Party.size() - 2\n i >= 0\n i = i - 1) do\nParty.release(i)\nend\nDev.reply("")')


def _use(g, x, y):
    got = g.eval(f'Dev.reply(Walker.use({x}, {y}, -1))', timeout=120)
    _quiet(g)
    return got


def _num(g, expression):
    return int(g.eval(f'Dev.reply(({expression}): string)'))


def dig(g, t):
    g.speed(10)
    g.warp(*PLACE)
    _scene(g, t.seed, quiet=True)
    cx, cy = (int(v) for v in PLACE[0].split("_")[1:3])
    x, y = cx * 40 + PLACE[1] + 3, cy * 40 + PLACE[2] - 4
    flag = f"fossile_{x}_{y}"
    if g.eval(f'Dev.reply((Carnet.claimed("{flag}"): string))') == "true":
        t.check("taken before, in this warm game", True)
        return
    g.eval(f'Bag.remove({Trowel}, Bag.count({Trowel}))\nDev.reply("")')
    g.eval(f'Engine.script("./Levels/fossil.miniska", ["face", "{x}", "{y}"])\nDev.reply("")')
    t.check("its fossil", g.eval(f'Dev.reply((Engine.exists(Engine.entity("{flag}")): string))') == "true")
    fossils = _num(g, f"Bag.count({Fossil})")
    _team(g, SOL)
    _use(g, x, y)
    t.check("without the trowel : not taken, noted", _num(g, f"Bag.count({Fossil})") == fossils and g.eval(f'Dev.reply((Carnet.claimed("note_{flag}"): string))') == "true")
    g.eval(f'Bag.add({Trowel}, 1)\nDev.reply("")')
    _team(g, OTHER)
    _use(g, x, y)
    t.check("the trowel, no Sol : not taken", _num(g, f"Bag.count({Fossil})") == fossils)
    _team(g, SOL)
    _use(g, x, y)
    t.check("taken", _num(g, f"Bag.count({Fossil})") == fossils + 1 and g.eval(f'Dev.reply((Engine.exists(Engine.entity("{flag}")): string))') == "false")
