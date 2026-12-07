"""The envoys of the factions, found (SCRIPTING.md "The factions" : Levels/envoys.miniska ; what is said : tests/envoys_test.miniska) : the
nearest one not done (Map.envoyAt : WorldStreamer::nearestEnvoy), its block kept as it comes (envoye_<chunk>_x, _y) and marked on the carnet
de route once painted around ; its tasks all done, it names the next one (written in the notes) and the game points past it."""
from caselib import VILLAGE, _quiet, _scene


def _at(g):
    got = g.eval('a = Map.envoyAt()\nout = ""\nif a.size() == 4\nout = (a[0]: string) + " " + (a[1]: string) + " " + (a[2]: string) + " " + (a[3]: string)\nend\nDev.reply(out)')
    return tuple(int(v) for v in got.split()) if got else None


def _marks(g):
    g.eval('Dev.reply(Map.journey(160, 120, 1))')
    return g.eval('m = Map.journeyMarks()\nout = ""\nm | (l, k) do\nout = out + l + ";"\nend\nDev.reply(out)')


def next_one(g, t):
    """The envoy of the first village : found, its block kept, on the carnet de route ; done, the next one named and pointed at."""
    g.speed(10)
    g.warp(*VILLAGE)
    g.wait(800)
    _scene(g, t.seed, quiet=True)
    first = _at(g)
    t.check("an envoy near the first village", first is not None)
    if first is None:
        return
    chunk = f"w_{first[2]}_{first[3]}"
    name = f"envoye_{chunk}"
    t.check("it stands there", g.eval(f'Dev.reply((Engine.exists(Engine.entity("{name}")): string))') == "true", name)
    x = int(g.eval(f'Dev.reply((Engine.variable("{name}_x"): string))'))
    y = int(g.eval(f'Dev.reply((Engine.variable("{name}_y"): string))'))
    t.check("its block kept, in its chunk", x // 40 == first[2] and y // 40 == first[3], (x, y, first))
    # (Painted around it : on the carnet de route)
    g.eval(f'Map.paintAt({x}, {y}, 6)')
    g.wait(300)
    marks = _marks(g)
    t.check("its banner on the carnet de route", f" envoy " in marks and chunk in marks, marks)
    # (Its page : the menu opened on the Carnet, the carnet de route, shot)
    g.eval('Engine.script("./Data/Ui/menu.miniska", ["carnet"])\nDev.reply("")')
    g.wait(300)
    g.shot("envoy_route")
    t.shot("route")
    for _ in range(3):
        g.press("Escape", 2)
        g.wait(200)
    _quiet(g)
    # (Its four tasks done : the game points past it, it names the next one, written down)
    for k in range(4):
        g.eval(f'Carnet.claim("tache_{chunk}_{k}")')
    after = _at(g)
    t.check("the next one pointed at", after is not None and after != first, (first, after))
    before = len(t.logs("Dialog :"))
    got = g.eval(f'Dev.reply(Walker.useNamed("{name}", -1))', timeout=120)
    _quiet(g)
    said = " ".join(t.logs("Dialog :")[before:])
    t.check("it names the next one", got == "done" and "Tu as tout fait pour nous ici. Un envoyé" in said, (got, said))
    if after is not None:
        note = f"note_envoye_{after[2]}_{after[3]}"
        t.check("written in the notes", g.eval(f'Dev.reply((Carnet.claimed("{note}"): string))') == "true", note)
