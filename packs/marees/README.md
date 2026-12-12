# Les Marées

A land of the borders as a data pack: a sea land, its island off the coast of the Racines, the remains of an old culture of the tides.
It comes with the game: the base names it in `Data/Packs/base.ini` (`packs=`), laid first with `packs/racines`, under the packs chosen
(`SAD_PACKS`, `packs.txt`). `SAD_PACKS=-marees` plays without it: the land of the Marées is then drawn as the base's meadow, its villages
grown.

What it holds, all data and scripts (no C++):

- `Data/World/biomes.ini`: the biomes of the land (`meadow_marees`, `autumn_marees`, `desert_marees`: variants of the base's in the land
  `marees`, in their own look tinted from jade to teal, `tint=136 166`) and their structures (`[Structure tide_*]`), merged over the base's
  file.
- `Data/World/cities/marees.miniska`: the city of the tides, their capital, a stepped city (`bind:world.city`, the base's library
  `Data/World/cities/terraces.miniska`).
- `Data/World/villages/port.miniska`: their villages, old ports on the shore, a hamlet inland (`bind:world.village`).
- `Data/World/regions/remains.miniska`: their remains and the old roads between them (a hook of the regions).
- `Resources/Worldgen/looks/marees.*`: the painted tiles of the land, `tools/worldgen/look.sh packs/marees marees` from
  `tools/worldgen/looks/marees.json` (1.5 min).
- `Resources/Worldgen/structures/tide_*.png`: its structures, `tools/worldgen/city.sh packs/marees` from
  `tools/render3d/scenes/structures.js` (10 s), the pieces of the approved design `tools/render3d/scenes/proposal_marees.js`
  (`node tools/render3d/render.mjs ../pack/marees/scenes/proposal_marees --option brush=1`).

The land itself (its faction, its master, its masterpiece, its island and its moat: `Data/World/lands/marees.miniska`,
`Data/World/layout.miniska`) is still the base's.

Its land and its people: its land file (`Data/World/lands/marees.miniska`: its names, its master, its masterpiece and their texts; its place in the
base's `Data/World/layout.miniska`), its faction (`Data/World/factions/marees.ini`: its masterpiece, the abilities of its small dungeons, the
styles of their rooms, its key puzzles, its traps, its Croquis, the look of its masterpiece), the kind of its masterpiece
(`Data/Dungeons/grotte.ini`), its tiles (`Resources/Dungeon/grotte.png`, `tools/assets/dungeon3d.sh` from its scene `tools/render3d/scenes/dungeon_grotte.js`, with its envoy and its round boat) and its pictures outside
(`Menu/landmarks/grotte*.png`, its scene `landmark_grotte.js`). Played without it (`SAD_PACKS=-marees`): its land is not in the world.

Its pictures are made by the tools named above (`ASSETS.txt`).

Checks: `ctest -R "sad_biomes|sad_cities|sad_worldgen"`, `tools/biome-lab city 7`, `tools/biome-lab ports 7`,
`tools/biome-lab remains 7 31 31 33 33`; `SAD_PACKS=-marees tools/biome-lab draw 7` (the world without it).
