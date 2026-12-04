"""The people of the world (Levels/people.miniska ; what they say : tests/people_test.miniska) as the game places them : the villagers of a
village as its chunk comes, a resident in a house (none in a healing centre), a traveller on the road of its village (World/Peddlers) ; each
answers when talked to."""
import os
import re
import sys

from caselib import VILLAGE, _quiet, _scene

SEEDS = 1
# save1's world
SEED = 7


def _village(g):
    """The middle of the first village : x, y."""
    line = g.eval(f'v = Map.villages({VILLAGE[1] - 70 + 40 * int(VILLAGE[0].split("_")[1])}, {VILLAGE[2] - 70 + 40 * int(VILLAGE[0].split("_")[2])}, 140, 140)\nDev.reply(v[0])')
    x, y = line.split()[:2]
    return int(x), int(y)


def _said(g, t, name):
    """Talked to (the walker beside it, the action key) : what it said."""
    # (It walks around : come to where it was a moment ago, the walker tries again, as a player would)
    for _ in range(3):
        before = len(t.logs("Dialog :"))
        got = g.eval(f'Dev.reply(Walker.useNamed("{name}", -1))', timeout=120)
        _quiet(g)
        said = t.logs("Dialog :")[before:]
        if said:
            break
    return got, said


def _exists(g, name):
    return g.eval(f'Dev.reply((Engine.exists(Engine.entity("{name}")): string))') == "true"


def villagers(g, t):
    """The first village : its villagers in its streets ; one of them answers."""
    g.speed(10)
    g.warp(*VILLAGE)
    g.wait(500)
    _scene(g, t.seed, quiet=True)
    cx, cy = _village(g)
    here = [k for k in range(4) if _exists(g, f"gens_{cx}_{cy}_{k}")]
    t.check("its villagers", len(here) >= 2, here)
    got, said = _said(g, t, f"gens_{cx}_{cy}_{here[0]}") if here else ("", [])
    t.check("one answers", got == "done" and len(said) >= 1, (got, said))


def resident(g, t):
    """A house (its door only) of the world written, one in two has a resident : there ; a healing centre : nobody."""
    g.speed(10)
    g.warp(*VILLAGE)
    g.wait(500)
    world = f"{g.folder}/Saves/save1/World"
    house = centre = None
    # (The rooms nearest the first village first : the same ones whatever the other cases wrote of the world before)
    vx, vy = 40 * int(VILLAGE[0].split("_")[1]) + VILLAGE[1], 40 * int(VILLAGE[0].split("_")[2]) + VILLAGE[2]
    rooms = [r for r in os.listdir(world) if re.match(r"w_room_-?\d+_-?\d+$", r)]
    for room in sorted(rooms, key=lambda r: (abs(int(r.split("_")[2]) - vx) + abs(int(r.split("_")[3]) - vy), r)):
        x, y = (int(v) for v in room.split("_")[2:4])
        events = open(f"{world}/{room}/{room}E.txt", errors="replace").read()
        if "pokescript" in events and centre is None:
            centre = room
        elif not any(k in events for k in ("pokescript", "rest.miniska", "start.miniska")) and (x * 7919 + y * 104729) % 100000 % 2 == 0 and house is None:
            house = room
    t.check("a house and a healing centre written", house and centre, (house, centre))
    if not (house and centre):
        return
    g.warp(centre, 11, 8)
    g.wait(500)
    t.check("nobody lives in a healing centre", not _exists(g, f"habitant_{'_'.join(centre.split('_')[2:4])}"))
    g.warp(house, 11, 8)
    g.wait(500)
    name = f"habitant_{'_'.join(house.split('_')[2:4])}"
    t.check("a resident in the house", _exists(g, name), house)
    got, said = _said(g, t, name)
    t.check("it answers", got == "done" and len(said) >= 1, (got, said))
    g.warp(*VILLAGE)


def traveller(g, t):
    """A village whose dice give it a traveller (World/Peddlers) : it comes on its road, and stays a while at home ; there it answers."""
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tilegen"))
    from tilegen import h01
    g.speed(10)
    g.warp(*VILLAGE)
    g.wait(500)
    _scene(g, t.seed, quiet=True)
    cx, cy = _village(g)
    # (The nearest village with a traveller : its cell, its middle)
    found = None
    for r in range(0, 3):
        for j in range(cy // 144 - r, cy // 144 + r + 1):
            for i in range(cx // 144 - r, cx // 144 + r + 1):
                if found is None and h01(i, j, SEED + 961) < 0.5:
                    line = g.eval(f'v = Map.villages({i * 144}, {j * 144}, 144, 144)\nout = "0"\nif v.size() > 0\nout = "1 " + v[0]\nend\nDev.reply(out)')
                    if not line.startswith("0"):
                        found = (i, j, *map(int, line.split()[1:3]))
    t.check("a village with a traveller", found, (cx, cy))
    if not found:
        return
    i, j, vx, vy = found
    name = f"voyageur_{i}_{j}"
    g.warp(f"w_{vx // 40}_{(vy + 2) // 40}", vx % 40, (vy + 2) % 40)
    # (Its road follows the time played : within one turn of it, it is home)
    home = False
    for _ in range(90):
        if _exists(g, name):
            at = g.eval(f'e = Engine.entity("{name}")\nDev.reply((Map.blockX(e): string) + " " + (Map.blockY(e): string))').split()
            if abs(int(at[0]) - vx) + abs(int(at[1]) - vy) <= 3:
                home = True
                break
        g.wait(2500)
    t.check("it comes home", home, name)
    if home:
        got, said = _said(g, t, name)
        t.check("it answers", got == "done" and len(said) >= 1, (got, said))
    g.warp(*VILLAGE)
