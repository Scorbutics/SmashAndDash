// The rooms of La Demeure hantée (the haunted house of the Pinceaux : Data/World/regions/haunted.miniska, its need "haunt" tiles=demeure), in the
// base's dungeon scene (tools/render3d/scenes/dungeon_tree.js) : a floor of violet planks, walls of pale plaster between dark timbers, ink for
// water, a splash of paint on the floor, canvases left leaning in the rooms. Rendered by tools/assets/dungeon3d.sh (--kind packs/pinceaux
// demeure : this kind alone) into this pack (Resources/Dungeon/demeure)
import { buildDungeon } from "/scenes/dungeon_tree.js";

const WASH = ["#c8b0e8", "#a8c4e0", "#e8c8d8", "#d8d0f0"];

export function build(THREE, S, options = {}) {
	return buildDungeon(THREE, S, options, {
		colors: ["#a08aa8", "#e4dae8", "#3a2e48", "planks", "#4e3e5e"], water: ["#2e2648", "#8a7cc0"],
		knot: ({ disc }) => { disc(0, 0, 0.16, WASH[0]); disc(0.2, 0.14, 0.07, WASH[2]); disc(-0.22, 0.1, 0.05, WASH[1]); disc(0.06, -0.22, 0.08, WASH[3]); },
		shroom: ({ shroom, box }) => {
			// (Two canvases leaning, their gold frames ; one left white, one half painted)
			for (const [x, z, r, c] of [[-0.16, 0.0, -0.18, "#f6f0e2"], [0.18, 0.12, 0.22, WASH[0]]]) {
				const frame = box(shroom, x, 0.32, z, 0.4, 0.56, 0.05, "#e8b246", 0.15);
				frame.rotation.x = -0.25;
				frame.rotation.z = r;
				const canvas = box(shroom, x, 0.32, z + 0.03, 0.32, 0.46, 0.03, c, 0.1, { flat: true });
				canvas.rotation.x = -0.25;
				canvas.rotation.z = r;
			}
		},
	});
}
