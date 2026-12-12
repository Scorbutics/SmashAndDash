# Les Pinceaux

A land of the borders as a data pack: the painters, whose workshop has lost its colours. It comes with the game: the base names it in
`Data/Packs/base.ini` (`packs=`), so it is always laid first, under the packs chosen (`SAD_PACKS`, `packs.txt`). `SAD_PACKS=-pinceaux`
plays without it: its land is not in the world, the valley's neighbours close the ring.

What it holds, all data and scripts (no C++):

- `Data/World/lands/pinceaux.miniska`: its land (its names, its master, its masterpiece and their texts, its season, its place in the ring,
  the base faction it borrows from: `LIKE = 0`, its own).
- `Data/World/moats/miasm.ini`: the miasm around the land (its `EDGE = "moat miasm"`): a kind of moat drawn as bare paper, torn as a hole,
  its three fords each opened by its own season (autumn from the valley, winter and spring from its neighbours; the base's SCRIPTING.md
  "The lands as files"). `tools/ford-walk --save miasm7 --seed 7` walks them in a new game. Worlds written before keep the paper edge.
- `Levels/miasm.miniska`, `Data/World/regions/miasm_heart.miniska`, `Data/World/again.txt`: the heart of the miasm, a restless colour
  past the ford from the valley (placed by the hook of the regions, `Region.fords`; again at each load of its chunk). Beaten (a boss),
  the miasm holds its breath for good: `douves_pinceaux`, every ford open in every season. `tools/case miasm`.
- `Data/World/biomes.ini`: the biomes of their land (`meadow_pinceaux`, `autumn_pinceaux`, `desert_pinceaux`: drawn in their own lilac look,
  `tiles=pinceaux`, `Resources/Worldgen/looks/pinceaux.png`, rendered by `tools/worldgen/look.sh packs/pinceaux pinceaux` from
  `tools/worldgen/looks/pinceaux.json`: violet grass and leaves, ink water, lilac stone), their villages of painters' houses
  (`Data/World/villages/atelier.miniska`: a square of slabs, a pond of ink in a ring of mosaic, cobbled lanes, floating lanterns;
  `tools/biome-lab village meadow_pinceaux`, `tools/biome-lab ports 7 pinceaux`), their structures `pinceaux_*` (`Resources/Worldgen/structures`, rendered by
  `tools/worldgen/city.sh packs/pinceaux` from `tools/render3d/scenes/structures.js`, the kit of the design `proposal_pinceaux.js`).
- `Data/World/regions/haunted.miniska`: La Demeure hantée, the house of a painter gone, half a sketch (`pinceaux_demeure`), deep in from
  their ford 1 (a hook's haunted house, its need `haunt`: the base's SCRIPTING.md "The hooks of the regions"): its three rooms of ghosts
  climbed up and back, in its own tiles (`Resources/Dungeon/demeure`: violet planks, plaster between timbers, canvases left leaning;
  `tools/assets/dungeon3d.sh --kind packs/pinceaux demeure` from `tools/render3d/scenes/dungeon_demeure.js`), the last one cleared the
  Carnet mark `demeure_pinceaux` and the autumn taught. Its rooms are those of the haunted
  cave, the Etude of the Pinceaux and the Forges in the worlds written before the miasm. `tools/case demeure`.
- `Data/World/regions/ruins_pinceaux.miniska`: their ruins, what the painters before left on the grass of the land (`pinceaux_ruin_*`:
  an atelier fallen in, a fresco wall faded to the paper, broken easels, a gold frame fallen back, lanterns gone out), each on a plaza of
  mosaic, old ways of mosaic between some (stamps of a hook's ruins, as the Racines'). `tools/biome-lab remains 7 33 30 33 30` (where, a
  picture).
- `Data/World/cities/pinceaux.miniska`: their capital, the city of the spiral (four terraces round a hill, one street a full turn on
  each, the Grand Atelier on the top). `tools/biome-lab city 7` (its plan, `build/tmp/city_pinceaux.png`).
- `Data/World/factions/pinceaux.ini`: its faction (number 0: its masterpiece, the kind `atelier` of the base, the abilities of its small
  dungeons, the styles of their rooms, its key puzzles, its traps, its Croquis, the look of its workshop, its envoys, its master's fight).
- `Data/Ui/theme.ini`: the colour of its banner (`faction.pinceaux`), merged over the base's.
- `Data/Items/53.ini`, `54.ini`: the kite and the pendulum, the tools of its small dungeons, told as theirs.
- `Sprites/Charsets/pnj930.png`: its envoy, `tools/assets/dungeon3d.sh` from its scene `tools/render3d/scenes/characters.js` (the base's
  `dungeon_tree.js`, its envoy added).

The kind of its masterpiece, the workshop (`Data/Dungeons/atelier.ini`, `Resources/Dungeon/atelier.png`, `Menu/landmarks/atelier*.png`),
stays the base's: the first Croquis of the valley is drawn in it.

Its pictures are made by the tools named above (`ASSETS.txt`).

Checks: `ctest -R "sad_lands|sad_factions_fake|sad_packs|sad_borders"`, `tools/ford-walk --save miasm7 --seed 7`, `tools/case miasm`, `tools/case demeure`, `tools/biome-lab city 7`, `tools/biome-lab village meadow_pinceaux`, `tools/case envoy`, `tools/route-lab test 1 8`; `SAD_PACKS=-pinceaux
tools/border-lab draw 7` (the world without it).
