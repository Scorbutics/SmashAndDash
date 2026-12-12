#!/usr/bin/env bash
# The wall of the dam as a cell (tools/render3d/scenes/dam.js "wall" : Resources/Etude/dam_wall.png : the Etude of this pack, drawn by WorldStreamer::stageEtude)
set -euo pipefail
cd "$(dirname "$0")/../../../.."
work=build/dam3d
rm -rf "$work"; mkdir -p "$work"
node tools/render3d/render.mjs ../pack/marees/scenes/dam --out "$work" >/dev/null
python3 -c "from PIL import Image; Image.open('$work/wall.png').convert('RGB').save('packs/marees/Resources/Etude/dam_wall.png')"
echo packs/marees/Resources/Etude/dam_wall.png
