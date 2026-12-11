#!/usr/bin/env bash
# The structures of the cities (Data/World/biomes.ini [City <name>], their [Structure <name>]) : the scene of their buildings
# (tools/render3d/scenes/tiles_city.js, the pieces of the approved design scenes/proposal_marees.js) rendered with the brush, each view
# structure_<name> into Resources/Worldgen/structures/<name>.png (RGB on the colour key 190 151 255, 48 px a block).
#   tools/worldgen/city.sh        (needs npm install --prefix tools/render3d ; about 10 s)
set -euo pipefail
cd "$(dirname "$0")/../.."
out=build/tmp/city
rm -rf "$out"
mkdir -p "$out"
node tools/render3d/render.mjs tiles_city --option brush=1 --out "$out"
python3 - "$out" Resources/Worldgen/structures <<'PY'
import glob, os, sys
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
os.makedirs(dst, exist_ok=True)
for f in sorted(glob.glob(os.path.join(src, "structure_*.png"))):
	name = os.path.basename(f)[len("structure_"):]
	Image.open(f).convert("RGB").save(os.path.join(dst, name))
	print(name)
PY
