"""Warm games and ready saves (tools/case) : games that stay up between two checks (started again when the game was built since), from a save
whose regions are written already (made again when the generator changes)."""
import fcntl
import glob
import hashlib
import os
import shutil
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import spots  # noqa: E402
from sadlib import ROOT, Failure, Game, down, up  # noqa: E402

S = spots.load()
# Where the checks are played : outdoors, out of the region of the start (save1)
PLACE = spots.at(S["place"])
# (Where some cases go : written once too, not by each game)
FAR = (spots.at(S["far"]), spots.at(S["farther"]))
ROOM = (S["room"], 11, 8)
# (Lockstep : fixed logic steps, the engine's dice seeded, every background job (the chunks written, prepared, the regions) done within the
# step that asked for it : the same game whatever the load of the machine and the speed ; ska README "Background jobs and chunk streaming")
ENV = ["--env", "SAD_BATTLE_AUTOPLAY=1", "--env", "SKA_VSYNC=0", "--fixed-step", "--seed", "7", "--env", "SKA_JOBS=lockstep"]


def key():
    """What the written regions depend on."""
    # (The key of the spots too : whatever makes another world)
    h = hashlib.sha1(repr((FAR, PLACE, ROOM, spots.key())).encode())
    # (The packs : a save keeps those it was played with, refused without them)
    h.update(os.environ.get("SAD_PACKS", "").encode())
    # (The places written, as _regions chooses them)
    import inspect
    h.update(inspect.getsource(_regions).encode())
    # (The blocks the cases go to : their _warm_blocks(g))
    for p in sorted(glob.glob(f"{ROOT}/tools/cases/*.py")):
        source = open(p).read()
        if "def _warm_blocks(" in source:
            start = source.index("def _warm_blocks(")
            end = source.find("\ndef ", start + 1)
            h.update(source[start:end if end >= 0 else len(source)].encode())
    for d in ("src/src/Game/Gameplay/World/Generation", "src/src/Game/Gameplay/World/Dungeon", "src/src/Game/Gameplay/World/Borders"):
        for p in sorted(glob.glob(f"{ROOT}/{d}/*")):
            h.update(open(p, "rb").read())
    for p in sorted(glob.glob(f"{ROOT}/Resources/Worldgen/*.png") + glob.glob(f"{ROOT}/Resources/Worldgen/*.txt")):
        h.update(f"{p} {os.path.getsize(p)} {os.path.getmtime(p)}".encode())
    return h.hexdigest()[:10]


def _written(world, quiet=3, limit=90):
    """The chunks around are written (by a thread of the game) : nothing new for a while. Else each warm game writes them, on a core each."""
    begun = changed = time.time()
    last = None
    while time.time() - changed < quiet and time.time() - begun < limit:
        time.sleep(0.2)
        now = {e.name: e.stat().st_mtime for e in os.scandir(world)}
        if now != last:
            last, changed = now, time.time()


def ready():
    """The run whose save has its regions written (made once, whoever asks first)."""
    with open(f"{ROOT}/build/ready.lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        return _ready()


def _regions(g):
    """The blocks the families of cases go to : the middle of each crossing (the Etudes, the crossings, the Croquis go to them) ; theirs
    (their _warm_blocks(g) : tools/cases/*.py)."""
    import importlib.util
    lines = open(f"{g.folder}/Saves/save1/World/borders.txt").read().split("\n")
    top = next(i for i, line in enumerate(lines) if line.startswith("crossings")) + 1
    blocks = [tuple(map(int, line.split()[2:4])) for line in lines[top:top + int(lines[top - 1].split()[1])]]
    for path in sorted(glob.glob(f"{ROOT}/tools/cases/*.py")):
        spec = importlib.util.spec_from_file_location(f"warm_{os.path.basename(path)[:-3]}", path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        if hasattr(module, "_warm_blocks"):
            blocks += module._warm_blocks(g)
    return blocks


def _ready():
    # (Of this worktree : another one has its own, its sessions play beside)
    # (And of its packs : the base's and a pack's kept side by side, a change of SAD_PACKS does not write them again)
    packs = hashlib.sha1(os.environ.get("SAD_PACKS", "").encode()).hexdigest()[:4]
    run = f"ready-{hashlib.sha1(ROOT.encode()).hexdigest()[:4]}-{packs}-{key()}"
    folder = os.path.join(os.environ.get("SKA_RUNS_DIR", f"/tmp/ska-runs-{os.getuid()}"), run)
    if os.path.exists(f"{folder}/ready.stamp"):
        return run
    for old in glob.glob(f"{os.path.dirname(folder)}/{run.rsplit('-', 1)[0]}-*"):
        down(os.path.basename(old))
        shutil.rmtree(old, ignore_errors=True)
    up(run, *ENV)
    g = Game(run)
    g.eval("Walker.settle()")
    for place in (*FAR, PLACE):
        g.warp(*place)
        _written(f"{folder}/Saves/save1/World")
    # (Where the cases go : written once here, else in each warm game, each case, 3 to 15 s a warp)
    for x, y in _regions(g):
        g.warp(f"w_{x // 40}_{y // 40}", x % 40, y % 40)
        _written(f"{folder}/Saves/save1/World")
    g.warp(*ROOM)
    g.wait(500)
    down(run)
    open(f"{folder}/ready.stamp", "w").close()
    return run


def _stamp(base):
    return (base + " " + os.environ.get("SAD_PACKS", "")).strip()


def warm(name, base):
    """The warm game of this name, as it is when the game was not built since ; its scripts read again."""
    g = Game(name)
    try:
        g.ask("ping", timeout=5)
        stamp = os.path.getmtime(f"{g.folder}/warm.stamp")
        # (From the save of this base : a game from an older one (the regions written then) is started again)
        # (And with the same packs : SAD_PACKS, a game of the base is not one of the Kanto pack)
        same = open(f"{g.folder}/warm.stamp").read().strip() == _stamp(base)
        if same and max(os.path.getmtime(p) for p in glob.glob(f"{ROOT}/build/lib/*") + [f"{ROOT}/build/bin/ska_main"]) < stamp:
            g.eval('Dev.reload()\nDev.reply("")')
            return g
    except (Failure, OSError):
        pass
    down(name)
    up(name, "--from", base, *ENV)
    g = Game(name)
    with open(f"{g.folder}/warm.stamp", "w") as stamp:
        stamp.write(_stamp(base))
    # (Not driven, it draws without end : a core)
    g.speed(10)
    g.eval("Walker.settle()")
    # (Its state now, put back before each case : Save.restore, tools/case)
    g.eval('Dev.reply((Save.snapshot("warm"): string))')
    return g
