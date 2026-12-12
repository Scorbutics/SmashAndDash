# Les Racines

A land of the borders as a data pack: a jungle over the ruins of an old culture. It comes with the game: the base names it in
`Data/Packs/base.ini` (`packs=`), so it is always laid first, under the packs chosen (`SAD_PACKS`, `packs.txt`). `SAD_PACKS=-racines`
plays without it: the land of the Racines is then drawn as the base's meadow, its villages grown.

What it holds, all data and scripts (no C++):

- `Data/World/biomes.ini`: the biomes of the land (`meadow_racines`, `autumn_racines`, `desert_racines`: variants of the base's in the land
  `racines`, in their own look) and their structures (`[Structure root_*]`), merged over the base's file.
- `Data/World/cities/racines.miniska`: the city of the roots, their capital (`bind:world.city`).
- `Data/World/villages/clearing.miniska`: their villages, clearings in the jungle (`bind:world.village`).
- `Data/World/regions/ruins_racines.miniska`: the ruins of the old culture in the jungle (a hook of the regions).
- `Resources/Worldgen/looks/racines.*`: the painted tiles of the land, `tools/worldgen/look.sh packs/racines racines` from
  `tools/worldgen/looks/racines.json` (1.5 min).
- `Resources/Worldgen/structures/root_*.png`: its structures, `tools/worldgen/city.sh packs/racines` from
  `tools/render3d/scenes/structures.js` (10 s), the pieces of the approved design `tools/render3d/scenes/proposal_racines.js`
  (`node tools/render3d/render.mjs ../pack/racines/scenes/proposal_racines --option brush=1`).
- `tools/render3d/scenes/proposal_jungle.js`: the proposal of a jungle tileset (renders only).

The land itself (its faction, its master, its masterpiece: `Data/World/lands/racines.miniska`) is still the base's.

Its land and its people: its land file (`Data/World/lands/racines.miniska`: its names, its master, its masterpiece and their texts; its place in the
base's `Data/World/layout.miniska`), its faction (`Data/World/factions/racines.ini`: its masterpiece, the abilities of its small dungeons, the
styles of their rooms, its key puzzles, its traps, its Croquis, the look of its masterpiece), the kind of its masterpiece
(`Data/Dungeons/arbre.ini`), its tiles (`Resources/Dungeon/arbre.png`, `tools/assets/dungeon3d.sh` from its scene `tools/render3d/scenes/dungeon_arbre.js`, with its envoy) and its pictures outside
(`Menu/landmarks/arbre*.png`, its scene `landmark_arbre.js`). Played without it (`SAD_PACKS=-racines`): its land is not in the world.

Its pictures are made by the tools named above (`ASSETS.txt`).

Checks: `ctest -R "sad_biomes|sad_cities|sad_worldgen"`, `tools/biome-lab city 7`, `tools/biome-lab village meadow_racines 4`,
`tools/biome-lab remains 7 31 31 33 33`; `SAD_PACKS=-racines tools/biome-lab draw 7` (the world without it).
