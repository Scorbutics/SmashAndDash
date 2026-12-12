# Les Forges

A land of the borders as a data pack: a mountain folk of stone and fire on the flanks of a volcano. It comes with the game: the base
names it in `Data/Packs/base.ini` (`packs=`), so it is always laid first, under the packs chosen (`SAD_PACKS`, `packs.txt`).
`SAD_PACKS=-forges` plays without it: the land of the Forges is then drawn as the base's biomes, its villages grown.

What it holds, all data and scripts (no C++):

- `Data/World/biomes.ini`: the biomes of the land (`meadow_forges`, `autumn_forges`, `desert_forges`: variants of the base's in the land
  `forges`, in their own look, a land higher than the others: `lift=`; their villages `village=forge`) and
  their structures (`[Structure forge_*]`), merged over the base's file.
- `Data/World/cities/forges.miniska`: the city of the smiths, their capital: the base's stepped city (`Data/World/cities/terraces.miniska`)
  up five terraces to the Great Forge, lit by the torches of the roads (`City.lamp("forge_torch")`).
- `Data/World/villages/forge.miniska`: their villages, a plaza of pebbles with the smithy at its head, its open hearth and anvil, beacons,
  cobbled streets lit by the torches of the roads, outcrops of basalt and charcoal mounds around (`bind:world.village`; `tools/biome-lab
  village meadow_forges`, `tools/biome-lab ports 7 forges`: save1's, Hameau Basalte at `w_243_246 22 7`).
- `Data/World/regions/ruins_forges.miniska`: the ruins of the old smiths on the mountain, their fires gone out (a hook of the regions):
  a cold furnace, a gate of basalt, a great anvil and a crucible tipped over, a broken colonnade, rings of pillars, on plazas of old
  flagstones, the old roads between them; their structures `forge_ruin_*`.
- `Data/World/peaks/lava.ini`: their volcano, a kind of peak (the land's `PEAK = "lava"`; the base's SCRIPTING.md "The peaks"): no
  eternal snow, a ring of lava around its summit, the stream of its spring that floods an arc of it into a crust in spring, its crater; its
  textures `Resources/Peaks/lava/*.png` (`tools/assets/lava.py`), its colours. `Levels/peaks/lava.miniska`: the lava faced (told, a note:
  the word `note.lave` of `Data/Ui/lexicon.ini`), the view from the cairn of its summit (the colours of the fire), the home there of a
  chromis of the fire (`Data/Roster/lava.miniska` `HOME`; a pack with its own roster has its own, `packs/kanto`).
- `Data/World/regions/vents_forges.miniska`: the fumaroles around its crater (`Region.pit()`), `forge_vent`.
- `Data/World/cities/forge_town.miniska`: the other villages of the land, stepped towns (`town=forge_town` in `biomes.ini`).
- `Resources/Worldgen/looks/forges.*`: the painted tiles of the land (rust and ochre earth, cliffs of basalt in hexagonal columns: the
  look's `shapes.cliff` `columns`, mountain pines bent by the wind: `shapes.tree` `bent`; rust leaves, olive-bronze pines), `tools/worldgen/look.sh packs/forges forges`
  from `tools/worldgen/looks/forges.json` (1.7 min).
- `Resources/Worldgen/structures/forge_*.png`: its structures, `tools/worldgen/city.sh packs/forges` from
  `tools/render3d/scenes/structures.js` (10 s), the pieces of the approved design.
- `tools/render3d/scenes/proposal_forges.js`: the approved design (renders only: the map, a diorama, plates, the volcano;
  `node tools/render3d/render.mjs ../pack/forges/scenes/proposal_forges --option brush=1`).

The land itself (its faction, its master, its masterpiece: `Data/World/lands/forges.miniska`) is still the base's.

Its land and its people: its land file (`Data/World/lands/forges.miniska`: its names, its master, its masterpiece and their texts; its place in the
base's `Data/World/layout.miniska`), its faction (`Data/World/factions/forges.ini`: its masterpiece, the abilities of its small dungeons, the
styles of their rooms, its key puzzles, its traps, its Croquis, the look of its masterpiece), the kind of its masterpiece
(`Data/Dungeons/forge.ini`), its tiles (`Resources/Dungeon/forge.png`, `tools/assets/dungeon3d.sh` from its scene `tools/render3d/scenes/dungeon_forge.js`, with its envoy) and its pictures outside
(`Menu/landmarks/forge*.png`, its scene `landmark_forge.js`). Played without it (`SAD_PACKS=-forges`): its land is not in the world.

Its pictures are made by the tools named above (`ASSETS.txt`).

Checks: `ctest -R "sad_biomes|sad_cities|sad_worldgen|sad_peak_rings"`, `tools/route-lab ring 7 14` (save1's volcano), `tools/case volcano`, `tools/biome-lab city 7` (save1's city of the smiths: its gate at
`w_246_248 24 2`); `SAD_PACKS=-forges tools/biome-lab draw 7` (the world without it).
