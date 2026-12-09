"""The neutral structures (Levels/structure.miniska) : each kind put near the open field (tools/spots.py beside) and used as when talked to : a lock
not opened (its note), then its ability given (what it holds, once) ; the castle's guardian fought (the dab more) ; the mushrooms (the lantern's recipe
taught). Where the generator puts them : the chunks of a run, their events and their landmarks."""
import spots
from caselib import FIRE2, FIGHT, GRASS, S, _quiet, _scene

SEEDS = 1
HAMMER, LANTERN, CRAMPONS, HOOK = 49, 18, 51, 48
# (Fourneau : fire ; Blairaud : fight ; Pousseau : grass)
FEU, COMBAT, PLANTE = FIRE2, FIGHT, GRASS


def _team(g, *species):
    adds = "".join(f"Party.addCreature({s})\n" for s in species)
    g.eval(f'{adds}for(i = Party.size() - 1 - {len(species)}\n i >= 0\n i = i - 1) do\nParty.release(i)\nend\nfor(i = 0\n i < Party.size()\n i = i + 1) do\nParty.heal(i, 999)\nend\nDev.reply("")')


def _claimed(g, name):
    return g.eval(f'Dev.reply((Carnet.claimed("{name}"): string))') == "true"


def _count(g, item):
    return int(g.eval(f"Dev.reply((Bag.count({item}): string))"))


def _use(g, kind, x, y, land=1, level=8):
    g.eval(f'Engine.script("./Levels/structure.miniska", ["use", "place", "{x}", "{y}", "{kind}", "{land}", "{level}"])\nDev.reply("")')
    g.wait(600)
    _quiet(g)


def _start(g, t):
    g.speed(10)
    g.warp(*spots.at(S["beside"]))
    _scene(g, t.seed, quiet=True)
    for item in (HAMMER, LANTERN, CRAMPONS, HOOK):
        g.eval(f"Bag.remove({item}, Bag.count({item}))\nDev.reply(\"\")")
    return tuple(S["beside"])


def mine(g, t):
    x, y = _start(g, t)
    x, y = x - 5, y - 5
    if _claimed(g, f"mine_{x}_{y}"):
        return t.check("done before, in this warm game", True)
    _team(g, FEU, COMBAT)
    g.eval(f"Bag.add({LANTERN}, 1)\nDev.reply(\"\")")
    _use(g, "mine", x, y)
    t.check("the light only : noted, closed", _claimed(g, f"note_mine_{x}_{y}") and not _claimed(g, f"mine_{x}_{y}"))
    g.eval(f"Bag.add({HAMMER}, 1)\nDev.reply(\"\")")
    ore = _count(g, 12)
    _use(g, "mine", x, y)
    t.check("the light and the hammer : its ore", _claimed(g, f"mine_{x}_{y}") and _count(g, 12) == ore + 3)


def tower(g, t):
    x, y = _start(g, t)
    x, y = x + 5, y - 5
    if _claimed(g, f"tour_{x}_{y}"):
        return t.check("done before, in this warm game", True)
    _use(g, "tour", x, y)
    t.check("no crampons : noted", _claimed(g, f"note_tour_{x}_{y}") and not _claimed(g, f"tour_{x}_{y}"))
    g.eval(f"Bag.add({CRAMPONS}, 1)\nDev.reply(\"\")")
    _use(g, "tour", x, y)
    t.check("the crampons : the view", _claimed(g, f"tour_{x}_{y}"))


def greenhouse(g, t):
    x, y = _start(g, t)
    x, y = x - 5, y + 5
    if _claimed(g, f"serre_{x}_{y}"):
        return t.check("done before, in this warm game", True)
    _team(g, PLANTE)
    _use(g, "serre", x, y)
    t.check("no hook : noted", _claimed(g, f"note_serre_{x}_{y}"))
    g.eval(f"Bag.add({HOOK}, 1)\nDev.reply(\"\")")
    seeds = _count(g, 19)
    _use(g, "serre", x, y)
    t.check("the hook and a Plante : its seeds", _count(g, 19) == seeds + 2)


def mushrooms(g, t):
    x, y = _start(g, t)
    x, y = x + 5, y + 5
    if _claimed(g, f"champignons_{x}_{y}"):
        return t.check("done before, in this warm game", True)
    glowing = _count(g, 56)
    _use(g, "champignons", x, y)
    t.check("its mushrooms, the lantern's recipe taught", _count(g, 56) == glowing + 3 and _claimed(g, "champignons"))
    from sadlib import roles
    # (Then the home of the moonlit ones (MOONLIT_HIGH) as its chunk comes again : Data/Battle/encounters.miniska home "mushrooms", Levels/abilities.miniska home)
    g.eval(f'Engine.setVariable("home_{x}_{y}", 0)\nEngine.script("./Levels/structure.miniska", ["place", "{x}", "{y}", "champignons", "1", "12"])\nDev.reply("")')
    g.wait(300)
    lines = g.eval('w = Battle.wild()\nout = ""\nw | (line) do\nout = out + line + ";"\nend\nDev.reply(out)').split(";")
    home = [line for line in lines if line.split() and int(line.split()[0]) in roles()["MOONLIT_HIGH"] and abs(int(line.split()[2]) - (x + 1)) <= 1 and abs(int(line.split()[3]) - (y + 1)) <= 1]
    t.check("then its home : one of the moonlit", len(home) == 1, lines)


def wreck(g, t):
    x, y = _start(g, t)
    x, y = x + 7, y
    if _claimed(g, f"epave_{x}_{y}"):
        return t.check("done before, in this warm game", True)
    balls = _count(g, 4)
    _use(g, "epave", x, y)
    t.check("its hold", _count(g, 4) == balls + 3)


def castle(g, t):
    """Its guardian fought (the battle played by the AI of the warm game) : won, a dab more."""
    x, y = _start(g, t)
    land = 3
    if _claimed(g, f"chateau_{land}"):
        return t.check("beaten before, in this warm game", True)
    g.eval("Party.setLevel(0, 60)\nDev.reply(\"\")")
    dabs = int(g.eval("Dev.reply(Character.endurance())").split()[1])
    g.eval(f'Engine.script("./Levels/structure.miniska", ["use", "place", "{x - 7}", "{y}", "chateau", "{land}", "8"])\nDev.reply("")')
    for _ in range(90):
        g.wait(1000)
        _quiet(g)
        if _claimed(g, f"chateau_{land}"):
            break
    g.wait(300)
    t.check("its guardian beaten : a dab more", _claimed(g, f"chateau_{land}") and int(g.eval("Dev.reply(Character.endurance())").split()[1]) == dabs + 1)
