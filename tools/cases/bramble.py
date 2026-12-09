"""The brambles (Levels/bramble.miniska ; the ability Cut, Levels/abilities.miniska) : a thicket put on the open field, talked to without the ability (a
note in the Carnet, nothing cut), then with the pruning hook but no Plante (nothing cut), then with both : cut for good, its clearing's ball taken.
The thickets the generator places : tools/route-lab ; the small dungeon that gives the hook : tools/dungeon-put <kind> --small, tools/dungeon-play."""
from caselib import GRASS, FIRE, PLACE, _quiet, _scene

SEEDS = 1
Hook = 48
# (Pousseau : a grass ; Braisillon : none)
PLANTE, OTHER = GRASS, FIRE


def _thicket(g):
    """A thicket 4 blocks above the open field, the player below it : its middle x, y."""
    cx, cy = (int(v) for v in PLACE[0].split("_")[1:3])
    x, y = cx * 40 + PLACE[1], cy * 40 + PLACE[2] - 4
    g.eval(f'Engine.setVariable("ronces_{x}_{y}", 0)\nEngine.setVariable("item_ronces_{x}_{y}", 0)\nDev.reply("")')
    g.eval(f'Engine.script("./Levels/bramble.miniska", ["place", "{x}", "{y}"])\nDev.reply("")')
    g.warp(*PLACE)
    g.wait(300)
    return x, y


def _team(g, species):
    """The team : one chromis of that species."""
    g.eval(f'Party.addCreature({species})\nfor(i = Party.size() - 2\n i >= 0\n i = i - 1) do\nParty.release(i)\nend\nDev.reply("")')


def _bushes(g, x, y):
    return sum(g.eval(f'Dev.reply((Engine.exists(Engine.entity("ronces_{x}_{y}_{k}")): string))') == "true" for k in range(8))


def cut(g, t):
    """Without the hook : a note, nothing cut ; the hook and no Plante : nothing cut ; both : the 8 bushes gone, the ball taken."""
    g.speed(10)
    g.warp(*PLACE)
    _scene(g, t.seed, quiet=True)
    g.eval(f'Bag.remove({Hook}, Bag.count({Hook}))\nDev.reply("")')
    x, y = _thicket(g)
    t.check("its bushes", _bushes(g, x, y) == 8, _bushes(g, x, y))
    _team(g, PLANTE)
    got = g.eval(f'Dev.reply(Walker.use({x}, {y + 1}, -1))', timeout=120)
    _quiet(g)
    t.check("without the hook : not cut, noted", got == "done" and _bushes(g, x, y) == 8 and g.eval(f'Dev.reply((Carnet.claimed("note_ronces_{x}_{y}"): string))') == "true", got)
    g.eval(f'Bag.add({Hook}, 1)\nDev.reply("")')
    _team(g, OTHER)
    g.eval(f'Dev.reply(Walker.use({x}, {y + 1}, -1))', timeout=120)
    _quiet(g)
    t.check("the hook, no Plante : not cut", _bushes(g, x, y) == 8, _bushes(g, x, y))
    _team(g, PLANTE)
    g.eval(f'Dev.reply(Walker.use({x}, {y + 1}, -1))', timeout=120)
    _quiet(g)
    t.check("cut", _bushes(g, x, y) == 0 and g.variable(f"ronces_{x}_{y}") == 1, _bushes(g, x, y))
    before = g.eval('Dev.reply((Bag.items().size()): string)')
    got = g.eval(f'Dev.reply(Walker.use({x}, {y}, -1))', timeout=120)
    _quiet(g)
    t.check("its ball taken", g.variable(f"item_ronces_{x}_{y}") == 1, (got, before))


def home(g, t):
    """Cut, its clearing is the home of a rare Plante : as its chunk comes again, one of them there (passive, at the level of its zone), not
    again before 10 minutes played."""
    g.speed(10)
    g.warp(*PLACE)
    _scene(g, t.seed, quiet=True)
    cx, cy = (int(v) for v in PLACE[0].split("_")[1:3])
    x, y = cx * 40 + PLACE[1] + 6, cy * 40 + PLACE[2] - 4
    g.eval(f'Engine.setVariable("ronces_{x}_{y}", 1)\nEngine.setVariable("home_{x}_{y}", 0)\nDev.reply("")')
    from sadlib import roles
    rare = set(roles()["HOME_BRAMBLE"])

    def there():
        lines = g.eval('w = Battle.wild()\nout = ""\nw | (line) do\nout = out + line + ";"\nend\nDev.reply(out)').split(";")
        return [line for line in lines if line.split() and int(line.split()[0]) in rare and abs(int(line.split()[2]) - (x + 1)) <= 1 and abs(int(line.split()[3]) - y) <= 1]

    g.eval(f'Engine.script("./Levels/bramble.miniska", ["place", "{x}", "{y}", "12"])\nDev.reply("")')
    g.wait(300)
    found = there()
    t.check("a rare Plante at home", len(found) == 1, found)
    g.eval(f'Engine.script("./Levels/bramble.miniska", ["place", "{x}", "{y}", "12"])\nDev.reply("")')
    g.wait(300)
    t.check("not again at once", len(there()) == 1, there())


def closed(g, t):
    """The thicket is walked into by no side, however the player comes at it (between two bushes) : its clearing is closed."""
    g.speed(10)
    g.warp(*PLACE)
    _scene(g, t.seed, quiet=True)
    x, y = _thicket(g)
    g.eval(f'Bag.remove({Hook}, Bag.count({Hook}))\nDev.reply("")')
    # (From two blocks away on each side : the key towards it, after a few steps aside, more or less of them)
    sides = (((x + 2, y), "A", ("W", "S")), ((x - 2, y), "D", ("W", "S")), ((x, y - 2), "S", ("A", "D")), ((x, y + 2), "W", ("A", "D")))
    inside = []
    for (bx, by), towards, aside in sides:
        for key in aside:
            for steps in range(1, 17):
                g.warp(f"w_{bx // 40}_{by // 40}", bx % 40, by % 40)
                g.press(key, steps)
                g.press(towards, 50)
                g.close()
                # (Its feet, 22 pixels square at the bottom of its block : their middle in the clearing, between the bushes included)
                px, py = g.position()
                if x * 48 <= px + 24 <= (x + 1) * 48 and y * 48 - 12 <= py + 36 <= (y + 1) * 48:
                    inside.append((towards, key, steps))
    t.check("no way in", not inside, inside[:6])
