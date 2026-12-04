#!/usr/bin/env python3
"""golden : reference values of tools/worldgen for its C++ port (src/src/Game/Gameplay/World/Generation), checked by
tests/worldgen (sad_worldgen_test). Each stage of the port adds its values. The fields are summed up by an FNV-1a 64
hash of their exact values (the bits of the floats) : the port must give the same numbers, not close ones.

  tools/worldgen/goldens golden     (its PARTS side by side, kept while what they read does not change : about 4.5 min)
"""
import math
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import worldgen as w  # noqa: E402

# The worlds are summed up without the wild Pokemon of their chunks (their Monsters) : the part "spawns" checks those, alone (a change of
# data/spawns.txt remakes it, in seconds, not the worlds)
w.WRITE_SPAWNS = False

FNV_OFFSET, FNV_PRIME = 0xcbf29ce484222325, 0x100000001b3


def fnv(data):
    h = FNV_OFFSET
    for b in data:
        h ^= b
        h = (h * FNV_PRIME) & 0xFFFFFFFFFFFFFFFF
    return h


def doubles(values):
    return fnv(b"".join(struct.pack("<d", v) for v in values))


def climate(seed, cw, ch):
    """Stage 1 : the climate (biomes, relief) and the height before the villages."""
    world = w.World.__new__(w.World)
    world.seed, world.cw, world.ch = seed, cw, ch
    world.W, world.H = cw * w.CHUNK, ch * w.CHUNK
    world.near_village = {}
    world.climate()
    return world


def cells(seq):
    """A set of blocks, sorted, as bytes (two 32 bits signed integers each)."""
    return fnv(b"".join(struct.pack("<ii", x, y) for x, y in sorted(seq)))


def villages(world):
    """Stage 2a : the villages, the distance to them, the biome weights and the mixes of the corners."""
    world.town = world.village_site()
    world.plan_villages()
    world.near_village = world.distance_to(set().union(*(v.cells for v in world.villages)), 8)
    world.biome_field()
    out = [f"town {world.seed} {world.town[0]} {world.town[1]}"]
    for i, v in enumerate(world.villages):
        name = v.name.encode("utf-8").hex()
        out.append(f"village {world.seed} {i} {v.center[0]} {v.center[1]} {w.BIOMES.index(v.biome)} {name} "
                   f"{len(v.buildings)} {fnv(repr(v.buildings).encode())} {cells(v.road)} {cells(v.footprint)} "
                   f"{cells(v.flowers)} {cells(v.yard)} {cells(v.pond)} {cells(v.pond_ring)}")
    near = sorted(world.near_village.items())
    out.append(f"near {world.seed} {fnv(b''.join(struct.pack('<iii', x, y, d) for (x, y), d in near))}")
    out.append(f"weights {world.seed} {doubles(wt.get(b, 0.0) for line in world.weights for wt in line for b in w.BIOMES)}")
    out.append(f"mixes {world.seed} {fnv(bytes(n for line in world.pal for mix in line for corner in mix for n in corner))}")
    return out


MATS = ["water", "sand", "path", "grass", "pave"]


def terrain(world):
    """Stage 2b : the roads, the terrain (classified, cleaned, its stairs), the places."""
    world.plan_routes()
    world.village_ground = set().union(*(v.yard | v.pond | v.pond_ring for v in world.villages))
    world.terrain = [[world.classify(x, y) for x in range(world.W)] for y in range(world.H)]
    for _ in range(8):
        world.clean()
        if not world.place_stairs():
            break
    world.plan_pois()
    out = [f"routes {world.seed} {cells(world.routes)} {len(world.route_paths)}"]
    for a, b, path in world.route_paths:
        out.append(f"route {world.seed} {a} {b} {len(path)} {fnv(b''.join(struct.pack('<ii', x, y) for x, y in path))}")
    near = sorted(world.near_route.items())
    out.append(f"nearroute {world.seed} {fnv(b''.join(struct.pack('<iii', x, y, d) for (x, y), d in near))}")
    out.append(f"terrain {world.seed} {fnv(bytes(v for line in world.terrain for m, lv in line for v in (MATS.index(m), lv)))}")
    out.append(f"stairs {world.seed} {cells(world.stairs)}")
    for p in world.pois:
        spur = b''.join(struct.pack('<ii', x, y) for x, y in p["spur"])
        out.append(f"poi {world.seed} {p['kind']} {p['x']} {p['y']} {p['w']} {p['h']} {fnv(spur)} {w.BIOMES.index(p['biome'])}")
    return out


def tile(c):
    return "None" if c is None else str(c)


def grid(g):
    """A grid of tiles as text : a tile id, an animated tile's name or None, by rows."""
    return fnv(";".join(",".join(tile(c) for c in line) for line in g).encode())


def layers(world):
    """Stage 3a : the tiles of each block of the three layers, the blocks walked on, the events, the light, the rooms."""
    world.layers = {l: [[None] * world.W for _ in range(world.H)] for l in ("", "M", "T")}
    world.walk = [[True] * world.W for _ in range(world.H)]
    world.taken = set()
    world.objects = {}
    world.chip = w.Tiles()
    world.build()
    keys = sorted(world.chip.ids.items(), key=lambda kv: kv[1])
    out = [f"tiles {world.seed} {len(keys)} {fnv(chr(10).join(repr(k) for k, _ in keys).encode())}"]
    for name, l in (("base", ""), ("middle", "M"), ("top", "T")):
        out.append(f"layer {world.seed} {name} {grid(world.layers[l])}")
    out.append(f"walk {world.seed} {fnv(bytes(int(v) for line in world.walk for v in line))}")
    out.append(f"taken {world.seed} {cells(world.taken)}")
    out.append(f"objects {world.seed} {fnv(b''.join(struct.pack('<iid', x, y, v) for (x, y), v in sorted(world.objects.items())))}")
    out.append(f"items {world.seed} {fnv(b''.join(struct.pack('<iii', x, y, i) for x, y, i in world.items))}")
    events = [chr(10).join(world.chunk_events(cx, cy)) for cy in range(world.ch) for cx in range(world.cw)]
    out.append(f"events {world.seed} {fnv(chr(12).join(events).encode('utf-8'))}")
    light = bytes(v for j in range(world.H + 1) for i in range(world.W + 1) for v in world.corner_light(i, j))
    out.append(f"light {world.seed} {fnv(light)}")
    for i, room in enumerate(world.rooms):
        out.append(f"room {world.seed} {i} {room['template']} {fnv(chr(10).join(room['rows']).encode())} "
                   f"{grid(room['layers'][''])} {grid(room['layers']['M'])} "
                   f"{fnv(bytes(int(v) for line in room['walk'] for v in line))} "
                   f"{fnv(chr(10).join(room['events']).encode('utf-8'))}")
    return out


def chip_slots(chip, grids):
    """The cells of the chipset of the blocks of a map : grids of (tile, mix) or None."""
    return fnv(";".join(",".join("-" if c is None else "%d_%d" % chip.cells[c] for c in line)
                        for g in grids for line in g).encode())


def chip_line(name, chip, grids):
    return f"{name} {chip.rows} {chip.used} {fnv(chip.image.tobytes())} {fnv(chip.col.tobytes())} " \
           f"{fnv(repr(chip.water).encode())} {chip_slots(chip, grids)} {fnv(chip.mask.tobytes())}"


def chipsets(world):
    """Stage 3b : the chipset of each chunk and of the rooms (every tile is in the atlas of tools/worldgen/atlas.py)."""
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Resources", "Worldgen",
                           "tiles.txt")) as f:
        atlas = {line.rstrip("\n").split(" ", 4)[4] for line in f}
    missing = [k for k, _ in world.chip.ids if repr(k) not in atlas]
    if missing:
        raise SystemExit(f"golden : tiles not in the atlas (tools/worldgen/atlas.py) : {missing[:5]}")
    out = []
    for cy in range(world.ch):
        for cx in range(world.cw):
            grids = []
            for l in ("", "M", "T"):
                grids.append([[(world.layers[l][y][x], world.pal[y][x]) if world.layers[l][y][x] is not None else None
                               for x in range(cx * w.CHUNK, cx * w.CHUNK + w.CHUNK)]
                              for y in range(cy * w.CHUNK, cy * w.CHUNK + w.CHUNK)])
            used = {c for g in grids for line in g for c in line if c is not None}
            out.append(chip_line(f"chipset {world.seed} {cx} {cy}", w.Chipset(world.chip, used), grids))
    grids = [[[(c, w.MEADOW) if c is not None else None for c in line] for line in room["layers"][l]]
             for room in world.rooms for l in ("", "M")]
    used = {c for g in grids for line in g for c in line if c is not None}
    out.append(chip_line(f"roomchipset {world.seed}", w.Chipset(world.chip, used), grids))
    return out


def file_hash(path):
    """A file of a world : the bytes of a text, the size and the RGB pixels of an image."""
    if path.endswith((".bmp", ".png", ".col", ".prop", ".mask")):
        from PIL import Image
        im = Image.open(path).convert("RGB")
        return fnv(struct.pack("<ii", im.width, im.height) + im.tobytes())
    with open(path, "rb") as f:
        return fnv(f.read())


def files(world):
    """Stage 3c : the files of the world (World.write), each summed up (file_hash)."""
    import shutil
    import tempfile
    here = os.path.dirname(os.path.abspath(__file__))
    root = tempfile.mkdtemp(prefix="golden_world_")
    try:
        os.symlink(os.path.join(here, "..", "..", "Resources"), os.path.join(root, "Resources"))
        os.makedirs(os.path.join(root, "Sprites", "Charsets"))
        world.write(root, f"seed{world.seed}")
        base = os.path.join(root, "Data", "Worlds", f"seed{world.seed}")
        out = []
        for folder, _, names in sorted(os.walk(base)):
            for name in sorted(names):
                path = os.path.join(folder, name)
                out.append(f"file {world.seed} {os.path.relpath(path, base)} {file_hash(path)}")
        return sorted(out)
    finally:
        shutil.rmtree(root)


def noise():
    out = []
    for args in ((0, 0, 0), (5, -3, 7), (-12, 40, 1234), (123456, 654321, 99)):
        out.append(f"h01 {args[0]} {args[1]} {args[2]} {w.h01(*args)!r}")
    for x, y, seed, octaves in ((0.5, 0.25, 7, 4), (-3.7, 12.9, 42, 3), (100.0 / 30.0, 7.0 / 11.0, 57, 2)):
        out.append(f"fbm {x!r} {y!r} {seed} {octaves} {w.fbm(x, y, seed, octaves)!r}")
    return out


def world_of(seed):
    world = climate(seed, 8, 8)
    names = w.BIOMES
    out = [f"labels {seed} {fnv(bytes(names.index(b) for line in world.label for b in line))}",
           f"relief {seed} {doubles(v for line in world.relief for v in line)}",
           f"chunks {seed} " + "".join(str(names.index(world.biome[(cx, cy)])) for cy in range(world.ch) for cx in range(world.cw)),
           f"height {seed} {doubles(world.height(x, y) for y in range(world.H) for x in range(world.W))}"]
    out += villages(world)
    out += terrain(world)
    out += layers(world)
    out += chipsets(world)
    if seed == 7:
        out += files(world)
    return out


def spawns():
    """The wild Pokemon of each kind of chunk as a chunk writes them (write_spawns : <map>/Monsters/<i>.ini) : each file summed up, with the
    levels of the table (zone 0 : the finite world) and of a few zones of the infinite world (ZONE_SPREAD around)."""
    import shutil
    import tempfile
    import infinite as inf
    w.WRITE_SPAWNS = True
    w.spawns_of("meadow")
    out = []
    for kind in list(w._SPAWNS):
        for zone in (0, 1, 9, 40):
            levels = None if zone == 0 else (max(1, zone - inf.ZONE_SPREAD), zone + inf.ZONE_SPREAD)
            tmp = tempfile.mkdtemp(prefix="golden_spawns_")
            try:
                w.write_spawns(os.path.join(tmp, "Monsters"), kind, levels)
                names = sorted(os.listdir(os.path.join(tmp, "Monsters")), key=lambda n: int(n.split(".")[0]))
                out.append(f"spawns {kind} {zone} {len(names)}")
                out += [f"spawn {kind} {zone} {name} {file_hash(os.path.join(tmp, 'Monsters', name))}" for name in names]
            finally:
                shutil.rmtree(tmp)
    w.WRITE_SPAWNS = False
    return out


# The parts of the file, in its order : each alone gives its lines (tools/worldgen/goldens runs them side by side and
# keeps them while what they read does not change)
PARTS = {"noise": noise, "spawns": spawns, "seed7": lambda: world_of(7), "seed42": lambda: world_of(42)}


def main():
    names = sys.argv[1:] or list(PARTS)
    out = []
    for name in names:
        out += PARTS[name]()
    print("\n".join(out))


if __name__ == "__main__":
    main()
