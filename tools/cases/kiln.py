"""The charcoal kiln (Levels/kiln.miniska, Levels/etude.miniska, WorldStreamer::stageEtude) : the crossing between the Racines and the
Forges, closed ; from the bank of the Racines its stone painted spring, across the vines over the ravine to its crest ; there its stone
painted winter, the kiln lit : the brambles of the Forges in ashes, across them : done (open for good, the stroke trait_1_2), and back."""
from caselib import _etude, _etude_end, _free, _num, _scene, _stone, _use, _walk, _warp

RACINES, FORGES = 1, 2
SPRING, WINTER = 0, 3
DROPS = 7
SEEDS = 1


def _warm_blocks(g):
    """The blocks of the world it goes to : their regions written in the save of the warm games (tools/warm.py), not in each case."""
    return [_etude(g, RACINES, FORGES)[1]]


def setup(g, t):
    g.speed(10)
    _scene(g, t.seed, quiet=True)
    k, middle, racines, forges = _etude(g, RACINES, FORGES)
    for name in (f"passage_{k}", f"etude_{k}", f"etude_{k}_fini", f"etude_{k}_depuis"):
        g.set(name, 0)
    g.eval(f'Carnet.claim("teinte_{SPRING}")\nCarnet.claim("teinte_{WINTER}")\nBag.add({DROPS + SPRING}, 1)\nBag.add({DROPS + WINTER}, 1)\nDev.reply("")')
    t.data = k, middle, racines, forges


def crossed(g, t):
    """Closed ; spring, the vines to the crest ; winter there, the kiln lit, the ashes to the bank of the Forges : done ; and back."""
    k, middle, racines, forges = t.data
    start, goal = _etude_end(g, middle, racines, forges), _etude_end(g, middle, forges, racines)
    _warp(g, *start)
    t.shot("closed")
    # (Closed by the rule of the Etude, not by the walls : Walker.way finds a way on the walls ; Walker.to gives up after its limit, "too
    # long". The rule itself : tools/border-lab etude, without the game)
    t.check("closed", _walk(g, *goal) != "arrived")
    _warp(g, *start)
    _stone(g, k, SPRING)
    t.check("the stone painted spring", _num(g, f'Engine.variable("passage_{k}")') == 1)
    crest = _free(g, *middle)
    _warp(g, *start)
    t.check("across the vines to the crest", _walk(g, *crest) == "arrived", crest)
    t.shot("vines")
    _stone(g, k, WINTER)
    t.check("the stone of the crest painted winter", _num(g, f'Engine.variable("passage_{k}")') == WINTER + 1)
    kiln = (_num(g, f'Map.blockX(Engine.entity("four_{k}"))'), _num(g, f'Map.blockY(Engine.entity("four_{k}"))'))
    _use(g, *kiln)
    t.check("the kiln lit", _num(g, f'Engine.variable("etude_{k}")') == 1, kiln)
    t.shot("lit")
    t.check("across the ashes", _walk(g, *goal) == "arrived")
    t.check("done", _num(g, f'Engine.variable("etude_{k}_fini")') == 1 and g.eval('Dev.reply((Carnet.claimed("trait_1_2"): string))') == "true")
    _warp(g, *goal)
    t.check("and back, open for good", _walk(g, *start) == "arrived")
