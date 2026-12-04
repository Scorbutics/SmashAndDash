"""The cracked boulders (Levels/boulder.miniska ; the ability Break, Levels/abilities.miniska) : a boulder put above the open field, talked to without
the ability (a note in the Carnet, nothing broken), then with the hammer but no Combat nor Roche (nothing), then with both : broken for good, its
hollow open, what it hid taken once. Where the generator puts them (on the faces of cliffs) : the chunks of a run, Levels/boulder.miniska events ;
the small dungeon that gives the hammer : tools/dungeon-put forge:<seed> --small."""
from caselib import PLACE, _quiet, _scene

SEEDS = 1
Hammer = 49
# (Machoc : a Combat ; Bulbizarre : neither)
COMBAT, OTHER = 66, 1


def _team(g, species):
    """The team : one Pokemon of that species."""
    g.eval(f'Party.addPokemon({species})\nfor(i = Party.size() - 2\n i >= 0\n i = i - 1) do\nParty.release(i)\nend\nDev.reply("")')


def _exists(g, name):
    return g.eval(f'Dev.reply((Engine.exists(Engine.entity("{name}")): string))') == "true"


def _use(g, x, y):
    got = g.eval(f'Dev.reply(Walker.use({x}, {y}, -1))', timeout=120)
    _quiet(g)
    return got


def breaks(g, t):
    """Without the hammer : a note, nothing broken ; the hammer, no Combat nor Roche : nothing ; both : broken, its hollow, its find once."""
    g.speed(10)
    g.warp(*PLACE)
    _scene(g, t.seed, quiet=True)
    g.eval(f'Bag.remove({Hammer}, Bag.count({Hammer}))\nDev.reply("")')
    cx, cy = (int(v) for v in PLACE[0].split("_")[1:3])
    x, y = cx * 40 + PLACE[1], cy * 40 + PLACE[2] - 3
    name = f"rocher_{x}_{y}"
    for flag in (name, f"{name}_creux"):
        g.eval(f'e = Engine.entity("{flag}")\nif Engine.exists(e)\nCharacter.remove(e)\nend\nDev.reply("")')
    g.eval(f'Engine.setVariable("{name}", 0)\nDev.reply("")')
    # (A warm game may have taken it before : once only, for good)
    fresh = g.eval(f'Dev.reply((Carnet.claimed("{name}_pris"): string))') == "false"
    g.eval(f'Engine.script("./Levels/boulder.miniska", ["place", "{x}", "{y}"])\nDev.reply("")')
    t.check("the boulder", _exists(g, name))
    _team(g, COMBAT)
    _use(g, x, y)
    t.check("without the hammer : not broken, noted", _exists(g, name) and g.eval(f'Dev.reply((Carnet.claimed("note_{name}"): string))') == "true")
    g.eval(f'Bag.add({Hammer}, 1)\nDev.reply("")')
    _team(g, OTHER)
    _use(g, x, y)
    t.check("the hammer, neither type : not broken", _exists(g, name))
    _team(g, COMBAT)
    _use(g, x, y)
    t.check("broken, its hollow open", not _exists(g, name) and _exists(g, f"{name}_creux") and g.variable(name) == 1)
    ore = int(g.eval('Dev.reply((Bag.count(12)): string)'))
    _use(g, x, y)
    after = int(g.eval('Dev.reply((Bag.count(12)): string)'))
    _use(g, x, y)
    t.check("its find, once", after == ore + (2 if fresh else 0) and int(g.eval('Dev.reply((Bag.count(12)): string)')) == after, (ore, after))
