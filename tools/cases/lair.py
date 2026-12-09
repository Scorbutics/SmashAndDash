"""The lairs (Levels/lair.miniska, ChunkEntities::placeTraps) : a guardian is in its lair until it is beaten. Its event added to a chunk of a warm
game : there ; taken away (Map.scene clears what is wild around), the chunk left and come again : there again ; beaten : its lair marked
(<name>), the chunk again : gone for good."""
from caselib import SP, SPARK, _num, _quiet, _team, PLACE, S, VILLAGE
from sadlib import Failure

X, Y = S["village"]
CHUNK, LX, LY = VILLAGE


def _wild(g):
    return [line for line in g.eval('r = ""\nBattle.wild() | (v, k) do\nr = r + v + "|"\nend\nDev.reply(r)').split("|") if line]


def _guarded(g, name):
    return g.eval(f'Dev.reply((Battle.guarded("{name}"): string))') == "true"


def _again(g):
    """Out of the chunk, far, and back : it comes again (its events of each load)."""
    g.warp(*PLACE)
    g.wait(600)
    g.warp(CHUNK, LX, LY + 2)
    g.wait(900)


def guardian(g, t):
    g.speed(10)
    name = f"lair_case_{t.seed}"
    g.set(name, 0)
    g.warp(CHUNK, LX, LY + 2)
    g.wait(600)
    events = f"{g.folder}/Saves/save1/World/{CHUNK}/{CHUNK}E.txt"
    with open(events, "a") as out:
        out.write(f"0 0 0 Levels/lair.miniska, place, champion, {SP['RAT2']}, 20, {X}, {Y}, {name}\n")
    _again(g)
    t.check("its guardian", _guarded(g, name), _wild(g))
    g.eval(f'Map.scene({t.seed})\nDev.reply("")')
    g.wait(300)
    t.check("taken away", not _guarded(g, name))
    _again(g)
    t.check("placed again", _guarded(g, name), _wild(g))
    _team(g, SPARK, level=80)
    at = next((line.split() for line in _wild(g) if name in line), None)
    if at is None:
        raise Failure("no guardian")
    _quiet(g)
    g.eval(f"Dev.reply(Walker.use({at[2]}, {at[3]}, -1))", timeout=180)
    _quiet(g)
    t.check("beaten : its lair marked", _num(g, f'Engine.variable("{name}")') == 1)
    _again(g)
    t.check("gone for good", not _guarded(g, name))


def shore(g, t):
    """A chromis of the water only (Tentacool) charges the trainer standing on the bank (a Tentacool in the Kanto pack ; save1's frozen lake in spring, its
    water 14 blocks around) : it comes to the edge of its water, no battle starts (FightStartSystem : met on the water only)."""
    g.speed(4)
    mx, my = S["lake"]
    g.set(f"season_{mx // 320}_{my // 320}", 1)
    g.warp(f"w_{mx // 40}_{(my + 16) // 40}", mx % 40, (my + 16) % 40)
    g.wait(800)
    g.eval(f'Map.scene({t.seed})\nBattle.ambush({SP["SEA_ONLY"]}, 5, "ordinary", "aggressive", {mx}, {my + 12})\nDev.reply("")')
    for _ in range(12):
        g.wait(500)
        if t.logs("Battle : the trainer and"):
            break
    t.check("in the water by the bank", any(line.startswith(f"{SP['SEA_ONLY']} ") for line in _wild(g)), _wild(g))
    t.check("it charged", bool(t.logs("notices the one it approaches")))
    t.check("no battle from the shore", not t.logs("Battle : the trainer and"))
    g.set(f"season_{mx // 320}_{my // 320}", 0)


def bank(g, t):
    """The trainer on the bank steps into a chromis of the water only waiting at the edge of its water (save1's lake in spring) : no battle
    (it would come out of its water to fight)."""
    g.speed(4)
    mx, my = S["lake"]
    g.set(f"season_{mx // 320}_{my // 320}", 1)
    g.warp(f"w_{mx // 40}_{(my + 15) // 40}", mx % 40, (my + 15) % 40)
    g.wait(800)
    g.eval(f'Map.scene({t.seed})\nBattle.ambush({SP["SEA_ONLY"]}, 5, "ordinary", "passive", {mx}, {my + 14})\nDev.reply("")')
    g.wait(800)
    g.eval(f'Character.setDirection(Engine.entity("trainer"), 2)\nDev.reply("")')
    g.press("w", 8)
    g.wait(1500)
    t.check("at the edge of its water", any(line.startswith(f"{SP['SEA_ONLY']} ") for line in _wild(g)), _wild(g))
    t.check("no battle from the bank", not t.logs("Battle : the trainer and"))
    g.set(f"season_{mx // 320}_{my // 320}", 0)


def pushed(g, t):
    """The trainer facing north against the water, a few pixels deeper than their feet stop (a rim of a bank) : the middle of their block is
    over the water, they are not on it : a chromis of the water only they touch starts no battle (WorldState::afloat)."""
    g.speed(4)
    mx, my = S["lake"]
    g.set(f"season_{mx // 320}_{my // 320}", 1)
    g.warp(f"w_{mx // 40}_{(my + 15) // 40}", mx % 40, (my + 15) % 40)
    g.wait(800)
    g.eval(f'Map.scene({t.seed})\nBattle.ambush({SP["SEA_ONLY"]}, 5, "ordinary", "passive", {mx}, {my + 14})\nDev.reply("")')
    g.wait(800)
    for _ in range(8):
        g.eval(f'Character.placeAt(Engine.entity("trainer"), {mx * 48}, {(my + 15) * 48 - 32})\n'
               'Character.setDirection(Engine.entity("trainer"), 2)\nDev.reply("")')
        g.press("w", 4)
        g.wait(200)
    g.wait(800)
    t.check("at the edge of its water", any(line.startswith(f"{SP['SEA_ONLY']} ") for line in _wild(g)), _wild(g))
    t.check("no battle from the bank", not t.logs("Battle : the trainer and"))
    g.set(f"season_{mx // 320}_{my // 320}", 0)
