#!/usr/bin/env bash
# The pictures of the title screen (StateTitle) in the look of the game, into Menu/title : the backdrop and the clouds
# (tools/render3d/scenes/title.js), the hero big (the view hero_big of scenes/hero.js). Needs npm install --prefix tools/render3d.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/title3d
rm -rf "$work"
node tools/render3d/render.mjs title --out "$work" >/dev/null
node tools/render3d/render.mjs hero --out "$work/hero" >/dev/null
mkdir -p Menu/title
cp "$work/backdrop.png" Menu/title/backdrop.png
cp "$work/clouds.png" Menu/title/clouds.png
cp "$work/hero/hero_big.png" Menu/title/hero.png
ls -l Menu/title
