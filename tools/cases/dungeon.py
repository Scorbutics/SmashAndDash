"""What closes a way in the dungeons closes it : by the pixel, as the physics has it (Map.walked), and with the keys."""
import glob
import re
import subprocess

from caselib import BIRD, FIRE, PLACE, _quiet, _scene, _team

KINDS = ("arbre", "forge", "grotte", "atelier", "fleche")


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0]:
        g.warp(*PLACE)
    _team(g, BIRD, FIRE)
    _scene(g, t.seed)
    g.set("orage_dernier", 100000)


def _put(g, kind, seed):
    from sadlib import ROOT, Failure
    out = subprocess.run([f"{ROOT}/tools/dungeon-put", f"{kind}:{seed}", "--run", g.run], capture_output=True, text=True).stdout
    m = re.search(r"(w_\S+) :", out)
    if not m:
        raise Failure(out)
    return m.group(1), [(p.split("/")[-2], open(p).read()) for p in sorted(glob.glob(f"{g.folder}/Saves/save1/World/{m.group(1)}_[0-8]/{m.group(1)}_?E.txt"))]


def _walked(g, x, y, left, top, width, height):
    """The blocks the feet can be on."""
    v = [int(n) for n in g.eval(f'r = ""\nMap.walked({x}, {y}, {left}, {top}, {width}, {height}) | (v) do\nr = r + (v: string) + " "\nend\nDev.reply(r)').split()]
    return set(zip(v[::2], v[1::2]))


def closed(g, t):
    """The doors, the plants, the bars : nobody goes past them, nor onto the stairs they close."""
    kind = KINDS[(t.seed - 1) % len(KINDS)]
    _, floors = _put(g, kind, 2 + t.seed)
    seen = 0
    for floor, text in floors:
        g.warp(floor, 8, 11)
        g.wait(250)
        stairs = {(int(a), int(b)) for a, b in re.findall(r"^(\d+) (\d+) 2 Levels/teleport", text, re.M)}
        for what, x, y in re.findall(r"dungeon.miniska, place, (obstacle|door|bossdoor|gate|bar), (\d+), (\d+)", text):
            x, y = int(x), int(y)
            up = (x, y - 1) if (x, y - 1) in stairs else None
            sides = [((x, y + 1), up), ((x - 1, y), up), ((x + 1, y), up)] if up else [((x, y + 1), (x, y - 1)), ((x + 1, y), (x - 1, y))]
            for a, b in sides:
                reached = _walked(g, *a, x - 2, y - 2, 5, 5)
                if reached:
                    seen += 1
                    t.check(f"{floor} {what} {x} {y} : from {a} to {b}", b not in reached)
    t.check("some", seen > 3, seen)
    g.warp(*PLACE)


def brambles(g, t):
    """The thicket, the lianas : the feet are only where the blocks are open, no gap to slip or to be held in."""
    for seed in range(2 + t.seed, 12 + t.seed):
        _, floors = _put(g, "arbre", seed)
        found = [(floor, kind, int(x), int(y)) for floor, text in floors for kind, x, y in re.findall(r"puzzles/play/(hedges|lianas).miniska, room, (\d+), (\d+)", text)]
        if found:
            break
    for floor, kind, x0, y0 in found:
        g.warp(floor, x0 + 8, y0 + 11)
        g.wait(400)
        things = set()
        for x in range(x0 + 1, x0 + 16):
            row = g.eval(f'r = ""\nfor(y = {y0 + 2}\n y < {y0 + 12}\n y = y + 1) do\nif Map.blockFree({x}, y)\nr = r + "."\nelse\nr = r + "#"\nend\nend\nDev.reply(r)')
            things |= {(x, y0 + 2 + k) for k, c in enumerate(row) if c == "#"}
        # (Where the player stands is not closed)
        things.discard((x0 + 8, y0 + 11))
        open_, queue = {(x0 + 8, y0 + 11)}, [(x0 + 8, y0 + 11)]
        for x, y in queue:
            for n in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if x0 < n[0] < x0 + 16 and y0 + 1 < n[1] < y0 + 12 and n not in things and n not in open_:
                    open_.add(n)
                    queue.append(n)
        reached = {b for b in _walked(g, x0 + 8, y0 + 11, x0, y0, 17, 13) if x0 < b[0] < x0 + 16 and y0 + 1 < b[1] < y0 + 12}
        # (Leaning on a thing from above, its feet are on its block : a block beside what is open)
        wrong = {b for b in reached - open_ if b not in things or not any((b[0] + dx, b[1] + dy) in open_ for dx, dy in ((0, -1), (0, 1), (1, 0), (-1, 0)))}
        t.check(f"{floor} {kind} at {x0} {y0}", not wrong, sorted(wrong)[:6])
        t.check("what is open is walked", open_ <= reached | things, sorted(open_ - reached)[:6])
    t.check("some", found)
    g.warp(*PLACE)


def _both(g, a, b, steps):
    """Two keys held together."""
    import threading
    other = threading.Thread(target=lambda: g.ask("press", b, steps))
    other.start()
    g.ask("press", a, steps)
    other.join()


def barred(g, t):
    """The bars of a fight, on the stairs themselves (beside logs or not, what closes them standing or not) : no way onto them, by the pixel and by the keys."""
    import random
    kind = KINDS[(t.seed - 1) % len(KINDS)]
    _, floors = _put(g, kind, 2 + t.seed)
    dice = random.Random(t.seed)
    # (The rooms that close on the player are over : their fights are not what is asked)
    for floor, text in floors:
        for ident, room in set(re.findall(r"room.miniska, enter, (\S+), (\d+)", text)):
            g.set(f"{ident}_clear_{room}", 1)
    for floor, text in floors:
        for k, (x, y) in enumerate((int(a), int(b)) for a, b in re.findall(r"^(\d+) (\d+) 2 Levels/teleport\.miniska, w_" + kind, text, re.M)):
            g.warp(floor, x, y + 2)
            g.wait(250)
            # (Nothing wild of the floor either)
            _scene(g, t.seed)
            g.eval(f'Character.anchor(Character.addCharacter(-961, {x}, {y}, "essai_bars_{k}", "", []: string))\nDev.reply("")')
            g.wait(100)
            around = [b for b in ((x, y + 2), (x - 2, y), (x + 2, y), (x - 1, y + 1), (x + 1, y + 1)) if g.eval(f"(Map.blockFree({b[0]}, {b[1]}): string)") in ("1", "true")]
            for b in around:
                t.check(f"{floor} stairs {x} {y} from {b}", (x, y) not in _walked(g, *b, x - 3, y - 2, 7, 6))
            # (Pushed at from everywhere : along the wall, at their sides, from below)
            for b in around:
                g.script("tools/agent/warp.miniska", floor, *b)
                for _ in range(8):
                    g.press(dice.choice("AD"), dice.choice((2, 4, 7, 12, 20)))
                    g.press(dice.choice("WWS"), dice.choice((4, 10, 20)))
                # (Two keys at once : in the corner between what closes the stairs and what stands beside it)
                for side in "AD":
                    g.script("tools/agent/warp.miniska", floor, *b)
                    g.press(side, dice.choice((1, 5)))
                    for _ in range(4):
                        _both(g, "W", side, 10)
                    if g.where()[2] != floor:
                        break
                g.wait(350)
                here = g.where()[2]
                t.check(f"{floor} stairs {x} {y} by the keys from {b}", here == floor, here)
                if here != floor:
                    break
    g.warp(*PLACE)


def leaning(g, t):
    """Leant on a row of brambles, the keys along it : it walks on, no joint of the row holds it (nor sinks it in)."""
    floor, x, y, c = "w_arbre_0_0_0", 5, 9, 48
    import runpy
    import sys
    argv, sys.argv = sys.argv, ["room"]
    try:
        runpy.run_path(f"{__import__('sadlib').ROOT}/tools/room", run_name="lab")["lab"](g)
    finally:
        sys.argv = argv
    g.warp(floor, x, y)
    for k in range(2, 14):
        # (Once : a game kept warm has it from a run before ; two bodies on a block catch the trainer)
        g.eval(f'if Engine.exists(Engine.entity("essai_row_{k}")) == false\nCharacter.anchor(Character.addCharacter(-963, {k}, {y + 1}, "essai_row_{k}", "", []: string))\nend\nDev.reply("")')
    g.wait(200)
    for key, other in (("A", "D"), ("D", "A")):
        held = []
        for n in range(1 + t.seed % 2, 24, 2):
            g.script("tools/agent/warp.miniska", floor, 8, y)
            g.press(other, n)
            g.press("S", 30)
            a = g.position()
            g.press(key, 30)
            b = g.position()
            # (30 steps : more than a block, the time it comes off it too)
            if abs(b[0] - a[0]) < c or a[1] > y * c + 13:
                held.append((a, b))
        t.check(f"along it, {key}", not held, held[:4])
    g.warp(*PLACE)


def once(g, t):
    """A guardian, a master : one of them on the screen while it is fought, there again when it is not beaten, gone when it is."""
    t.spent = True
    kind = KINDS[(t.seed - 1) % len(KINDS)]
    _, floors = _put(g, kind, 2 + t.seed)
    seen = wins = 0
    for floor, text in floors:
        for what, rest in re.findall(r"Levels/dungeon\.miniska, place, (champion|boss), (.*)$", text, re.M):
            args = [a.strip() for a in rest.split(",")]
            x, y, name = int(args[0]), int(args[1]), f"{args[2]}_{what}_{args[3]}"
            there = lambda: g.eval(f'(Engine.exists(Engine.entity("{name}")): string)') == "true"
            given = ", ".join(f'"{a}"' for a in ["use", what, *args])
            for level in (1, 100):
                _team(g, FIRE, level=level)
                # (Against it, as a player talks to it)
                g.warp(floor, x, y + 1)
                _quiet(g)
                g.eval("Party.heal(0, 999)")
                t.check(f"{what} : there before", there())
                g.eval(f'Engine.script("./Levels/dungeon.miniska", [{given}])\nDev.reply("")')
                begun, beaten = 0, len(t.logs("Battle won"))
                for _ in range(200):
                    if g.fighting():
                        begun = 1
                        break
                    if g.talking():
                        g.press("Return", 3)
                    g.wait(60)
                t.check(f"{what} : a fight", begun)
                seen += 1
                t.check(f"{what} : fought, its character is not on the map too", not there())
                t.shot(f"{what}_{level}")
                _quiet(g)
                g.wait(600)
                _quiet(g)
                # (Where the fight left the player, beside it : it is back at once)
                _quiet(g)
                g.wait(800)
                won = bool(t.logs("Battle won")[beaten:])
                t.check(f"{what} : {'gone, beaten' if won else 'there again, not beaten'}", there() != won, (g.where(), level))
                wins += won
    t.check("some", seen >= 4 and 0 < wins < seen, (seen, wins))
    g.warp(*PLACE)
