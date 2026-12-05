# Removing the Python world generator

Plan, 2026-12-05. Step 1 done (the files C++ first wrote were byte for byte Python's ; the Python golden scripts and
the `goldens` step of `tools/check` removed with it). Step 2 done. Step 3 done (`Data/World/spawns.txt`). `infinite.py` deleted ahead of step 6
(its pictures of a world, `map` and `preview`, are gone with it). The rest waits : step 4 and 5 are the long part.

## Goal

The world is built by one generator, the C++ one. Python keeps drawing the tiles.

## What exists today

| File (`tools/worldgen`) | Role | Fate |
|---|---|---|
| `worldgen.py` (2300 lines) | builds worlds **and** draws tiles | split : the drawing stays |
| `infinite.py` (1300 lines) | the infinite world | deleted |
| `golden.py`, `golden_infinite.py`, `goldens` | make `tests/worldgen/*.txt` from Python | replaced by C++ |
| `atlas.py`, `shapes.py` | make what the C++ reads (`Resources/Worldgen`) | stay |
| `rooms.py` | room templates, furniture drawings | stays ; check what only the world building uses |
| `tileroom.py` | the map `w_tiles` : lays out a world in Python | its writer to be redone |
| `data/spawns.txt` | the wild Pokemon ; **copied by hand** in `Generation/Files.cpp` (`SpawnsOf`, `OceanSpawns`) | one source |

`atlas.py` and `shapes.py` need from `worldgen.py` only drawing and tile facts : `painted_ground`, `water_overlay`,
`smooth_intrusion`, `tile_mask`, `tile_base`, `tile_flags`, `draw_key`, `crop`, `mask`, `PRIORITY`, `BIOMES`, `ANIMATED`,
`TREE_SHAPES`, `STAMP_MAKERS`, `FLOWERBED_COLOURS`. `tileroom.py` also uses `World`, `Tiles`, `Chipset`, `correspondance`.

## Steps

Each step is a commit that passes `tools/check` on its own.

1. **Goldens written by C++.** A `--write` mode of `sad_worldgen_test` writes `golden.txt` and `infinite.txt`. The proof of
   the cut over : the first files it writes are **byte for byte** the ones Python made. From then on they are regression
   snapshots : a change of the generator rewrites them, and the diff says which stages moved.
2. **The two checks only Python has**, as C++ tests : a region built alone equals the same blocks built inside a bigger
   window (`infinite.py check`) ; a region built with two margins writes the same files (`infinite.py tiles`). A search of
   `InfiniteTest.cpp` for window, margin, independent and alone found no such test.
3. **One spawn table.** The C++ reads `spawns.txt` (moved to `Data/`, packed with the web page and sent to the world worker,
   `chunks::WorkerSetup`). `SpawnsOf` and `OceanSpawns` go.
4. **The drawing alone in Python.** `worldgen.py` split : a module of tiles (`tiles.py` : the list above and what it calls)
   that `atlas.py`, `shapes.py` and `rooms.py` import. Proof : `atlas.py` and `shapes.py` write the same files as before.
5. **The tile room without the Python world.** A small C++ tool writes `w_tiles` (as the other labs, `tests/worldgen`),
   with the same exhibits and the same wall report ; `tools/doctor` uses it.
6. **Delete** the world building of `worldgen.py`, `infinite.py`, `golden*.py`, `goldens` ; the `goldens` step of
   `tools/check` goes (up to 7 min when all its parts are made again) ; `CLAUDE.md`, `SCRIPTING.md`, `AGENTS.md` updated.

## What is lost

- A second implementation to compare against : a bug introduced in C++ is seen as "the snapshot changed", not as "it is
  wrong". The labs that prove properties (borders, route, dungeons) are what remains to say a world is right.
- `infinite.py map` and `preview` (pictures of a world without the game). `tools/border-lab draw` covers the start of a
  world ; check that it is enough before step 6, else add a picture to a lab.
- `Data/Worlds/seed7` written by Python for a look at the files.

## Order and risk

Steps 1 to 3 are safe and useful alone. Step 4 is the long one (the drawing and the world building share helpers) and its
proof is exact. Stop after step 3 if step 4 turns out costly : the Python world building would then be dead code only, no
longer something to keep in step.

## Not traced yet

- Every function `rooms.py` and `tilegen.py` take from `worldgen.py` indirectly.
- (Checked : `tools/cases` and `tools/spots.py` neither import `worldgen.py` nor read `Data/Worlds`.)
