#!/usr/bin/env python3
"""tools/croquis/solve.py : the plans of the Croquis (the valley's : World/Dungeon/Croquis.cpp ; the base factions' : Data/World/factions/*.ini, the base's and the packs') solved without the game : their shortest ways, by strokes spent.
A plan : rows of "#" wall, "." floor, "~" a gap of bare paper, "A".."F" a bridge sketched over a gap (walked on once painted), "D" the door ;
its easels (a bridge each : painted from a block beside it), its pots (taken from beside : x, y and what it gives back), its canvas (finished
from beside), the strokes at the start. Prints each way that finishes it, the ones with a dead end (the strokes spent, the canvas out of reach)."""
import collections
import sys


def solve(plan, easels, pots, canvas, strokes, refill=0):
    rows = [list(r) for r in plan]
    h, w = len(rows), len(rows[0])
    start = next((x, y) for y in range(h) for x in range(w) if rows[y][x] == "D")
    # (A pot : its block, or its block and what it gives : (x, y, refill))
    pots = [p if len(p) == 3 else (p[0], p[1], refill) for p in pots]
    things = set(easels.values()) | {(p[0], p[1]) for p in pots} | {canvas}

    def reach(painted):
        seen, queue = {start}, collections.deque([start])
        while queue:
            x, y = queue.popleft()
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                n = (x + dx, y + dy)
                if not (0 <= n[0] < w and 0 <= n[1] < h):
                    continue
                c = rows[n[1]][n[0]]
                if n in seen or n in things or c == "#" or c == "~" or (c.isalpha() and c != "D" and c not in painted):
                    continue
                seen.add(n)
                queue.append(n)
        return seen

    def beside(block, area):
        return any((block[0] + dx, block[1] + dy) in area for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))

    first = (frozenset(), frozenset(), strokes)
    paths = {first: []}
    queue = collections.deque([first])
    wins, stuck = [], 0
    while queue:
        state = queue.popleft()
        painted, taken, left = state
        area = reach(painted)
        moves = []
        if beside(canvas, area):
            wins.append(paths[state])
            continue
        for k, e in easels.items():
            if k not in painted and left > 0 and beside(e, area):
                moves.append(((painted | {k}, taken, left - 1), f"paint {k}"))
        for p in pots:
            if p not in taken and beside((p[0], p[1]), area):
                moves.append(((painted, taken | {p}, left + p[2]), f"pot {p[0]},{p[1]}"))
        if not moves:
            stuck += 1
        for nxt, what in moves:
            if nxt not in paths:
                paths[nxt] = paths[state] + [what]
                queue.append(nxt)
    return wins, stuck


def plans():
    """The plans of the game : the valley's, read from World/Dungeon/Croquis.cpp, then those of the base factions (Data/World/factions/<key>.ini
    of the base and of packs/*, by their number) : (name, rows, bridges, easels, pots, canvas, strokes)."""
    import glob
    import os
    import re
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
    src = open(os.path.join(root, "src/src/Game/Gameplay/World/Dungeon/Croquis.cpp")).read()
    out = []
    for block in src.split("dungeon::CroquisPlan{ {")[1:]:
        rows = re.findall(r'"([#.~A-Z]{16})"', block[:block.index("}")])
        rest = block[block.index("}") + 1:]
        bridges = re.search(r'"([A-Z]+)"', rest).group(1)
        rest = rest[rest.index(bridges) + len(bridges) + 1:]
        numbers = [tuple(int(v) for v in t.split(",")) for t in re.findall(r"\{ (-?\d+(?:, -?\d+)*) \}", rest[:rest.index("\n")])]
        line = rest[:rest.index("\n")]
        tail = [int(v) for v in re.findall(r"-?\d+", line[line.rindex("}", 0, line.rstrip().rstrip(",").rstrip().rstrip("}").rfind(",")):])]
        easels = numbers[:len(bridges)]
        pots = [t for t in numbers[len(bridges):] if len(t) == 3]
        canvas = [t for t in numbers[len(bridges):] if len(t) == 2][-1]
        out.append(("the valley", dict(plan=rows, easels=dict(zip(bridges, easels)), pots=pots, canvas=canvas, strokes=tail[0])))
    factions = []
    for path in sorted(glob.glob(os.path.join(root, "Data/World/factions/*.ini")) + glob.glob(os.path.join(root, "packs/*/Data/World/factions/*.ini"))):
        values = {}
        rows = []
        for line in open(path, encoding="utf-8"):
            line = line.rstrip("\n")
            if line.startswith("#") or "=" not in line:
                continue
            key, value = line.split("=", 1)
            if key == "croquis":
                rows.append(value)
            else:
                values[key] = value
        if not rows:
            continue
        pairs = lambda text: [tuple(int(v) for v in part.split()) for part in text.split(",") if part.strip()]
        bridges = values["croquis_bridges"]
        factions.append((int(values["number"]), os.path.basename(path)[:-4], dict(plan=rows, easels=dict(zip(bridges, pairs(values["croquis_easels"]))),
                         pots=pairs(values.get("croquis_pots", "")), canvas=pairs(values["croquis_canvas"])[0], strokes=int(values.get("croquis_strokes", "1")))))
    for number, key, plan in sorted(factions):
        out.append((f"the {key} ({number})", plan))
    return out


if __name__ == "__main__":
    bad = 0
    for name, p in plans():
        wins, stuck = solve(**p)
        print(f"{name} : {len(wins)} way(s), the shortest {wins[0] if wins else None}, {stuck} dead end(s)")
        bad += 0 if len(wins) >= 1 and stuck >= 1 else 1
    sys.exit(1 if bad else 0)
