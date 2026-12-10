"""The dam (Levels/dam.miniska, Levels/etude.miniska, WorldStreamer::stageEtude) : the crossing between the Racines and the Marees, closed ; from the bank of the
Racines its handwheel (their basin high), its stone painted spring, across the lilies to its crest ; there its stone painted summer, across
the bed of the Marees : done (open for good, the stroke trait_1_3), and back."""
from caselib import _etude, _has_etude, _etude_end, _free, _num, _scene, _stone, _use, _walk, _warp

RACINES, MAREES = 1, 3
SEEDS = 1


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return [_etude(g, RACINES, MAREES)[1]] if _has_etude(g, RACINES, MAREES) else []


def setup(g, t):
    if not _has_etude(g, RACINES, MAREES):
        return t.skip("no dam in this world (the base's Marees : an island)")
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
    # (Closed as it is found, crossed by its seasons and its lever, open once done : its rule, ctest sad_etudes (tools/border-lab etudes) ;
    # here what plays it : the stones, the lever, the way on foot)
    _warp(g, *start)
    _use(g, racines[0] + 1, racines[1])
    t.check("the basin of the Racines high", _num(g, f'Engine.variable("etude_{k}")') == 1)
    _stone(g, k, 0)
    t.check("the stone painted spring", _num(g, f'Engine.variable("passage_{k}")') == 1)
    # (The crest : its deck around its stone, the nearest free block on foot ; from the end of the way, as who comes from the bank)
    crest = _free(g, *middle)
    _warp(g, *start)
    got = _walk(g, *crest)
    t.check("across the lilies to the crest", got == "arrived", (crest, got, g.where()))
    _stone(g, k, 1)
    t.check("the stone of the crest painted summer", _num(g, f'Engine.variable("passage_{k}")') == 2)
    t.shot("crest")
    t.check("across the bed", _walk(g, *goal) == "arrived")
    t.check("done", _num(g, f'Engine.variable("etude_{k}_fini")') == 1 and g.eval('Dev.reply((Carnet.claimed("trait_1_3"): string))') == "true")
    _warp(g, *goal)
    t.check("and back, open for good", _walk(g, *start) == "arrived")
