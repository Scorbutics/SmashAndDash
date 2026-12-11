# Les Forges

A land of the borders as a data pack: a mountain folk of stone and fire on the flanks of a volcano. It comes with the game: the base
names it in `Data/Packs/base.ini` (`packs=`), so it is always laid first, under the packs chosen (`SAD_PACKS`, `packs.txt`).
`SAD_PACKS=-forges` plays without it: the land of the Forges is then drawn as the base's biomes, its villages grown.

What it holds, all data and scripts (no C++):

- `Data/World/biomes.ini`: the biomes of the land (`meadow_forges`, `autumn_forges`, `desert_forges`: variants of the base's in the land
  `forges`, in their own look, a land higher than the others: `lift=`; their villages the base's grown ones with their buildings) and
  their structures (`[Structure forge_*]`), merged over the base's file.
- `Data/World/cities/forges.miniska`: the city of the smiths, their capital: the base's stepped city (`Data/World/cities/terraces.miniska`)
  up five terraces to the Great Forge, lit by the torches of the roads (`City.lamp("forge_torch")`).
- `Data/World/regions/ruins_forges.miniska`: the ruins of the old smiths on the mountain, their fires gone out (a hook of the regions):
  a cold furnace, a gate of basalt, a great anvil and a crucible tipped over, a broken colonnade, rings of pillars, on plazas of old
  flagstones, the old roads between them; their structures `forge_ruin_*`.
- `Resources/Worldgen/looks/forges.*`: the painted tiles of the land (rust and ochre earth, cliffs of basalt in hexagonal columns: the
  look's `shapes.cliff` `columns`, mountain pines bent by the wind: `shapes.tree` `bent`; rust leaves, olive-bronze pines), `tools/worldgen/look.sh packs/forges forges`
  from `tools/worldgen/looks/forges.json` (1.7 min).
- `Resources/Worldgen/structures/forge_*.png`: its structures, `tools/worldgen/city.sh packs/forges` from
  `tools/render3d/scenes/structures.js` (10 s), the pieces of the approved design.
- `tools/render3d/scenes/proposal_forges.js`: the approved design (renders only: the map, a diorama, plates, the volcano;
  `node tools/render3d/render.mjs ../pack/forges/scenes/proposal_forges --option brush=1`).

The land itself (its faction, its master, its masterpiece: `Data/World/lands/forges.miniska`) is still the base's.

Its pictures are made by the tools named above (`ASSETS.txt`).

Checks: `ctest -R "sad_biomes|sad_cities|sad_worldgen"`, `tools/biome-lab city 7` (save1's city of the smiths: its gate at
`w_246_248 24 2`); `SAD_PACKS=-forges tools/biome-lab draw 7` (the world without it).
