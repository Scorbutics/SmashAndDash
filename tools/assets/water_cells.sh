#!/usr/bin/env bash
# Resources/Chipsets/water.png : the water cells of every chipset (the region the game keeps for the water : Generation/Chipset
# InWaterRegion, the 6 first columns of the 4 first rows, the 3 first of the 4 next), the rest the colour key. A chunk with no water of
# its own gets them when a crossing floods it (WorldStreamer::ensureWater). Taken from the chipset of the tile room, written by the
# generator (build/bin/sad_tile_room : build it first), so they are the water the generator paints. About 2 s.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/water_cells
rm -rf "$work" && mkdir -p "$work"
build/bin/sad_tile_room "$(realpath "$work")" >/dev/null
python3 -I - "$work/Chipsets/chipset_w_tiles.png" Resources/Chipsets/water.png <<'PY'
import sys
from PIL import Image
T = 48
chipset = Image.open(sys.argv[1]).convert("RGB")
out = Image.new("RGB", (6 * T, 8 * T), (190, 151, 255))
for y in range(8):
    for x in range(6):
        if (x < 6 and y < 4) or (x < 3 and 4 <= y < 8):
            out.paste(chipset.crop((x * T, y * T, (x + 1) * T, (y + 1) * T)), (x * T, y * T))
out.save(sys.argv[2])
PY
echo "Resources/Chipsets/water.png"
