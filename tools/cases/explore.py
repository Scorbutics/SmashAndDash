"""The abilities Glide, Spirits, Light and the rod (Levels/abilities.miniska ; Levels/glide, spirit, burrow.miniska ; Levels/field.miniska fish) :
each lock put on the open field, talked to without its ability (a note), then with it (what it opens) ; the rod cast at the water of a shore : a bite,
a battle. Where the generator puts them : the chunks of a run, their events."""
import spots
from caselib import PLACE, S, _quiet, _scene

SEEDS = 1
KITE, PENDULUM, LANTERN, ROD = 53, 54, 18, 55
# (Roucool : Normal and Vol ; Abra : Psy ; Salameche : Feu ; Bulbizarre : none of them)
VOL, PSY, FEU, NONE = 16, 63, 4, 1


def _team(g, species):
    g.eval(f'Party.addPokemon({species})\nfor(i = Party.size() - 2\n i >= 0\n i = i - 1) do\nParty.release(i)\nend\nDev.reply("")')


def _use(g, x, y):
    got = g.eval(f'Dev.reply(Walker.use({x}, {y}, -1))', timeout=120)
    _quiet(g)
    return got


def _claimed(g, name):
    return g.eval(f'Dev.reply((Carnet.claimed("{name}"): string))') == "true"


def _origin():
    """The open block east of the open field (tools/spots.py beside : 3 blocks free around it), apart from the other cases' locks."""
    return tuple(S["beside"])


def _put(g, script, args):
    g.eval(f'Engine.script("./Levels/{script}.miniska", [{", ".join(chr(34) + str(a) + chr(34) for a in args)}])\nDev.reply("")')


def _start(g, t):
    g.speed(10)
    g.warp(*spots.at(S["beside"]))
    _scene(g, t.seed, quiet=True)
    for item in (KITE, PENDULUM, LANTERN):
        g.eval(f"Bag.remove({item}, Bag.count({item}))\nDev.reply(\"\")")


def updraft(g, t):
    _start(g, t)
    x, y = _origin()
    x, y = x - 2, y - 2
    name = f"courant_{x}_{y}"
    if _claimed(g, name):
        t.check("used before, in this warm game", True)
        return
    _put(g, "glide", ["place", x, y, x + 2, y + 3, 10])
    _team(g, VOL)
    _use(g, x, y)
    t.check("without the kite : noted, not lifted", _claimed(g, f"note_{name}") and not _claimed(g, name))
    g.eval(f"Bag.add({KITE}, 1)\nDev.reply(\"\")")
    _use(g, x, y)
    # (The teleport's transition over)
    g.wait(1500)
    _quiet(g)
    at = tuple(int(v) for v in g.eval('p = Engine.entity("trainer")\nDev.reply((Map.blockX(p): string) + " " + (Map.blockY(p): string))').split())
    t.check("the kite and a Vol : lifted, the nest found", _claimed(g, name) and at == (x + 2, y + 3), at)


def burrow(g, t):
    _start(g, t)
    x, y = _origin()
    x, y = x + 2, y - 2
    name = f"terrier_{x}_{y}"
    if _claimed(g, name):
        t.check("lit before, in this warm game", True)
        return
    _put(g, "burrow", ["place", x, y, 10])
    _team(g, FEU)
    _use(g, x, y)
    t.check("without the lantern : noted", _claimed(g, f"note_{name}") and not _claimed(g, name))
    g.eval(f"Bag.add({LANTERN}, 1)\nDev.reply(\"\")")
    pearls = int(g.eval("Dev.reply((Bag.count(13): string))"))
    _use(g, x, y)
    t.check("the lantern and a Feu : lit, its find", _claimed(g, name) and int(g.eval("Dev.reply((Bag.count(13): string))")) == pearls + 2)


def stone(g, t):
    _start(g, t)
    x, y = _origin()
    x, y = x, y + 3
    name = f"esprit_{x}_{y}"
    if _claimed(g, name):
        t.check("woken before, in this warm game", True)
        return
    _put(g, "spirit", ["place", x, y, 10])
    _team(g, NONE)
    g.eval(f"Bag.add({PENDULUM}, 1)\nDev.reply(\"\")")
    _use(g, x, y)
    t.check("the pendulum, no Psy nor Spectre : noted", _claimed(g, f"note_{name}") and not _claimed(g, name))
    _team(g, PSY)
    _use(g, x, y)
    t.check("the pendulum and a Psy : woken", _claimed(g, name))


def fish(g, t):
    """At a shore (tools/spots.py shore : the water on the right), the rod cast : a bite and its battle, or nothing ; a few casts give a battle."""
    g.speed(10)
    g.warp(*spots.at(S["shore"]))
    g.wait(500)
    _quiet(g)
    # (A team able to fight : the other cases of a warm game may leave it knocked out)
    g.eval(f'for(i = 0\n i < Party.size()\n i = i + 1) do\nParty.heal(i, 999)\nend\nBag.add({ROD}, 1)\nCharacter.setDirection(Engine.entity("trainer"), 1)\nDev.reply("")')
    before = int(g.eval("Dev.reply((Battle.battles(): string))"))
    for _ in range(6):
        g.eval(f'Engine.script("./tools/agent/use.miniska", ["{ROD}"])\nDev.reply("")')
        g.wait(1500)
        _quiet(g)
        if int(g.eval("Dev.reply((Battle.battles(): string))")) > before:
            break
        g.wait(61000 // 10)
    t.check("a bite : a battle", int(g.eval("Dev.reply((Battle.battles(): string))")) > before)
