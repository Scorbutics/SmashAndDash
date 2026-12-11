# Future steps

Work decided but not started. Each entry says what it is, what was decided and where to start.

## The Tomes: worlds as pages of the Carnet (decided 2026-12-11)

To start after the current work is finished. The design doc, kept up to date: https://claude.ai/artifact/QTK9FXiTXKvDfkmGiBc7mf ("Terres Blanches — Tomes design"). Its decisions are summed up here.

### Intent

When a world is finished, it becomes a page of the Carnet, and the player goes on in a new world made of other packs, endlessly, without losing the hero they built. Each world is a Tome: its own seed and its own 4 or 5 land and faction packs, picked in secret among those installed. Packs can be downloaded, and packs made by AI are welcome, because the game's own checks decide what is accepted.

The rule behind it: **scale the world up to the hero, never the hero down to the world.** The Steam release of Cube World reset the player's power in each region and locked its gear to the region that gave it; players felt their progress was erased. What pushes exploration goes on the cheap, abundant layer (catches, pigments, skills, a world's gifts), never on the invested one (the partner chromis). This is the same idea as the weapon durability of Breath of the Wild.

### The three layers

**What crosses the page is copied into the save. What stays behind belongs to the world, and lasts as long as its packs.**

| Layer | What is in it | At the page crossing |
| --- | --- | --- |
| Hero, copied into the save | The bonded chromis and their species, the skills they learned, the tools and abilities, the Carnet and its pages, the bag | Travels forever, whatever packs are installed later |
| Hero, restored by exploring | The colours of a chromis that crosses | Arrives faded, painted back with the pigments of the new world |
| World, frozen with its packs | The faction blessings and allegiances, the progress in the lands (Croquis, masterpieces, envoys), the route and its locks, the carnet de route, the chromis left in its PC | Asleep in its page, awake again when the page is visited |

### A world

- **The hidden pick:** the seed picks N land and faction packs, favouring those not played recently. The player is never told which; the Carnet learns about a land when the player first meets it.
- **"Installed" is not "in this world":** today a pack is both its content (species, skills, sprites, words) and its place in the world (lands, spawns, dungeons). The Tomes split the two. Any installed pack's content can be loaded for the chromis that need it, but only the picked packs place lands and spawn wild chromis.
- **The baseline comes from the team:** the zone curve keeps its shape, but its zero becomes the median level of the bonded chromis when they enter the world. A new catch is at the zone's level; below the team's median it gains extra experience until it catches up.
- **Packs written in relative terms:** a pack never names an absolute level or a fixed species. A guardian is "the zone + 7"; species are named through its `Roles`. Any pack then fits any Tome.

### The page crossing

- **Luggage:** only the bonded chromis cross: 3 at first, one more slot every few Tomes. The player chooses them. The others stay in that world's PC, never deleted. A hard limit ("a chromis follows you for 3 worlds") was considered and dropped: it is the Cube World mistake again, only later.
- **Repainting:** a chromis that crosses arrives as a sketch, with weaker stats or a duller skill, but never below the new world's baseline. The new world's pigments paint it back: the dye shrubs, the camps, the lands' colours. Each pack brings its own pigments. Tuned to take an hour or two, not a whole world.
- **Graduation (later, optional):** after several worlds, a chromis can stay in a page as its guardian. In exchange it leaves a permanent seal: a bonus for the team, or its signature skill passed on.

### Faction blessings

A chromis swears allegiance to one faction of the world and receives the blessing of its Ancients. The deal is stated from the start: the blessing is the world's gift, left behind at the crossing.

- One faction per chromis, earned in that faction's land.
- In battle: a once-per-battle signature move (like a Z-move tuned to the faction), charged from the clashes or the ink. Its power is relative to the zone.
- Outside battle: a field gift (walk on the land's water, open its seals, call its wind). The route lab treats it as a key of this world only; no later world ever needs it.
- At the crossing, the seal fades to a faint ink mark on the chromis, recorded in the page. Visiting the page wakes the blessing again.

### Forms and skills from the packs

- Regional forms: a well-travelled chromis can take a new form in a land of the right type or biome. A pack declares the forms it offers to other packs' species.
- Each pack brings skills, taught in its villages. A learned skill is copied into the save at once.
- A world's route asks for types and abilities its own packs bring, so a strong team still has reasons to catch.

### Past level 100

The level cap stays at 100; past it, each Tome is harder through:
- more grades (alphas, packs, champions, bosses with more phases)
- a sharper battle AI (a parameter of the `Data/Battle` scripts)
- locks that combine more requirements
- more packs per world (4, then 5, then 6)

A chromis at the cap grows sideways: more skills known, new forms, the marks of the worlds it has crossed.

### Copied into the save

| What | Copied as | Note |
| --- | --- | --- |
| The skill | `<save>/Skills/<pack>:<key>.ini` | The pack in the key: two packs never collide |
| Its picture | `Sprites/Fight/<id>.png` beside it | The `id` is shared by every pack: the save gives the copy its own |
| Its words | Name and description in each language | From the lexicons when it is learned |
| Its type | The pack's row of the type chart, if the type is a pack's | Kept, not mapped to `plain` |
| The species of a bonded chromis | Stats, learnset, forms, charset, cry, Carnet pictures | A few hundred KB each |

- A pack's skill uses only effects the base engine already runs; `tests/packs_check.py` enforces it.
- The save's copy wins over a newer version of the pack (the frozen past).
- `SaveAway` still sets aside the chromis that were never bonded and whose pack is gone.
- The cost: a save, and its web export zip, carry pieces of their packs.

### Downloaded and generated packs

- A pack is accepted only if it passes `packs_check`, the route lab, `sad_roles`, the roster-distance rule and balance runs with `tools/odds`.
- A registry: a hash and a signature per pack, a version of the pack format, and on the web, storage in IndexedDB.
- The public registry never hosts another's intellectual property.

### Already built that this reuses

The packs as layers (`ska::Assets::layer`, `pack.ini`, `requires=`), the frozen past (`GeneratorVersion` per chunk, `[World] packs`), a removed pack's land becoming walkable Blank (stage 4d), `SaveAway`/`SaveRenames`, the zone curve and the grades, the route lab, the Carnet, the dye shrubs and the camps.

### Order

1. Split "installed" from "in this world"; the hidden pick from the seed.
2. The Tome loop: a finished world writes its page, the bonded chromis cross, the baseline is set from them.
3. Copies into the save: learned skills, bonded species.
4. Repainting with the new world's pigments.
5. Faction blessings and allegiance, with their keys in the route lab.
6. Difficulty past level 100, regional forms.
7. Pages as portals.
8. Downloads and the registry.

### Open questions

- The palette's dabs: kept, reset, or partly kept at the crossing?
- What finishes a world: its masterpieces, the ending of the Beyond, or the player's choice?
- How many bond slots, and how fast do they grow?
- How weak is the sketch of a crossing chromis, and how many pigments paint it back?
- The bag: does everything cross, or do the late items stay with their world?
- Graduation: built or left out?
