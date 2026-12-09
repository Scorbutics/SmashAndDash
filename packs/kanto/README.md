# The Kanto pack

The game as it is today, laid over the public base: its 151 species, their pictures, cries and Carnet pages, the moves
and the items under their names, the balls thrown, the words of the games it follows. It is private, for the author's
own use, and it never goes into the public base or onto its pages.

The base is checked by `tests/clean_base.py` (`ctest -R sad_clean`): each binary file has its provenance in
`ASSETS.txt`, and no text holds a word of `clean/names.txt` or a species name. Those words are kept only as hashes,
in `tests/clean/denied.txt`, which `clean_base.py --denied packs/kanto/clean/names.txt` writes.

## The baseline: the game the pack must give back, exactly

Commit `32744bdf223b18fcf140dafbdc06a6126c44d79c` (origin/master on 2026-12-08, local tag `kanto-baseline`).
With the pack, the base must be indistinguishable from it to the player:

- the data the game reads (species, skills, items, types, spawns, roles) the same once parsed: the pack's lab
  (to come, with the overlay of the packs);
- the interface the same, pixel for pixel: `tools/ui-shots` at the baseline and with the pack, then
  `tools/ui-shots --compare` (0 pixels that differ);
- the same dice: seeded battle replays (`--seed 7 --fixed-step`, with a capture, the summon and the recall),
  their `Battle t=` traces identical;
  `packs/kanto/tools/replay.sh <baseline worktree>` (5 battles, 2 min; identical on 2026-12-09, with the base's chromis);
- the same world: the worldgen goldens unchanged with the pack (the spawns are in them);
- the same saves: those of the baseline (`tests/saves`) load and play with the pack.

What may differ: the logs and the documents (for example `Wild pokemon` becoming `Wild chromis`).
To make the baseline's side again: `git worktree add <dir> 32744bdf`, build there, run the same tools.

## Its tools

- `tools/render3d/scenes/monsters/<id>.js`: the 3D scenes of its species (`common.js`: the base's `scenes/sheet.js`), rendered
  by the base's `tools/assets/charsets3d.sh <id>` into the pack (`Sprites/Charsets`, `Menu/carnet`); `render.mjs` serves
  them at `/pack/kanto/`.
- `tools/render3d/scenes/roof_master.js`: the master of the roof, its storm bird; `tools/assets/tower3d.sh` makes its
  `Menu/roof_master.png` and `roof_shadow.png` with the base's.
- `tools/species/import_pokeapi.py`: its species, moves and spawns from a PokeAPI dataset kept out of the repository,
  written in the pack over the base's skills (`--check`: the step `species` of `tools/check`).
