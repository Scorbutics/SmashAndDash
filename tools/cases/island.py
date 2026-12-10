"""The Etudes of the second ring (World/Borders Island : a patch of bare paper in the Beyond, its way through ; WorldStreamer::stageEtude) :
the herbarium (the Racines and the Pinceaux : vines over a ravine in spring, a raft of leaves in autumn), the amphora (the Marees and the
Forges : its water drained in summer, ice over a chasm in winter). Closed ; the season of the first land, across its half to the crest ; there
the season of the other one, across : done (open for good, the stroke of the two lands), and back."""
from caselib import _etude, _has_etude, _etude_end, _free, _num, _quiet, _scene, _stone, _use, _walk, _warp


def _go(g, t, x, y):
    """Walked there : what is wild in the way gone first (a pack on its narrow way) ; on again once after the place came again (crossed :
    Levels/etude.miniska reload)."""
    for _ in range(2):
        _scene(g, t.seed, quiet=True)
        if _walk(g, x, y) == "arrived":
            return True
        _quiet(g)
    return False

PINCEAUX, RACINES, FORGES, MAREES = 0, 1, 2, 3
SPRING, SUMMER, AUTUMN, WINTER = 0, 1, 2, 3
DROPS = 7
SEEDS = 1


def _cross(g, t, first, second, seasons, stroke):
    if not _has_etude(g, first, second):
        return t.skip(f"no Etude between {first} and {second} in this world")
    _scene(g, t.seed, quiet=True)
    k, middle, near, far = _etude(g, first, second)
    for name in (f"passage_{k}", f"etude_{k}", f"etude_{k}_fini", f"etude_{k}_depuis"):
        g.set(name, 0)
    for s in seasons:
        g.eval(f'Carnet.claim("teinte_{s}")\nBag.add({DROPS + s}, 1)\nDev.reply("")')
    start, goal = _etude_end(g, middle, near, far), _etude_end(g, middle, far, near)
    _warp(g, *start)
    # (In the open Beyond : walked around its patch of paper, nothing is crossed)
    _go(g, t, *goal)
    t.check("walked around : not crossed", _num(g, f'Engine.variable("etude_{k}_fini")') == 0, (start, goal))
    # (The season of the first land : by its variable, the place again ; the other one is the first choice left on the stone of its crest)
    g.set(f"passage_{k}", seasons[0] + 1)
    _warp(g, *start)
    crest = _free(g, *middle)
    t.shot("first")
    t.check("across the first half to the crest", _go(g, t, *crest), crest)
    _stone(g, k, seasons[1])
    t.check("the stone of the crest painted the other season", _num(g, f'Engine.variable("passage_{k}")') == seasons[1] + 1)
    t.shot("second")
    t.check("across the other half", _go(g, t, *goal), goal)
    t.check("done", _num(g, f'Engine.variable("etude_{k}_fini")') == 1 and g.eval(f'Dev.reply((Carnet.claimed("{stroke}"): string))') == "true")
    _warp(g, *goal)
    t.check("and back, open for good", _go(g, t, *start))


def herbarium(g, t):
    """The Racines first (spring : the vines), then the Pinceaux (autumn : the raft)."""
    _cross(g, t, RACINES, PINCEAUX, (SPRING, AUTUMN), "trait_0_1")


def amphora(g, t):
    """The Marees first (summer : drained), then the Forges (winter : the ice)."""
    _cross(g, t, MAREES, FORGES, (SUMMER, WINTER), "trait_2_3")
