#!/usr/bin/env bash
# The look of a biome of a pack : its own painted tiles (a biome of Data/World/biomes.ini with tiles=<name>). Its colours are
# <pack>/tools/worldgen/looks/<name>.json : {"like": "<the drawn biome it is>", the keys of TONES (tools/render3d/scenes/tones.js) it
# changes, "ground": {...}, "bloom": [3 colours of its flowers]}. The scenes of the tiles that change with the biome (tiles.js,
# tiles_cliffs.js, tiles_objects.js) rendered in them with the brush, packed into <pack>/Resources/Worldgen/looks/<name>.png and .txt
# (tools/worldgen/atlas.py --look) : the generator draws the other tiles (the villages, the rooms) as "like".
#   tools/worldgen/look.sh tests/packs/sample heath      (needs npm install --prefix tools/render3d ; a few minutes)
set -euo pipefail
cd "$(dirname "$0")/../.."
if [ $# -ne 2 ]; then
	echo "usage : tools/worldgen/look.sh <pack folder> <look name>" >&2
	exit 2
fi
pack="${1%/}"
name="$2"
tones="$pack/tools/worldgen/looks/$name.json"
[ -f "$tones" ] || { echo "look.sh : no $tones" >&2; exit 1; }
like=$(python3 -c 'import json, sys; print(json.load(open(sys.argv[1])).get("like", "meadow"))' "$tones")
json=$(python3 -c 'import json, sys; print(json.dumps(json.load(open(sys.argv[1])), separators=(",", ":")))' "$tones")
out="build/looks/$(basename "$pack")/$name"
rm -rf "$out"
mkdir -p "$out"
for scene in tiles tiles_cliffs tiles_objects; do
	node tools/render3d/render.mjs "$scene" --option "biome=$like" --option "tones=$json" --option brush=1 --out "$out"
done
python3 tools/worldgen/atlas.py --look "$name" "$like" "$out" "$pack/Resources/Worldgen/looks"
