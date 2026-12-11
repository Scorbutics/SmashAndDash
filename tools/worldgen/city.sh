#!/usr/bin/env bash
# The structures of the cities and the villages ([Structure <name>] of Data/World/biomes.ini) : a scene of their buildings rendered with
# the brush, each view structure_<name> into Resources/Worldgen/structures/<name>.png (RGB on the colour key 190 151 255, 48 px a block).
#   tools/worldgen/city.sh                the base's : tools/render3d/scenes/tiles_city.js (the pieces of scenes/proposal_marees.js)
#   tools/worldgen/city.sh <pack>         a pack's : <pack>/tools/render3d/scenes/structures.js into <pack>/Resources/Worldgen/structures
#                                         (a pack of packs/ : the render tool reads its scenes there ; ex : packs/racines)
# (needs npm install --prefix tools/render3d ; about 10 s)
set -euo pipefail
cd "$(dirname "$0")/../.."
scene=tiles_city
dst=Resources/Worldgen/structures
if [ $# -ge 1 ]; then
	pack="${1%/}"
	[ -f "$pack/tools/render3d/scenes/structures.js" ] || { echo "city.sh : no $pack/tools/render3d/scenes/structures.js" >&2; exit 1; }
	[ "$(cd "$(dirname "$pack")" && pwd)" = "$PWD/packs" ] || { echo "city.sh : $pack is not a folder of packs/" >&2; exit 1; }
	scene="../pack/$(basename "$pack")/scenes/structures"
	dst="$pack/Resources/Worldgen/structures"
fi
out=build/tmp/city
rm -rf "$out"
mkdir -p "$out"
node tools/render3d/render.mjs "$scene" --option brush=1 --out "$out"
python3 - "$out" "$dst" <<'PY'
import glob, os, sys
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
os.makedirs(dst, exist_ok=True)
for f in sorted(glob.glob(os.path.join(src, "structure_*.png"))):
	name = os.path.basename(f)[len("structure_"):]
	Image.open(f).convert("RGB").save(os.path.join(dst, name))
	print(name)
PY
