"""What the player walks onto."""
import threading

from caselib import STURDY, SP, RAT, SPLASHER, GRASS, BIRD, FIRE, PLACE, _quiet, _scene, _team, ROOM, VILLAGE, S

# The end of a channel of save1 : a block of water, water on its right half only, the ground to walk on beside it
SHORE = tuple(S["shore"])


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return [SHORE]


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed)
    if g.where()[2] != PLACE[0]:
        g.warp(*PLACE)
    _team(g, BIRD, FIRE)
    _scene(g, t.seed)
    g.set("orage_dernier", 100000)


def _hold(g, keys, n):
    """Keys held together."""
    from sadlib import Game
    other = Game.__new__(Game)
    other.run, other.folder = g.run, g.folder
    threads = [threading.Thread(target=other.press, args=(k, n)) for k in keys[1:]]
    for thread in threads:
        thread.start()
    g.press(keys[0], n)
    for thread in threads:
        thread.join()


def shore(g, t):
    """Nobody goes onto the water without a chromis for it, from the shore of a block of water either ; read again there, nobody is put on one."""
    x, y = SHORE
    over = 0
    for keys in ("W", "S", "A", "D", "WA", "WD", "SA", "SD"):
        for first in ("", "W", "S", "A", "D"):
            g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
            _scene(g, t.seed)
            mark = len(t.logs("surf "))
            if first:
                g.press(first, 6)
            for _ in range(2):
                _hold(g, keys, 10)
                # (The middle of its drawing's hitbox : what was once taken for where it stands)
                at = g.position()
                on = g.eval(f"(Map.blockHasProperty(0, {(at[0] + 36) // 48}, {(at[1] + 24) // 48}, 1): string)") == "true"
                over += on
                if on:
                    g.eval('Engine.script("./Levels/surf.miniska", []: string)\nDev.reply("")')
            g.wait(300)
            _quiet(g)
            t.check(f"{first or '-'} then {keys}", g.variable("surfing") == 0 and len(t.logs("surf ")) == mark, g.where())
            g.set("surfing", 0)
            g.eval('Character.setLayer(Engine.entity("trainer"), 1)\nDev.reply("")')
    t.check("its feet were over it", over > 3, over)
    g.warp(*PLACE)



def aimed(g, t):
    """Two things side by side : the action key is for the one the player stands before, wherever on its block."""
    g.warp(*ROOM)
    x, y = g.where()[0] - 4, g.where()[1]
    for k in (0, 1):
        g.eval(f'Character.anchor(Character.addCharacter(-922, {x + k}, {y}, "essai_{k}", "./tools/agent/touched.miniska", ["{k + 1}"]))\nDev.reply("")')
    g.wait(150)
    wrong, seen = [], set()
    for k in (0, 1):
        for aside in range(-20, 21, 4):
            g.set("essai_touche", 0)
            g.eval(f'Character.placeAt(Engine.entity("trainer"), {(x + k) * 48 + aside}, {(y + 1) * 48})\nDev.reply("")')
            g.wait(60)
            g.eval('Character.setDirection(Engine.entity("trainer"), 2)\nDev.reply("")')
            g.press("Return", 2)
            g.wait(120)
            seen.add(g.variable("essai_touche"))
            if g.variable("essai_touche") != 1 + k:
                wrong.append((k, aside, g.variable("essai_touche")))
    for k in (0, 1):
        g.eval(f'Character.remove(Engine.entity("essai_{k}"))\nDev.reply("")')
    t.check("the one before it", not wrong, wrong)
    t.check("both", seen >= {1, 2}, seen)
    g.warp(*PLACE)


def after_fight(g, t):
    """A fight that ends with the trainer on a doorstep, wherever on it : the door is not taken."""
    door = [int(v) for v in ROOM[0].split("_")[2:]]
    went = []
    for aside in (-20, -14, 0, 14, 20):
        g.warp(f"w_{door[0] // 40}_{(door[1] + 2) // 40}", door[0] % 40, (door[1] + 2) % 40)
        _quiet(g)
        outside = g.where()[2]
        _scene(g, t.seed)
        g.eval(f'Engine.script("./tools/agent/battle.miniska", ["{SPLASHER}", "5"])\nDev.reply("")')
        for _ in range(100):
            g.wait(60)
            if g.fighting():
                break
            if g.talking():
                g.press("Return", 3)
        fought = g.fighting()
        for _ in range(300):
            if not g.fighting():
                break
            g.eval(f'if Engine.exists(Engine.entity("trainer"))\nCharacter.placeAt(Engine.entity("trainer"), {door[0] * 48 + aside}, {door[1] * 48})\nend\nDev.reply("")')
            if g.talking():
                g.press("Return", 3)
            g.wait(60)
        g.wait(1200)
        if not fought or g.where()[2] != outside:
            went.append((aside, fought, g.where()))
    t.check("still outside", not went, went)
    g.warp(*PLACE)


def unknown(g, t):
    """A species no pack played has (a world, a save, a script of a pack no longer played) : said, nothing comes, the game goes on."""
    t.allow("Wild chromis 1999 : no data for it")
    _scene(g, t.seed)
    g.warp(*PLACE)
    out = g.eval('(Battle.spawnWild(1999, 3): string)')
    g.eval('Battle.ambush(1999, 3, "ordinary", "passive", 10, 10)\nDev.reply("")')
    g.wait(300)
    t.check("not spawned", out == "false", out)
    t.check("said", len(t.logs("Wild chromis 1999 : no data for it")) >= 2, t.logs("Wild chromis 1999"))
    t.check("the game goes on", g.eval('(Map.name(): string)') != "")


def at_once(g, t):
    """A character put on a block is on it at once, for the script that put it there (the crates of the dungeons), and after."""
    g.warp(*ROOM)
    block = '(Map.blockX(e): string) + " " + (Map.blockY(e): string)'
    for sprite in (-922, -953, STURDY):
        made = g.eval(f'e = Character.addCharacter({sprite}, 8, 8, "essai", "", []: string)\nCharacter.anchor(e)\nDev.reply({block})')
        g.wait(100)
        stays = g.eval(f'e = Engine.entity("essai")\nDev.reply({block})')
        moved = g.eval(f'e = Engine.entity("essai")\nCharacter.place(e, 9, 8)\nDev.reply({block})')
        g.wait(100)
        after = g.eval(f'e = Engine.entity("essai")\nDev.reply({block})')
        g.eval('Character.remove(Engine.entity("essai"))\nDev.reply("")')
        g.wait(60)
        t.check(f"{sprite}", (made, stays, moved, after) == ("8 8", "8 8", "9 8", "9 8"), (made, stays, moved, after))
    g.warp(*PLACE)


def _village(g):
    """The safe area of the village of the start, as the game has it : its box (the blocks of the world)."""
    g.warp(*VILLAGE)
    x, y, _ = g.where()
    inside = lambda a, b: g.eval(f"(Map.village({a}, {b}): string)") == "true"
    if not inside(x, y):
        return None
    edge = lambda dx, dy: next(k for k in range(1, 80) if not inside(x + dx * k, y + dy * k))
    return x - edge(-1, 0) + 1, y - edge(0, -1) + 1, x + edge(1, 0) - 1, y + edge(0, 1) - 1


def village(g, t):
    """No wild chromis appears in a village nor walks in : called around the player there, the ones that walk, fly in, come out of a hideout."""
    box = _village(g)
    t.check("the village of the start is safe", box is not None)
    if not box:
        return
    x0, y0, x1, y1 = box
    _scene(g, t.seed)
    # (Called in its middle : the places 8 to 13 blocks around fall in it or beside it)
    for monster in (BIRD, RAT, SP["TREE"], SP["WALKER"], GRASS, SP["GLIDER"]) * 4:
        g.eval(f'(Battle.spawnWild({monster}, 3): string)')
        g.wait(120)
    g.wait(4000)
    _quiet(g)
    wild = [tuple(int(v) for v in l.split()[2:4]) for l in g.script("tools/agent/wild.miniska").split("\n")[1:] if l]
    t.check("some came", len(wild) >= 4, wild)
    t.check("none in it", not [w for w in wild if x0 <= w[0] <= x1 and y0 <= w[1] <= y1], (box, wild))
    # Wandering at its edge, outside : they stay out
    _scene(g, t.seed)
    for k in range(6):
        g.eval(f'Battle.ambush({RAT}, 3, "ordinary", "passive", {x0 - 1}, {y0 + 2 + k * 3})\nDev.reply("")')
    g.warp(*VILLAGE)
    for _ in range(8):
        g.wait(5000)
        t.check("none walked in", not [w for w in [tuple(int(v) for v in l.split()[2:4]) for l in g.script("tools/agent/wild.miniska").split("\n")[1:] if l] if x0 <= w[0] <= x1 and y0 <= w[1] <= y1])
    wild = [tuple(int(v) for v in l.split()[2:4]) for l in g.script("tools/agent/wild.miniska").split("\n")[1:] if l]
    t.check("they wander around it", len(wild) >= 3, (box, wild))
    t.check("the wanderers stay out", not [w for w in wild if x0 <= w[0] <= x1 and y0 <= w[1] <= y1], (box, wild))
    t.shot("village")


def village_out(g, t):
    """A wild chromis in a village (pushed there by a crowd, put there by a script) walks out at once, by its nearest edge."""
    box = _village(g)
    t.check("the village of the start", box is not None)
    if not box:
        return
    x0, y0, x1, y1 = box
    _scene(g, t.seed)
    x = (x0 + x1) // 2
    # (A wanderer : a passive one put by Battle.ambush stands still, as a guardian)
    g.eval(f'Battle.ambush({RAT}, 3, "ordinary", "fearful", {x}, {y0 + 2})\nDev.reply("")')
    inside = lambda: [w for w in [tuple(int(v) for v in l.split()[2:4]) for l in g.script("tools/agent/wild.miniska").split("\n")[1:] if l] if x0 <= w[0] <= x1 and y0 <= w[1] <= y1]
    g.wait(200)
    t.check("put in it", bool(inside()))
    g.wait(2000)
    t.check("out of it in 2 s", not inside(), (box, inside()))


def prompt_holds(g, t):
    """A choice asked (GameDialog.select) : the trainer waits, as during a message (it walked away from the PC of a healing centre)."""
    g.warp(*ROOM)
    g.wait(300)
    g.eval('Engine.script("./tools/agent/ask.miniska", []: string)\nDev.reply("")')
    for _ in range(40):
        if t.logs("Prompt : \"Une question des outils"):
            break
        g.wait(60)
    t.check("asked", t.logs("Prompt : \"Une question des outils"))
    g.wait(200)
    before = g.position()
    g.press("S", 40)
    t.check("asked, it waits", g.position() == before and g.where()[2] == ROOM[0], (before, g.position(), g.where()))
    g.press("Escape", 3)
    g.wait(400)
    g.press("S", 20)
    t.check("answered, it walks", g.position() != before, (before, g.position()))
    g.warp(*PLACE)


def canvases(g, t):
    """In a healing centre, the rack of the canvases beside the counter : the chromis kept are there (the screen of the PC) ; the nurse heals,
    and asks nothing more."""
    g.warp(*ROOM)
    g.wait(400)
    # The nurse first, away from the rack
    asked = len(t.logs("Prompt :"))
    g.eval('Engine.script("./Levels/nurse.miniska", []: string)\nDev.reply("")')
    for _ in range(30):
        if g.eval("(GameDialog.open(): string)") == "true":
            g.press("Return", 1)
        g.wait(120)
    t.check("the nurse asks nothing", len(t.logs("Prompt :")) == asked, t.logs("Prompt :")[asked:])
    rack = g.eval('e = Engine.entity("toiles_du_centre")\nr = "-"\nif Engine.exists(e)\nr = (Map.blockX(e): string) + " " + (Map.blockY(e): string)\nend\nDev.reply(r)')
    t.check("the rack beside the counter", rack != "-", rack)
    if rack == "-":
        return
    x, y = (int(v) for v in rack.split())
    out = g.eval(f"Walker.use({x}, {y}, -1)", timeout=60)
    g.wait(300)
    t.check("its canvases open", [line for line in t.logs("Screen : opened by") if "rack" in line], (out, t.logs("Screen :")))
    t.shot("canvases")
    # Closed : the trainer is free again
    for _ in range(10):
        if g.eval("(Map.scene(1): string)") == "true":
            break
        g.press("Escape", 3)
        g.wait(250)
    t.check("closed, the trainer is free", g.eval("(Map.scene(1): string)") == "true")
    g.warp(*PLACE)


def closes(g, t):
    """Closed while a new region is being written : the game stops at once (it waited for the region, 2 to 10 s) ; read again, that
    region is written whole (its chunk, its rooms). Its own games, 40 s : once, whatever the seeds asked."""
    if t.seed > 1:
        return
    import time
    import sadlib
    import warm
    run, again = sadlib.mine(f"closes{t.seed}"), sadlib.mine(f"closes{t.seed}_again")
    for r in (run, again):
        sadlib.down(r)
    sadlib.up(run, "--from", warm.ready(), *warm.ENV)
    a = sadlib.Game(run)
    a.eval("Walker.settle()")
    # (A region far away, a new one each seed : it is written as the player arrives next to it)
    cx = 253 + 8 * (3 + t.seed)
    a.script("tools/agent/warp.miniska", f"w_{cx}_247", 20, 20)
    a.script("tools/agent/warp.miniska", f"w_{cx + 7}_247", 30, 20)
    time.sleep(0.2)
    begun = time.time()
    sadlib.down(run)
    took = time.time() - begun

    sadlib.up(again, "--from", run, *warm.ENV)
    b = sadlib.Game(again)
    b.eval("Walker.settle()")
    out = b.script("tools/agent/warp.miniska", f"w_{cx + 9}_247", 20, 20)
    t.check("the next region, read again", f"w_{cx + 9}_247" in out, out)
    import glob
    world = f"{b.folder}/Saves/save1/World"
    region = ((cx + 9) // 8, 247 // 8)
    t.check("its rooms", glob.glob(f"{world}/Chipsets/chipset_rooms_{region[0]}_{region[1]}.png") and glob.glob(f"{world}/w_room_*"), region)
    # (Against a game closed while it writes nothing : the same machine, as busy ; the writer waited 2 to 10 s for its region)
    b.wait(3000)
    begun = time.time()
    sadlib.down(again)
    calm = time.time() - begun
    t.check("closed at once", took < calm + 1.0, (round(took, 2), round(calm, 2)))
    for r in (run, again):
        subprocess_rm(r)


def subprocess_rm(run):
    import subprocess
    from sadlib import ROOT
    subprocess.run([f"{ROOT}/tools/sad-run", "rm", run], capture_output=True, timeout=60)


def spawn_ahead(g, t):
    """Running somewhere, the wild chromis come ahead and as often as the blocks walked (one each 20 blocks at least), not only every 5 s
    anywhere around (a runner left them behind)."""
    import math
    import re
    g.warp(*PLACE)
    _scene(g, t.seed)
    # (Its own team, strong : the one an earlier case left in a warm game could lose a fight on the way, and with nobody able to fight the
    # aggressive packs closed in on the trainer, no way left)
    _team(g, BIRD, level=100)
    g.eval('Character.setMovement(Engine.entity("trainer"), "run")\nDev.reply("")')
    # (The first way open 40 blocks : another case may have put something there, a tower)
    for dx, dy in ((60, 0), (-60, 0), (0, 60), (0, -60)):
        x0, y0, _ = g.where()
        before = len(t.logs("Spawn : "))
        g.eval(f"Walker.to({x0 + dx}, {y0 + dy})", timeout=120)
        x1, y1, _ = g.where()
        if abs(x1 - x0) + abs(y1 - y0) > 40:
            break
    # (A wild one met on the way : its fight over first, the trainer free)
    _quiet(g)
    g.eval('Character.setMovement(Engine.entity("trainer"), "walk")\nDev.reply("")')
    walked = abs(x1 - x0) + abs(y1 - y0)
    way = math.degrees(math.atan2(y1 - y0, x1 - x0))
    spawns = t.logs("Spawn : ")[before:]
    # (Ahead of the way it was going then : the walker goes around what is in its way. From the block of the spawn before)
    off, last = [], None
    for l in spawns:
        bx, by = (int(v) for v in re.search(r"around block \((-?\d+), (-?\d+)\)", l).groups())
        m = re.search(r"heading (-?\d+)", l)
        if m and last and abs(bx - last[0]) + abs(by - last[1]) >= 3:
            going = math.degrees(math.atan2(by - last[1], bx - last[0]))
            off.append(abs((int(m.group(1)) - going + 180) % 360 - 180))
        last = (bx, by)
    t.check("it went somewhere", walked > 40, (x0, y0, x1, y1))
    t.check("as often as the blocks walked", len(spawns) >= walked // 20 - 1, (len(spawns), walked))
    t.check("ahead", off and sum(1 for o in off if o <= 60) >= len(off) * 3 // 4, (way, off))
    g.warp(*PLACE)
