"""The drowned gallery (World/Borders Etude::Gallery, WorldStreamer::stageEtude, Levels/etude.miniska) : the crossing between the Pinceaux and
the Marees, closed (its water) ; from the bank of the Pinceaux its stones painted autumn, across the raft of leaves to its crest ; there its
stone painted summer, across its drained bed (its canvases standing off the way) : done (open for good, trait_0_3), and back."""
from caselib import _etude, _has_etude, _etude_end, _free, _num, _scene, _stone, _use, _walk, _warp

PINCEAUX, MAREES = 0, 3
SUMMER, AUTUMN = 1, 2
DROPS = 7
SEEDS = 1


def setup(g, t):
    if not _has_etude(g, PINCEAUX, MAREES):
        return t.skip("no gallery in this world (the base's Marees : an island)")
    g.speed(10)
    _scene(g, t.seed, quiet=True)
    k, middle, pinceaux, marees = _etude(g, PINCEAUX, MAREES)
    for name in (f"passage_{k}", f"etude_{k}", f"etude_{k}_fini", f"etude_{k}_depuis"):
        g.set(name, 0)
    g.eval(f'Carnet.claim("teinte_{SUMMER}")\nCarnet.claim("teinte_{AUTUMN}")\nBag.add({DROPS + SUMMER}, 1)\nBag.add({DROPS + AUTUMN}, 1)\nDev.reply("")')
    t.data = k, middle, pinceaux, marees


def crossed(g, t):
    """Closed ; autumn, the raft to the crest ; summer there, the bed to the bank of the Marees : done ; and back."""
    k, middle, pinceaux, marees = t.data
    start, goal = _etude_end(g, middle, pinceaux, marees), _etude_end(g, middle, marees, pinceaux)
    # (Closed as it is found, crossed by its seasons and its lever, open once done : its rule, ctest sad_etudes (tools/border-lab etudes) ;
    # here what plays it : the stones, the lever, the way on foot)
    # (Autumn : the second of the choices of its stone, after the summer : painted by its variable, the place again)
    g.set(f"passage_{k}", AUTUMN + 1)
    _warp(g, *start)
    # (Its crest : the nearest block free of its stone, its chunk loaded)
    crest = _free(g, *middle)
    t.shot("raft")
    t.check("across the raft of leaves to the crest", _walk(g, *crest) == "arrived", crest)
    _stone(g, k, SUMMER)
    t.check("the stone of the crest painted summer", _num(g, f'Engine.variable("passage_{k}")') == SUMMER + 1)
    t.shot("drained")
    t.check("across the drained bed", _walk(g, *goal) == "arrived")
    t.check("done", _num(g, f'Engine.variable("etude_{k}_fini")') == 1 and g.eval('Dev.reply((Carnet.claimed("trait_0_3"): string))') == "true")
    _warp(g, *goal)
    t.check("and back, open for good", _walk(g, *start) == "arrived")
