// The sunken forge (the masterpiece of the Forges, Data/Dungeons/forge.ini), in the base's dungeon scene (tools/render3d/scenes/dungeon_tree.js) :
// bricks, molten metal, a grate on the floor, anvils in the rooms ; and the envoy of the Forges (pnj932, Data/World/factions/forges.ini
// envoy_sprite). Rendered by tools/assets/dungeon3d.sh into this pack (Resources/Dungeon/forge, Sprites/Charsets)
import { buildDungeon } from "/scenes/dungeon_tree.js";

export function build(THREE, S, options = {}) {
	return buildDungeon(THREE, S, options, {
		colors: ["#6a5c58", "#8a3c2c", "#33262a", "bricks", "#a34a30"], water: ["#e0561e", "#f8b040"],
		knot: ({ THREE, S, knot }) => { for (let k = -2; k <= 2; k++) { const m = S.part(new THREE.PlaneGeometry(0.07, 0.6), "#3c302c", { flat: true }); m.rotation.x = -Math.PI / 2; m.position.set(k * 0.14, 0.01, 0); m.userData.noInk = true; knot.add(m); } },
		shroom: ({ shroom, box }) => { box(shroom, 0, 0.14, 0.06, 0.34, 0.28, 0.24, "#4a4650", 0.2); box(shroom, 0, 0.4, 0.06, 0.8, 0.24, 0.3, "#5a6470", 0.25); box(shroom, 0.2, 0.55, 0.08, 0.2, 0.08, 0.2, "#e88a30", 0.3, { flat: true }); },
		more: (d) => d.envoy("pnj932", "#c8542c"),
	});
}
