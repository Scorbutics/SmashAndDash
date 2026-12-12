// The inside of the giant tree (the masterpiece of the Racines, Data/Dungeons/arbre.ini) : the plain wood of the base's dungeon scene
// (tools/render3d/scenes/dungeon_tree.js), its sap ; and the envoy of the Racines (pnj931, Data/World/factions/racines.ini envoy_sprite).
// Rendered by tools/assets/dungeon3d.sh into this pack (Resources/Dungeon/arbre, Sprites/Charsets)
import { buildDungeon, WOOD_THEME } from "/scenes/dungeon_tree.js";

export function build(THREE, S, options = {}) {
	return buildDungeon(THREE, S, options, { ...WOOD_THEME, more: (d) => d.envoy("pnj931", "#4e8f1c") });
}
