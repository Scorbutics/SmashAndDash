// The cave of the tides (the masterpiece of the Marees, Data/Dungeons/grotte.ini), in the base's dungeon scene (tools/render3d/scenes/dungeon_tree.js) :
// wet cobbles, the tide, puddles, corals in the rooms ; the envoy of the Marees (pnj933, Data/World/factions/marees.ini envoy_sprite) and
// their round boat (boat0 : whole, boat1 : its front half ; tools/assets/dungeon3d.sh puts the hero in it : Sprites/Charsets/1001.png,
// boat_sprite). Rendered by tools/assets/dungeon3d.sh into this pack (Resources/Dungeon/grotte, Sprites/Charsets)
import { buildDungeon } from "/scenes/dungeon_tree.js";

export function build(THREE, S, options = {}) {
	return buildDungeon(THREE, S, options, {
		colors: ["#8fb0b8", "#4a7a96", "#24405a", "cobbles", "#5c8ea6"], water: ["#2f7fc0", "#8fd0ec"],
		knot: ({ disc }) => { disc(-0.06, 0.02, 0.26, "#6aa4c0"); disc(0.17, -0.04, 0.17, "#6aa4c0"); disc(-0.12, -0.04, 0.07, "#b4dcea", 0.02); },
		shroom: ({ shroom, box }) => { for (let k = 0; k < 6; k++) { const b = box(shroom, (k % 3 - 1) * 0.16, 0.26 + (k % 2) * 0.1, 0.05 + Math.floor(k / 3) * 0.1, 0.12, 0.56, 0.12, k % 2 ? "#e87a8a" : "#f0a0a0", 0.45); b.rotation.z = (k % 3 - 1) * -0.45 + (k > 2 ? 0.2 : -0.1); } },
		more: ({ envoy, group, box, ball }) => {
			envoy("pnj933", "#3a78b8");
			for (const front of [0, 1]) {
				const boat = group(`boat${front}`);
				if (!front) { ball(boat, 0, 0.3, 0, 0.6, 0.34, 0.44, "#6e4a30"); ball(boat, 0, 0.5, 0, 0.5, 0.1, 0.34, "#3a281c", { flat: true }); }
				else { for (let k = 0; k <= 12; k++) { const a = Math.PI * k / 12; box(boat, Math.cos(a) * 0.54, 0.34, Math.sin(a) * 0.36, 0.2, 0.36, 0.14, k % 2 ? "#8a5c38" : "#a06c42", 0.35); } for (let k = 0; k <= 12; k++) { const a = Math.PI * k / 12; ball(boat, Math.cos(a) * 0.58, 0.54, Math.sin(a) * 0.4, 0.11, 0.07, 0.09, "#4fa4e8"); } }
			}
		},
	});
}
