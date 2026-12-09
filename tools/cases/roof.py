"""The roof of the tower (Levels/roof.miniska, World/Roof, Chunks/RoofBolts) as it is played : the whole of it, the storm ball, the bolts
missed. Its acts in turn, each end, who may come up : tests/roof_test.miniska (their rules, without the game)."""
import os
import re
import subprocess

from caselib import SP, ROCK, BIRD, FIRE, PLACE, _num, _quiet, _scene, _team



def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0]:
        g.warp(*PLACE)
    _team(g, ROCK, FIRE, BIRD, level=90)
    _scene(g, t.seed)
    for name in ("electhor_parti", "electhor_orage", "toit"):
        g.set(name, 0)
    if _num(g, "Bag.count(44)") == 0:
        g.eval('Bag.add(44, 1)\nDev.reply("")')


def _roof(g, x=8, y=8):
    """On the roof of a tower : its name."""
    from sadlib import ROOT, Failure
    # (Written again : what the game kept of the towers of a case before forgotten first, else it brings their characters back : the waves
    # of the first act left on the roof came back in the duel of the next case, a fight after it, it never flew away)
    if g.where()[2].startswith("w_fleche_"):
        g.warp(*PLACE)
    g.eval('Map.forget("w_fleche_")\nDev.reply("")')
    out = subprocess.run([f"{ROOT}/tools/dungeon-put", "fleche:3", "--level", "35", "--run", g.run], capture_output=True, text=True).stdout
    m = re.search(r"(w_fleche_\S+) :", out)
    if not m:
        raise Failure(out)
    g.warp(f"{m.group(1)}_9", x, y)
    g.speed(10)
    g.wait(200)
    return m.group(1)


def _act(g, name, act, level=50):
    g.eval(f'Engine.script("./Levels/roof.miniska", ["act", "{act}", "{name}", "{level}"])\nDev.reply("")')
    g.wait(100)


def _ground(g, t, moments=None):
    """Plays the second act : the rod in the socket the bolt comes to, out of its ring. How many were grounded."""
    for _ in range(400):
        if g.talking():
            g.press("Return", 3)
            g.wait(120)
            continue
        if g.fighting() or g.where()[2][-2:] != "_9" or not t.logs("falls in the rod") and _num(g, "Party.hp(0)") == 0:
            break
        k = _num(g, "Map.roofTarget()")
        if k >= 0:
            g.eval(f'Dev.reply(Walker.useNamed("douille_{k}", -1))')
            if moments is not None:
                moments("planted")
            g.eval('Dev.reply(Walker.to(8, 5))')
        g.wait(120)
        if len(t.logs("falls in the rod")) >= 3:
            break
    return len(t.logs("falls in the rod"))




def _over(g, t):
    """To the end of the duel, the messages closed."""
    for _ in range(900):
        if g.talking():
            g.press("Return", 3)
        elif not g.fighting() and _num(g, 'Engine.variable("toit")') == 0:
            break
        g.wait(250)
    g.wait(8000)
    _quiet(g)
    g.warp(*PLACE)
    _quiet(g)


def alone(g, t):
    """The second act, nothing done : never grounded, hurt."""
    name = _roof(g)
    _team(g, FIRE, level=60)
    full = _num(g, "Party.hp(0)")
    _act(g, name, 2)
    for _ in range(80):
        if g.talking():
            g.press("Return", 3)
        g.wait(250)
    t.check("none", not t.logs("falls in the rod"))
    t.check("some missed", t.logs("misses the rod"))
    t.check("hurt", _num(g, "Party.hp(0)") < full)
    g.warp(*PLACE)
    _quiet(g)



def whole(g, t):
    """The stairs, once the tower is in peace ; the middle of the roof : the intro, the waves, the great bolts, the duel ; then nothing."""
    name = _roof(g)
    # (Its boss beaten, really)
    for f in range(5):
        path = f"{g.folder}/Saves/save1/World/{name}_{f}/{name}_{f}E.txt"
        boss = re.search(r"place, boss, (\d+), (\d+), \S+, (\d+),", open(path).read()) if os.path.exists(path) else None
        if boss:
            break
    g.warp(f"{name}_{f}", int(boss.group(1)), int(boss.group(2)) + 2)
    g.eval(f'Dev.reply(Walker.useNamed("{name}_boss_{boss.group(3)}", -1))')
    _quiet(g)
    g.wait(400)
    t.check("the stairs", g.eval(f'(Engine.exists(Engine.entity("{name}_escalier")): string)') == "true")
    g.eval(f'Dev.reply(Walker.useNamed("{name}_escalier", -1))')
    g.wait(1500)
    t.check("up the stairs", g.where()[2] == f"{name}_9", g.where())
    g.eval('Dev.reply(Walker.to(8, 5))')
    g.wait(300)
    t.check("the intro", not g.talking() and _num(g, 'Engine.variable("toit")') == 1)
    for _ in range(600):
        if t.logs("falls in the rod") or g.eval('(Engine.exists(Engine.entity("douille_0")): string)') == "true":
            break
        if g.talking():
            g.press("Return", 3)
        elif not g.fighting():
            g.eval('for(i = 0\n i < 3\n i = i + 1) do\nParty.heal(i, 999)\nend\nDev.reply("")')
        g.wait(250)
    t.check("three grounded", _ground(g, t) >= 3)
    _over(g, t)
    t.check("it knelt, flew away", t.logs("kneels") and _num(g, 'Engine.variable("electhor_parti")') != 0)
    # (The lift, from the entrance)
    lift = re.search(r"socket.miniska, lift, \S+, (\d+), (\d+)", open(f"{g.folder}/Saves/save1/World/{name}_0/{name}_0E.txt").read())
    g.warp(f"{name}_0", int(lift.group(1)) + 3, int(lift.group(2)))
    g.eval(f'Dev.reply(Walker.useNamed("{name}_nacelle", -1))')
    g.wait(1500)
    t.check("the lift", g.where()[2] == f"{name}_9", g.where())
    g.warp(*PLACE)


def ball(g, t):
    """Kneeling, the storm ball : about one time in five ; caught, the storm is over for good."""
    name = _roof(g)
    g.eval('Bag.add(45, 60)\nDev.reply("")')
    _act(g, name, 3)
    for _ in range(600):
        if g.talking():
            g.press("Return", 3)
        elif t.logs("kneels"):
            if not g.fighting():
                break
            g.eval('Dev.reply((Battle.item(45): string))')
        g.wait(120)
        if _num(g, 'Engine.variable("toit")') == 0 and t.logs("kneels"):
            break
    rolls = t.logs(f"a capture item at the wild chromis {SP['STORM_LEGEND']}")
    t.check("thrown", rolls)
    t.check("its chance", all("chance 20%" in l for l in rolls), [l[-60:] for l in rolls])
    _over(g, t)
    caught = _num(g, f"Carnet.stage({SP['STORM_LEGEND']})") == 3
    # (Caught : the storm is over for good in this game, the duel of the next case would never end as it should : a fresh game after it)
    t.spent = t.spent or caught
    t.check("gone, or caught", caught or _num(g, 'Engine.variable("electhor_parti")') != 0)
