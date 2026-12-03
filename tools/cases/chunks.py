"""The chunks of the world as files (World/WorldStreamer) : a chunk whose files cannot be read (one of them gone : a game stopped while it
wrote, a tool) is written again at once and read again, instead of stopping the game."""
import os

from caselib import PLACE, VILLAGE

SEEDS = 1


def rewritten(g, t):
    g.speed(4)
    # (Written : the trainer there once ; then far, out of it : it is read again as it comes)
    name, x, y = PLACE
    g.warp(name, x, y)
    g.wait(800)
    g.warp(*VILLAGE)
    g.wait(800)
    picture = f"{g.folder}/Saves/save1/World/{name}/{name}.bmp"
    if os.path.exists(picture):
        os.remove(picture)
    g.warp(name, x, y + 2)
    g.wait(1500)
    t.check("the game goes on, there", g.eval("Dev.reply(Map.name())").startswith("w_") and bool(t.logs("written again")), g.eval("Dev.reply(Map.name())"))
    t.check("its picture back", os.path.exists(picture))
