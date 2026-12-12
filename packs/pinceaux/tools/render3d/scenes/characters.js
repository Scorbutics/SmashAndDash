// The characters of the Pinceaux (they have no kind of dungeon of their own : their masterpiece is the base's workshop, atelier) : their
// envoy (pnj930, Data/World/factions/pinceaux.ini envoy_sprite), in the base's dungeon scene (tools/render3d/scenes/dungeon_tree.js).
// Rendered by tools/assets/dungeon3d.sh into this pack (Sprites/Charsets)
import { buildDungeon, WOOD_THEME } from "/scenes/dungeon_tree.js";

export function build(THREE, S, options = {}) {
	return buildDungeon(THREE, S, options, { ...WOOD_THEME, more: (d) => d.envoy("pnj930", "#8a5ab8") });
}
