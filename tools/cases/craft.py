"""The shards, the Prism, the storm seed (Levels/easel, Levels/loot, Data/Craft/recipes, Levels/field), in the real game."""
from caselib import BIRD, FIRE, PLACE, _list, _num, _quiet, _scene, _team, _until, VILLAGE


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0]:
        g.warp(*PLACE)
    _team(g, BIRD, FIRE)
    _scene(g, t.seed)
    g.set("orage_dernier", 100000)


def storm_seed(g, t):
    """Planted from the bag : a storm a minute after, the seed gone ; not twice, not in the region of the start."""
    def plant():
        g.eval('Engine.script("./tools/agent/field.miniska", ["43"])\nDev.reply("")')
        for _ in range(12):
            g.wait(250)
            if g.talking():
                g.press("Return", 3)
            elif _list(g, "Map.storm()"):
                break
        _quiet(g)
    g.eval('Bag.add(43, 2)\nDev.reply("")')
    have = _num(g, "Bag.count(43)")
    plant()
    t.check("called", len(_list(g, "Map.storm()")) == 3 and _num(g, "Bag.count(43)") == have - 1, (_list(g, "Map.storm()"), have, _num(g, "Bag.count(43)")))
    t.check("not there yet", _num(g, "Map.stormRing()") == 0)
    plant()
    t.check("one at a time", _num(g, "Bag.count(43)") == have - 1)
    # (The fights move the player, the storm goes a block in 6 s : it is put back where it called it)
    at = g.where()[:2]

    def there():
        if g.where()[:2] != at and not g.fighting():
            g.eval(f'Character.place(Engine.entity("trainer"), {at[0]}, {at[1]})\nDev.reply("")')
        return _num(g, "Map.stormRing()") > 0
    t.check("there a minute after", _until(g, there, 90000, 2000))
    _scene(g, t.seed)
    g.warp(*VILLAGE)
    g.wait(400)
    plant()
    t.check("not near home", _num(g, "Bag.count(43)") == have - 1 and not _list(g, "Map.storm()"))


def easel(g, t):
    """A dungeon over before : its shard at the easel, once ; the four : the Prism, painted."""
    g.warp(*VILLAGE)
    g.wait(600)
    sign = g.eval('e = Engine.entity("depart_enseigne")\nDev.reply((Map.blockX(e): string) + " " + (Map.blockY(e): string))').split()
    import os
    world = f"{g.folder}/Saves/save1/World"
    room = next(r for r in (f"w_room_{int(sign[0]) + d}_{int(sign[1]) - 1}" for d in (-1, 1)) if os.path.isdir(f"{world}/{r}"))
    for kind in ("arbre_91_91", "forge_92_91", "grotte_93_91", "atelier_94_91"):
        g.eval(f'Carnet.claim("w_{kind}_done")\nDev.reply("")')
    g.warp(room, 8, 8)
    g.wait(800)
    x, y = g.eval('e = Engine.entity("chevalet")\nDev.reply((Map.blockX(e): string) + " " + (Map.blockY(e): string))').split()
    first = g.eval('(Carnet.claimed("eclat_0"): string)') == "false"
    g.eval(f"Walker.to({x}, {int(y) + 1})", timeout=60)
    g.press("w", 6)
    g.press("Return", 3)
    for _ in range(40):
        g.wait(250)
        if not g.talking():
            g.wait(400)
            if not g.talking():
                break
        t.shot("shard")
        g.press("Return", 3)
    if first:
        t.check("the four shards", [_num(g, f"Bag.count({k})") for k in (38, 39, 40, 41)] == [1, 1, 1, 1], [_num(g, f"Bag.count({k})") for k in (38, 39, 40, 41)])
        # (From the top of the list, up : it turns round to its end ; the Prism that far from the end, Data/Craft/recipes.miniska)
        far = int(g.eval('R = import "wd:Data/Craft/recipes"\nfar = 0\nfor(k = 0\n k < R.count()\n k = k + 1) do\nif R.at(k).result == R.Prism\nfar = R.count() - k\nend\nend\nDev.reply((far: string))'))
        for _ in range(far):
            g.press("w", 3)
            g.wait(250)
        t.shot("list")
        g.press("Return", 3)
        g.wait(500)
    t.check("the Prism", _num(g, "Bag.count(42)") == 1, _num(g, "Bag.count(42)"))
    g.press("Escape", 3)
    g.wait(600)
    g.warp(*PLACE)


def bait(g, t):
    """A bait, used once : the wild Pokemon drawn after it are counted ; not twice at once."""
    use = 'Engine.script("./tools/agent/field.miniska", ["29"])\nDev.reply("")'
    g.set("appat_reste", 0)
    g.eval('Bag.add(29, 2)\nDev.reply("")')
    have = _num(g, "Bag.count(29)")
    g.eval(use)
    for _ in range(20):
        g.wait(250)
        if g.talking():
            g.press("Return", 3)
        elif g.variable("appat_reste") > 0:
            break
    _quiet(g)
    t.check("used", _num(g, "Bag.count(29)") == have - 1 and g.variable("appat_reste") > 0, (have, _num(g, "Bag.count(29)"), g.variable("appat_reste")))
    g.eval(use)
    g.wait(400)
    _quiet(g)
    t.check("one at a time", _num(g, "Bag.count(29)") == have - 1)
    left = g.variable("appat_reste")
    t.check("they come", _until(g, lambda: g.variable("appat_reste") < left, 120000, 2000), left)
    g.set("appat_reste", 0)
