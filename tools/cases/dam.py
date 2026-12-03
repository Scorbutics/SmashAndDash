"""The dam (Levels/dam.miniska, Levels/etude.miniska, WorldStreamer::stageEtude) : the crossing between the Racines and the Marees, closed ; from the bank of the
Racines its handwheel (their basin high), its stone painted spring, across the lilies to its crest ; there its stone painted summer, across
the bed of the Marees : done (open for good, the stroke trait_1_3), and back."""
from caselib import _etude, _etude_end, _free, _num, _scene, _stone, _use, _walk, _warp

RACINES, MAREES = 1, 3
SEEDS = 1


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return [_etude(g, RACINES, MAREES)[1]]


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed, quiet=True)
    k, middle, racines, marees = _etude(g, RACINES, MAREES)
    for name in (f"passage_{k}", f"etude_{k}", f"etude_{k}_fini", f"etude_{k}_depuis"):
        g.set(name, 0)
    g.eval('Carnet.claim("teinte_0")\nCarnet.claim("teinte_1")\nBag.add(7, 1)\nBag.add(8, 1)\nDev.reply("")')
    t.data = k, middle, racines, marees


def crossed(g, t):
    """Closed ; the handwheel, spring, the lilies to the crest ; summer there, the bed to the bank of the Marees : done ; and back."""
    k, middle, racines, marees = t.data
    start, goal = _etude_end(g, middle, racines, marees), _etude_end(g, middle, marees, racines)
    _warp(g, *start)
    # (Closed by the rule of the Etude, not by the walls : Walker.way finds a way on the walls ; Walker.to gives up after its limit, "too
    # long". The rule itself : tools/border-lab etude, without the game)
    t.check("closed", _walk(g, *goal) != "arrived")
    _warp(g, *start)
    _use(g, racines[0] + 1, racines[1])
    t.check("the basin of the Racines high", _num(g, f'Engine.variable("etude_{k}")') == 1)
    _stone(g, k, 0)
    t.check("the stone painted spring", _num(g, f'Engine.variable("passage_{k}")') == 1)
    # (The crest : its deck around its stone, the nearest free block on foot ; from the end of the way, as who comes from the bank)
    crest = _free(g, *middle)
    _warp(g, *start)
    t.check("across the lilies to the crest", _walk(g, *crest) == "arrived", crest)
    _stone(g, k, 1)
    t.check("the stone of the crest painted summer", _num(g, f'Engine.variable("passage_{k}")') == 2)
    t.shot("crest")
    t.check("across the bed", _walk(g, *goal) == "arrived")
    t.check("done", _num(g, f'Engine.variable("etude_{k}_fini")') == 1 and g.eval('Dev.reply((Carnet.claimed("trait_1_3"): string))') == "true")
    _warp(g, *goal)
    t.check("and back, open for good", _walk(g, *start) == "arrived")
