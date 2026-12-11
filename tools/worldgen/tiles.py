#!/usr/bin/env python3
"""tiles : the drawings of the tiles of the world and what the game must know of each (its depth, its properties, its
collision mask), by its key. The world itself is made by the C++ generator (src/src/Game/Gameplay/World/Generation) : it
places keys, and reads their images and these facts from Resources/Worldgen, made from here by tools/worldgen/atlas.py
(tiles.png, tiles.txt, painted.png, masks.png) and shapes.py (shapes.txt). Drawn with the tools of tools/tilegen ; a
painted tile (tools/render3d) replaces its drawing.
"""
import math
import os
import sys
from PIL import Image, ImageChops, ImageFilter

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tilegen"))
import tilegen as g  # noqa: E402
from tilegen import Scene, N, T, V, KEY, h01  # noqa: E402
import rooms  # noqa: E402

# The animated tiles (4 frames, stacked in the chipset) : ids of the tiles, like the others
WATER_CELL, FLOWER_CELL, TALL_CELL = "water", "flower", "tall"
CAMPFIRE_CELL = "campfire"
ANIMATED = {WATER_CELL: g.water, FLOWER_CELL: g.flowers, TALL_CELL: g.tall_grass, CAMPFIRE_CELL: g.campfire}
ANIMATED_WALK = {WATER_CELL: False, FLOWER_CELL: True, TALL_CELL: True, CAMPFIRE_CELL: False}
# The life of the villages : the lanterns of the lamps flicker, the fountains splash, the flower beds sway, butterflies
FLOWERBED_COLOURS = ["roofr", "flower", "roofb", "orange"]
ANIMATED["lamphead"], ANIMATED_WALK["lamphead"] = g.lamp_head, True
ANIMATED["butterfly"], ANIMATED_WALK["butterfly"] = g.butterfly, True
for _c in range(2):
    for _r in range(2):
        ANIMATED[f"fountain_{_c}_{_r}"] = (lambda c, r: lambda f: g.fountain(c, r, f))(_c, _r)
        ANIMATED_WALK[f"fountain_{_c}_{_r}"] = False
for _colour in FLOWERBED_COLOURS:
    ANIMATED[f"flowerbed_{_colour}"] = (lambda col: lambda f: g.flowerbed_anim(col, f))(_colour)
    ANIMATED_WALK[f"flowerbed_{_colour}"] = True
# Biomes (tilegen.BIOMES : their colours, their tree) : one per chunk, the village's is the meadow. Their borders
# wander away from the chunk edges and blend over about 10 blocks : colours (gradients), vegetation, trees.
BIOMES = list(g.BIOMES)


# 8 neighbours : N E S W, then NE SE SW NW
D8 = [(0, -1), (1, 0), (0, 1), (-1, 0), (1, -1), (1, 1), (-1, 1), (-1, -1)]
# The grounds over one another : a higher one reaches into the cells of a lower one (the paving : straight curbs)
PRIORITY = {"water": 0, "pave": 0.5, "sand": 1, "path": 2, "grass": 3}
# The trees : their width, and their rows (dy from the block of the canopy bottom, row of the image, kind : "top" over
# the characters, "canopy" blocks and covers them, "trunk" blocks)
TREE_SHAPES = {
    "round": (3, [(-2, 0, "top"), (-1, 1, "top"), (0, 2, "canopy"), (1, 3, "trunk")]),
    "pine": (2, [(-1, 0, "top"), (0, 1, "canopy"), (1, 3, "trunk")]),
    "snowpine": (2, [(-1, 0, "top"), (0, 1, "canopy"), (1, 3, "trunk")]),
    "cactus": (2, [(-1, 0, "top"), (0, 1, "canopy"), (1, 3, "trunk")]),
}


# ---------------------------------------------------------------- the neighbours of a block


def mask8(cell_is, x, y):
    """The neighbours of (x, y) for which cell_is(nx, ny) : 8 bits (N E S W NE SE SW NW). A diagonal counts only when
    its two sides do not (else it changes nothing) : at most 47 different masks."""
    bits = [cell_is(x + dx, y + dy) for dx, dy in D8]
    for k, (a, b) in zip(range(4, 8), ((0, 1), (2, 1), (2, 3), (0, 3))):
        if bits[a] or bits[b]:
            bits[k] = False
    return tuple(bits)


# ---------------------------------------------------------------- tiles (drawn with the tilegen style)

def wobble(t, phase):
    """A depth (voxels) along an edge, periodic on a tile : two tiles side by side meet on the same depth."""
    return 4.2 + 0.9 * math.sin(2 * math.pi * t / 8 + phase) + 0.5 * math.sin(2 * math.pi * t / 16 * 3 + 2 * phase)


def intrusion(mask, straight=False):
    """The voxels of a tile taken by the neighbours of the mask (rounded, wavy edges ; straight : the edges of a
    paving, square corners)."""
    inside = [[False] * N for _ in range(N)]
    for y in range(N):
        for x in range(N):
            cx, cy = x + 0.5, y + 0.5
            if straight:
                d = 3
                inside[y][x] = (mask[0] and cy < d) or (mask[1] and N - cx < d) or (mask[2] and N - cy < d) \
                    or (mask[3] and cx < d) or (mask[4] and cy < d and N - cx < d) \
                    or (mask[5] and N - cy < d and N - cx < d) or (mask[6] and N - cy < d and cx < d) \
                    or (mask[7] and cy < d and cx < d)
                continue
            hit = False
            if mask[0] and cy < wobble(cx, 0.0):
                hit = True
            if mask[1] and N - cx < wobble(cy, 1.3):
                hit = True
            if mask[2] and N - cy < wobble(cx, 2.1):
                hit = True
            if mask[3] and cx < wobble(cy, 0.7):
                hit = True
            for k, (px, py) in zip(range(4, 8), ((N, 0), (N, N), (0, N), (0, 0))):
                if mask[k] and math.hypot(cx - px, cy - py) < 5.0:
                    hit = True
            inside[y][x] = hit
    return inside


def fill(s, mat, seed, speckles=4):
    for y in range(N):
        for x in range(N):
            s.put(x, y, mat, 0, 1, 2)
    for i in range(speckles):
        x, y = int(h01(i, 1, 70 + seed) * N), int(h01(i, 2, 70 + seed) * N)
        s.put(x, y, mat, 0, 1, 3 if i % 2 else 1)


def smooth_intrusion(mask, straight):
    """The intrusion of a mask at one pixel per pixel (L, 255 inside) : rounded edges (a paving keeps its square ones)."""
    inside = intrusion(mask, straight)
    m = Image.new("L", (N, N))
    m.putdata([255 if inside[y][x] else 0 for y in range(N) for x in range(N)])
    if straight:
        return m.resize((T, T), Image.NEAREST)
    return m.resize((T, T), Image.BICUBIC).point(lambda v: 255 if v >= 128 else 0)


def shaded(image, mask, factor):
    """The image darker (times factor) where the mask is set."""
    dark = image.point(lambda v: int(v * factor))
    return Image.composite(dark, image, mask)


def painted_ground(mat, over_mat, mask, shade_north, variant):
    """A ground tile from the painted grounds (tilegen.ground_texture) : the other material reaching into it through the
    mask, a darker rim inside its edge and a thin shadow outside, the shadow of a cliff to the north. None : not
    painted."""
    base = g.ground_texture(mat, variant)
    over = g.ground_texture(over_mat, variant) if over_mat else None
    if base is None or (over_mat and over is None):
        return None
    out = base.convert("RGB")
    if over_mat:
        m = smooth_intrusion(mask, straight=mat == "pave")
        out.paste(over.convert("RGB"), (0, 0), m)
        rim = ImageChops.subtract(m, m.filter(ImageFilter.MinFilter(3)))
        band = ImageChops.subtract(m.filter(ImageFilter.MaxFilter(3)), m)
        out = shaded(shaded(out, rim, 0.86), band, 0.84)
    if shade_north:                                  # the foot of a cliff face, to the north : its shadow fades
        fade = Image.new("L", (T, T), 0)
        fade.putdata([max(0, 255 - y * 26) for y in range(T) for _ in range(T)])
        out = Image.composite(out.point(lambda v: int(v * 0.62)), out, fade)
    return out.convert("RGBA")


def ground(mat, over_mat=None, mask=None, shade_north=False, variant=0):
    """A ground tile : its material, the neighbours of another material reaching into it, the shadow of a cliff."""
    if mat == "grass" and over_mat is None and not shade_north:
        return g.grass(variant)
    image = painted_ground(mat, over_mat, mask, shade_north, variant)
    if image is not None:
        return image
    s = Scene(N, N)
    if mat == "grass":
        g.grass_field(s, variant)
    elif mat == "pave":                              # slabs in staggered rows, their joints
        for y in range(N):
            for x in range(N):
                joint = y % 8 == 7 or (x + (4 if y // 8 % 2 else 0)) % 8 == 7
                s.put(x, y, "pave", 0, 1, 1.35 if joint else 2.35 if y % 8 == 0 else 2.0)
    else:
        fill(s, mat, 30 + variant, 6)
        if mat == "path":
            for i in range(3):                      # pebbles
                s.put(int(h01(i, 5, 41) * N), int(h01(i, 6, 41) * N), "stone", 0, 1, 2)
    if over_mat:
        inside = intrusion(mask, straight=mat == "pave")
        over = Scene(N, N)
        if over_mat == "grass":
            g.grass_field(over, variant)
        for y in range(N):
            for x in range(N):
                if inside[y][x]:
                    edge = any(0 <= x + dx < N and 0 <= y + dy < N and not inside[y + dy][x + dx]
                               for dx, dy in D8[:4])
                    t = over.tone[y][x] if over_mat == "grass" and not edge else 1 if edge else 2
                    s.put(x, y, over_mat, 0, 1, t)
                elif any(0 <= x + dx < N and 0 <= y + dy < N and inside[y + dy][x + dx] for dx, dy in D8[:4]):
                    s.tone[y][x] = 0.9 if mat == "pave" else 1   # the curb of a paving, the shadow of the edge
    if shade_north:                                  # the foot of a cliff face, to the north
        for y in range(3):
            for x in range(N):
                s.tone[y][x] = 0 if y == 0 else 1 if y == 1 else min(2, s.tone[y][x] or 2)
    return s.render()


def water_overlay(over_mat, mask):
    """Over the water (the animated cell under it) : the bank reaching into the water, a foam line along it."""
    over = g.ground_texture(over_mat)
    if over is not None:                             # painted : the bank, its darker rim, a line of foam on the water
        m = smooth_intrusion(mask, straight=over_mat == "pave")
        out = Image.new("RGB", (T, T), KEY)
        foam = ImageChops.subtract(m.filter(ImageFilter.MaxFilter(5)), m)
        out.paste((236, 246, 250), (0, 0), foam)
        rim = ImageChops.subtract(m, m.filter(ImageFilter.MinFilter(3)))
        out.paste(shaded(over.convert("RGB"), rim, 0.82), (0, 0), m)
        return out.convert("RGBA")
    s = Scene(N, N)
    inside = intrusion(mask, straight=over_mat == "pave")
    for y in range(N):
        for x in range(N):
            if inside[y][x]:
                edge = any(0 <= x + dx < N and 0 <= y + dy < N and not inside[y + dy][x + dx] for dx, dy in D8[:4])
                s.put(x, y, over_mat, 0, 1, 1 if edge else 2.4 if over_mat == "pave" else 2)
            elif any(0 <= x + dx < N and 0 <= y + dy < N and inside[y + dy][x + dx] for dx, dy in D8[:4]):
                s.put(x, y, "water", 0, 1, 3)       # foam
    return s.render()


# The light of a voxel tone on a painted material (tone 2 : the material as painted) : the bands, the lips, the shadows of
# a voxel scene kept, its colours and its grain painted (repaint)
TONE_LIGHT = (0.6, 0.8, 1.0, 1.14)


def repaint(s, variant=0):
    """A voxel scene (a tile) in the painted materials (tilegen.ground_texture : grass, path, sand, pave, rock, stone) :
    each voxel the painted texture of its material, lighter or darker by its tone. None : a material not painted."""
    textures = {}
    for row in s.mat:
        for m in row:
            if m and m not in textures:
                texture = g.ground_texture(m, variant)
                if texture is None:
                    return None
                textures[m] = texture.convert("RGB").load()
    out = Image.new("RGB", (T, T), KEY)
    po = out.load()
    for vy in range(N):
        for vx in range(N):
            m = s.mat[vy][vx]
            if not m:
                continue
            t = 2.0 if s.tone[vy][vx] is None else max(0.0, min(3.0, float(s.tone[vy][vx])))
            k = min(2, int(t))
            light = TONE_LIGHT[k] + (TONE_LIGHT[k + 1] - TONE_LIGHT[k]) * (t - k)
            tex = textures[m]
            for y in range(vy * V, vy * V + V):
                for x in range(vx * V, vx * V + V):
                    r, gr, b = tex[x, y]
                    po[x, y] = (min(255, int(r * light)), min(255, int(gr * light)), min(255, int(b * light)))
    return out.convert("RGBA")


def scene_image(s, variant=2, name=None):
    """The image of a scene : its painted image ("name" : tools/render3d scenes/tiles_cliffs.js), else repainted when
    its materials are (repaint), else rendered ; the scene kept with it (tile_mask reads the materials of its voxels :
    the layout of the painted cliffs is the one of the voxel ones)."""
    img = (g.painted(name) if name else None) or repaint(s, variant) or s.render()
    img.info["scene"] = s
    return img


def cliff(low, stairs=False, foot=False):
    """A cell of a plateau next to lower ground (low : 8 bits, N E S W NE SE SW NW). A low south : a rock face in
    the lower part of the cell (the plateau seen from the front) ; a low west or east : the rock side ; a low north :
    the rim. Stairs : steps cut in the face."""
    s = Scene(N, N)
    g.grass_field(s, 2)
    if low[0]:                                       # the back of the plateau : a rock rim, its top in the light
        for x in range(N):
            s.put(x, 0, "rock", 0, 1, 1)
            s.put(x, 1, "rock", 0, 1, 3)
            s.put(x, 2, "rock", 0, 1, 2)
            s.put(x, 3, "grass", 0, 1, 1)
    side = 6                                         # the rock of the sides : half the cell, in layers
    for y in range(N):
        layer = 1 if y % 4 == 3 else 0
        if low[3]:                                   # the west side, in the light
            for x in range(side):
                s.put(x, y, "rock", 0, 1, (2 if x == 0 else 3) - layer)
            s.put(side, y, "grass", 0, 1, 1)
        if low[1]:                                   # the east side, in the shade
            for x in range(N - side, N):
                s.put(x, y, "rock", 0, 1, max(0, (0 if x == N - 1 else 1) - layer))
            s.put(N - side - 1, y, "grass", 0, 1, 1)
    for k, (px, py) in zip(range(4, 8), ((N, 0), (N, N), (0, N), (0, 0))):
        if low[k]:
            for y in range(N):
                for x in range(N):
                    d = math.hypot(x + 0.5 - px, y + 0.5 - py)
                    if d < 3.2:
                        s.put(x, y, "rock", 0, 1, 1 if d < 2.2 else 2)
    if low[2]:
        top = 6
        for y in range(top, N):
            for x in range(N):
                band = (y - top) % 4
                t = 3 if y == top else 0 if y == N - 1 and not foot else 1 if band == 3 else 2
                if h01(x // 3, y // 4, 77) < 0.15 and y not in (top, N - 1):
                    t = 1                            # a crack
                if low[3] and x < 3 and y > top:
                    t = min(3, t + 1)                # the west end of the face, in the light
                if low[1] and x > N - 4 and y > top:
                    t = max(0, t - 1)                # the east end, in the shade
                s.put(x, y, "rock", 0, 1, t)
        for x in range(N):
            s.put(x, top - 1, "grass", 0, 1, 1)      # the lip of the grass over the face
        if stairs:
            for y in range(top - 1, N):
                for x in range(4, 12):
                    step = (y - top + 1) % 3
                    s.put(x, y, "stone", 0, 1, 3 if step == 0 else 2 if step == 1 else 1)
                s.put(3, y, "rock", 0, 1, 0)
                s.put(12, y, "rock", 0, 1, 0)
    bits = "".join("1" if v else "0" for v in low)
    return scene_image(s, name=f"cliff_{bits}_{int(bool(stairs))}_{int(bool(foot))}")


def cliff_foot(mat, west, east, stairs=False):
    """The lower part of a rock face, on the block under it (a face is about 1.5 blocks high) : the rock bands go
    on from the face above, then the ground at its foot, in the shade. west, east : the face goes on that side (else
    its end, in the light to the west, in the shade to the east). Stairs : the steps go on down to the ground."""
    s = Scene(N, N)
    if mat == "grass":
        g.grass_field(s, 2)
    else:
        fill(s, mat, 31, 4)
    bottom = 11                                      # the face ends here, the ground below
    for y in range(bottom):
        band = (y + N - 6) % 4
        for x in range(N):
            t = 1 if band == 3 else 2
            if h01(x // 3, (y + 16) // 4, 77) < 0.15:
                t = 1                                # a crack
            if not west and x < 3:
                t = min(3, t + 1)
            if not east and x > N - 4:
                t = max(0, t - 1)
            s.put(x, y, "rock", 0, 1, 0 if y == bottom - 1 else t)
    for y in range(bottom, bottom + 2):              # the shadow at the foot of the face
        for x in range(N):
            s.tone[y][x] = 0 if y == bottom else 1
    if stairs:
        for y in range(0, N):
            for x in range(4, 12):
                step = (y + N - 5) % 3
                s.put(x, y, "stone", 0, 1, 3 if step == 0 else 2 if step == 1 else 1)
            if y < bottom:
                s.put(3, y, "rock", 0, 1, 0)
                s.put(12, y, "rock", 0, 1, 0)
    return scene_image(s, name=f"foot_{mat}_{int(bool(west))}_{int(bool(east))}_{int(bool(stairs))}")


# ---------------------------------------------------------------- the tiles of the world


_MASKS = {}


_TREES = {}
_STAMPS = {}


def stamp_makers():
    """The structures stamped on the world (World.stamp) : name -> its image, drawn in the current palette."""
    out = {}
    for b in BIOMES:
        out[f"center_{b}"] = lambda b=b: g.styled(g.healing_center(), b).render()
        for roof in ROOFS:
            out[f"house_{roof}_{b}"] = lambda b=b, rf=roof: g.styled(g.house(rf), b).render()
    for canvas in ["roofo", "roofg", "roofb", "roofr"]:
        out[f"tent_{canvas}"] = lambda cv=canvas: g.tent(cv)
    for broken in (False, True):
        out[f"pillar_{broken}"] = lambda br=broken: g.pillar(br)
    # The remains of the Marées (World::placeRemains)
    out["remain_arch"] = g.remain_arch
    out["remain_shrine"] = g.remain_shrine
    out["remain_basin"] = g.remain_basin
    for broken in (False, True):
        out[f"remain_column_{broken}"] = lambda br=broken: g.remain_column(br)
    return out


# The flagstones of the remains by their corners ("1011" : -x-z, +x-z, +x+z, -x+z), the lattice, the medallion ; the pavings of the cities
# (Generation/City.h floors= : tools/render3d scenes/ancient.js PAVINGS, Generation/Hooks.cpp PavingDrawn)
ANCIENT = [format(i, "04b") for i in range(1, 16)] + ["1111b", "m"]
PAVINGS = ["ancient", "mosaic", "slab", "cobble", "pebble"]


def crop(img, c, r):
    return img.crop((c * T, r * T, c * T + T, r * T + T))


def draw_key(key, walkable):
    """The image of a tile (not animated) from its key, in the current palette : the keys the C++
    generator places (Generation/Layers)."""
    kind = key[0]
    if kind == "cliff":
        return cliff(*key[1:])
    if kind == "bank":
        return water_overlay(*key[1:])
    if kind == "foot":
        return cliff_foot(*key[1:])
    if kind == "ground":
        return ground(key[1], None, None, key[4]) if len(key) == 6 else ground(*key[1:])
    if kind == "grass":
        return g.grass(key[1])
    if kind == "stamp":
        name, c, r = key[1:]
        tile = crop(stamp_image(name, STAMP_MAKERS[name]), c, r)
        return tile if r == 0 else g.over(tile, g.grass(0))
    if kind == "tree":
        style, row, c = key[1:]
        return tree_part(style, row, c)
    if kind == "emblem":
        return g.emblem(*key[1:])
    if kind in PAVINGS:
        return g.paving(kind, key[1])
    if kind == "lamp":
        return g.lamp().crop((0, T, T, 2 * T))
    if kind == "fence":
        return g.fence_post(key[1]) if key[1] else g.fence()
    if kind == "flowerpot":
        return g.flowerpot(key[1])
    simple = {"bench": g.bench, "bin": g.bin_, "mailbox": g.mailbox, "barrel": g.barrel, "bush": g.bush,
              "crops": g.crops, "well": g.well, "lily": g.lily, "boulder": g.boulder, "log seat": g.log_seat,
              "sign": g.sign, "reef": g.reef}
    if kind == "deep":
        return g.deep(key[1])
    if kind in simple:
        return simple[kind]()
    return rooms.draw_key(key)


# The depth of the tiles (the property "base" of a tileset, written in the .prop of each chipset, read by the game :
# ska TileProperties) : FLAT, a tile on the ground (drawn under the characters) ; n >= 0, a part of an object standing n
# blocks lower (drawn over the characters behind that base line, under the ones in front of it)
FLAT = -1
# The objects standing on their block (the posts, the furniture of the villages, the rocks)
STANDING = {"lamp", "fence", "flowerpot", "bench", "bin", "mailbox", "barrel", "bush", "well", "boulder", "log seat",
            "sign", "reef"}
ANIMATED_BASE = {"lamphead": 1, CAMPFIRE_CELL: 0, "fountain_0_0": 1, "fountain_1_0": 1, "fountain_0_1": 0,
                 "fountain_1_1": 0}
# The properties of the tiles for the game (the bits of the red of the .prop of the chipsets : ska TileProperties
# bitMask, 1 is the water of the engine) : HIDEOUT, a wild chromis may come out of it (a bin, a bush, a trunk... : the
# scripts read it, Data/Battle/arrivals.miniska) ; GRASS, tall grass (the legs of a character in it are not drawn :
# TallGrassSystem ; a sprout hides in it) ; CANOPY, the leaves of a tree, its top rows too (a larva drops from
# them, onto a block with no leaves over it) ; ROCK, a
# boulder (a spark of fire hides behind it)
HIDEOUT = 2
GRASS = 4
CANOPY = 8
ROCK = 16
# (The bits from 256 : the blue of the .prop)
CLIFF_DOWN = 256
HIDEOUTS = {"bin", "barrel", "log seat", "bush"}
_STAMP_ROWS = {}


def tile_flags(key):
    """The properties of a tile (its key, or the name of an animated tile) for the game : bits (HIDEOUT, GRASS, CANOPY,
    ROCK)."""
    if isinstance(key, str):
        return GRASS if key == TALL_CELL else 0
    if key[0] == "tree":
        style, row, c = key[1:]
        parts = TREE_SHAPES[style][1]
        if any(part == "trunk" and part_row == row for _, part_row, part in parts):
            return HIDEOUT
        # The leaves : its canopy and its top rows (a larva drops from the canopy, onto a block with no leaves over it)
        leaves = style != "cactus" and any(part in ("canopy", "top") and part_row == row for _, part_row, part in parts)
        return CANOPY if leaves else 0
    if key[0] == "cliff":
        # The sides it goes down by (north, east, south, west) : the player jumps off them
        return sum(CLIFF_DOWN << k for k in range(4) if key[1][k])
    if key[0] == "boulder":
        return ROCK
    return HIDEOUT if key[0] in HIDEOUTS else 0


# The collision mask of a tile (the walls of the game : ska Tile::mask, the .png.mask of the chipsets) : 4 x 4 cells of
# 12 pixels (4 x 4 voxels), a bit by cell (bit row * 4 + column) set when the cell is solid. A walkable tile : none. The
# rock of a cliff : the cells more than half rock (the rim of a plateau, its corners, its face : the grass next to them
# stays free). A tree : its trunk only (its canopy and its top are drawn over the characters, they walk behind them). An
# object (a post, a bench, a building) : the cells a fifth drawn, down to the bottom of the tile (it stands on the ground).
MASK_CELLS = 4
FULL_MASK = (1 << (MASK_CELLS * MASK_CELLS)) - 1
_MASKS = {}


def mask_of(count, total, threshold, strict):
    """A bit mask of the cells : count(cx, cy) solid units of a cell out of "total"."""
    bits = 0
    for cy in range(MASK_CELLS):
        for cx in range(MASK_CELLS):
            n = count(cx, cy)
            if n > threshold * total if strict else n >= threshold * total:
                bits |= 1 << (cy * MASK_CELLS + cx)
    return bits


def scene_mask(s, x0, y0, solid, threshold, strict):
    """The mask of the tile of a scene at the voxel x0, y0 : its voxels of a solid material."""
    k = N // MASK_CELLS
    return mask_of(lambda cx, cy: sum(1 for j in range(k) for i in range(k)
                                      if s.mat[y0 + cy * k + j][x0 + cx * k + i] in solid), k * k, threshold, strict)


def image_mask(img):
    """The mask of an object drawn on the key colour : its drawn pixels."""
    k = T // MASK_CELLS
    px = img.convert("RGB").load()
    return mask_of(lambda cx, cy: sum(1 for j in range(k) for i in range(k)
                                      if px[cx * k + i, cy * k + j] != KEY), k * k, 0.2, False)


def stands(bits):
    """An object stands on the ground : its cells go down to the bottom of the tile."""
    for cx in range(MASK_CELLS):
        for cy in range(MASK_CELLS):
            if bits >> (cy * MASK_CELLS + cx) & 1:
                for below in range(cy, MASK_CELLS):
                    bits |= 1 << (below * MASK_CELLS + cx)
                break
    return bits


def tile_mask(key, walkable):
    """The collision mask of a tile (its key, or the name of an animated tile)."""
    if walkable:
        return 0
    if (key, walkable) in _MASKS:
        return _MASKS[(key, walkable)]
    bits = FULL_MASK
    if isinstance(key, str):
        if key in ANIMATED and key != WATER_CELL:
            bits = stands(image_mask(ANIMATED[key](0)))
    elif key[0] in ("cliff", "foot"):
        img = draw_key(key, walkable)
        bits = scene_mask(img.info["scene"], 0, 0, {"rock"}, 0.5, True) if "scene" in img.info else FULL_MASK
    elif key[0] == "tree":
        style, row, c = key[1:]
        part = [p for _, r, p in TREE_SHAPES[style][1] if r == row][0]
        if part != "trunk":
            bits = 0                                 # drawn over the characters : they walk behind it
        else:
            scene = g.round_tree() if style == "round" else g.cactus_scene() if style == "cactus" else \
                g.tree_scene(snow=style == "snowpine")
            src = {0: 0, 1: 1, 2: 1, 3: 2}[row] if style == "cactus" else row
            # Its trunk (the foliage reaching down into the row is drawn over the characters ; a cactus : its body)
            solid = {"wood", "leaf", "white"} if style == "cactus" else {"wood"}
            bits = stands(scene_mask(scene, c * N, src * N, solid, 0.2, False))
    elif key[0] == "stamp":
        name, c, r = key[1:]
        bits = stands(image_mask(crop(stamp_image(name, STAMP_MAKERS[name]), c, r)))
    else:
        img = draw_key(key, walkable)
        drawn = image_mask(img)
        # Fully drawn on the key colour : an object ; no key colour at all (a ground, a wall of a room) : fully solid
        bits = stands(drawn) if any(p[:3] == KEY for p in img.convert("RGB").getdata()) else FULL_MASK
    _MASKS[(key, walkable)] = bits
    return bits


def tile_base(key):
    """The base of a tile (its key, or the name of an animated tile) : FLAT, or how many blocks lower its object
    stands (a roof : the bottom row of its building ; a tree top : its trunk)."""
    if isinstance(key, str):
        return ANIMATED_BASE.get(key, FLAT)
    kind = key[0]
    if kind == "stamp":
        name, c, r = key[1:]
        if name not in _STAMP_ROWS:
            _STAMP_ROWS[name] = stamp_image(name, STAMP_MAKERS[name]).height // T
        return _STAMP_ROWS[name] - 1 - r
    if kind == "tree":
        style, row, c = key[1:]
        dy = next(dy for dy, part_row, _ in TREE_SHAPES[style][1] if part_row == row)
        trunk = next(dy for dy, _, part in TREE_SHAPES[style][1] if part == "trunk")
        return trunk - dy
    if kind == "room furniture":
        if key[1] == "H":
            return 0
        char, rw, th, extra, c, r = key[1:]
        return th - 1 - r
    return 0 if kind in STANDING else FLAT


def stamp_image(name, make):
    """The image of a structure in the current palette (drawn once per palette)."""
    key = (name, tuple(map(tuple, g.PAL["path"])), tuple(map(tuple, g.PAL["grass"])))
    if key not in _STAMPS:
        # Painted (tools/render3d scenes/tiles_village.js) : stamp_<name>
        image = g.painted(f"stamp_{name}")
        _STAMPS[key] = image if image is not None else make()
    return _STAMPS[key]


def tree_part(style, row, col):
    """A tile of a tree (tilegen.tree_image), in the current palette."""
    key = (style, tuple(map(tuple, g.PAL["leaf"])), tuple(map(tuple, g.PAL["grass"])))
    if key not in _TREES:
        img = g.tree_image(style)
        _TREES[key] = {r: [img.crop((c * T, r * T, c * T + T, r * T + T)) for c in range(img.width // T)]
                       for r in range(img.height // T)}
    return _TREES[key][row][col]


# ---------------------------------------------------------------- the structures


ROOFS = ["roofr", "roofb", "roofg", "roofo"]
STAMP_MAKERS = stamp_makers()
