#!/usr/bin/env bash
# The light of the floors of the tower (Menu/tower_floor_<k>.png, tower_glow_<k>.png : tower_floor.js, twelve designs), its foot outside (Menu/landmarks/fleche.png, its plaza fleche_ground.png :
# tower_gate.js), the crown of the tower of the storms (tools/render3d/scenes/tower_roof.js) : Menu/roof_back.png (its shaft fades into the mist), Menu/roof_front.png ;
# its master (roof_master.js : Menu/roof_master.png, roof_shadow.png ; a pack's own : packs/<pack>/tools/render3d/scenes/roof_master.js, into packs/<pack>/Menu)
set -euo pipefail
cd "$(dirname "$0")/../.."
work=build/tower3d
mkdir -p "$work"
for k in 0 1 2 3 4 5 6 7 8 9 10 11; do node tools/render3d/render.mjs tower_floor --option design=$k --out "$work" >/dev/null; done
for scene in tower_roof tower_gate roof_master; do node tools/render3d/render.mjs $scene --out "$work" >/dev/null; done
masters="$work Menu"
for scene in packs/*/tools/render3d/scenes/roof_master.js; do
    [ -e "$scene" ] || continue
    pack=$(echo "$scene" | cut -d/ -f2)
    mkdir -p "$work/pack_$pack"
    node tools/render3d/render.mjs "../pack/$pack/scenes/roof_master" --out "$work/pack_$pack" >/dev/null
    masters="$masters $work/pack_$pack packs/$pack/Menu"
done
python3 - "$work" $masters <<'PY'
import sys
from PIL import Image
back = Image.open(f"{sys.argv[1]}/roof_back.png").convert("RGBA")
p = back.load()
H = back.height
for y in range(H):
    # From the parapet down : the mist (its colour, then nothing)
    k = max(0.0, min(1.0, (y - 640) / (H - 700)))
    for x in range(back.width):
        r, g, b, a = p[x, y]
        if a and k:
            m = min(1.0, k * 1.1)
            p[x, y] = (int(r + (150 - r) * m * 0.8), int(g + (162 - g) * m * 0.8), int(b + (190 - b) * m * 0.8), int(a * (1 - k ** 1.6)))
back.save("Menu/roof_back.png")
from PIL import ImageFilter
for k in range(12):
    glow = Image.open(f"{sys.argv[1]}/floor{k}_glow.png").convert("RGBA")
    halo = glow.filter(ImageFilter.GaussianBlur(7))
    halo.putalpha(halo.getchannel("A").point(lambda a: min(255, int(a * 1.5))))
    halo.alpha_composite(glow)
    halo.save(f"Menu/tower_glow_{k}.png")
    Image.open(f"{sys.argv[1]}/floor{k}_floor.png").convert("RGB").save(f"Menu/tower_floor_{k}.png")
Image.open(f"{sys.argv[1]}/gate_tower.png").save("Menu/landmarks/fleche.png")
Image.open(f"{sys.argv[1]}/gate_ground.png").save("Menu/landmarks/fleche_ground.png")
Image.open(f"{sys.argv[1]}/roof_front.png").convert("RGBA").save("Menu/roof_front.png")
# The master of the roof, its shadow (soft) : the base's, then each pack's (its renders, where they go)
for src, dest in zip(sys.argv[2::2], sys.argv[3::2]):
    master = Image.new("RGBA", (3 * 480, 480))
    shadow = Image.new("RGBA", (3 * 256, 256))
    for k in range(3):
        master.paste(Image.open(f"{src}/front_{k}.png").convert("RGBA"), (k * 480, 0))
        above = Image.open(f"{src}/above_{k}.png").convert("RGBA").resize((256, 256)).getchannel("A").filter(ImageFilter.GaussianBlur(3))
        dark = Image.new("RGBA", (256, 256), (16, 18, 40, 0)); dark.putalpha(above)
        shadow.paste(dark, (k * 256, 0))
    master.save(f"{dest}/roof_master.png")
    shadow.save(f"{dest}/roof_shadow.png")
# (Light to download : 256 colours)
import glob
for f in glob.glob("Menu/tower_floor_*.png"):
    Image.open(f).convert("RGB").quantize(255, dither=Image.Dither.NONE).save(f, optimize=True)
for f in glob.glob("Menu/tower_glow_*.png") + ["Menu/landmarks/fleche.png", "Menu/landmarks/fleche_ground.png"]:
    Image.open(f).convert("RGBA").quantize(256, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE).save(f, optimize=True)
PY
# (The sparks of the channels ; Menu/tower_spark.png : a round light, drawn once)
node tools/render3d/paths.mjs > Menu/tower_paths.txt
