// Noeunoeuf : six pink eggs huddled together, each with its face, one of them cracked on its yolk. Its walk : they hop
// in turn
import { sheet, turn, step as stepOf } from "./common.js";
import { ellipsoid, decal, oval, lit } from "./surface.js";

const SHELL = "#ec8ea0";
const INK = "#4a1c20";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const eggs = [];
	// x, y (its centre), z, the radius, where its face looks (degrees), its lean, its face, its group of hop
	const list = [
		[0.0, 0.34, 0.06, 0.23, 0, 0.0, "open", 0],
		[-0.35, 0.23, 0.22, 0.18, -28, 0.22, "wink", 1],
		[0.35, 0.23, 0.2, 0.18, 30, -0.22, "frown", 1],
		[0.07, 0.72, -0.07, 0.18, 8, -0.12, "open", 1],
		[-0.36, 0.5, -0.12, 0.18, -70, 0.35, "crack", 0],
		[0.35, 0.47, -0.17, 0.19, 110, -0.35, "closed", 0],
		[-0.02, 0.27, -0.31, 0.2, 180, 0.0, "open", 1],
	];
	for (const [x, y, z, r, look, lean, face, group] of list) {
		const egg = new THREE.Group();
		egg.position.set(x, y, z);
		egg.rotation.set(0, look * Math.PI / 180, lean, "ZYX");
		const radii = [r, r * 1.22, r];
		const shell = lit(S.blob(...radii, SHELL), "#fab4b4");
		egg.add(shell);
		const surface = ellipsoid(THREE, ...radii);
		const on = (points, color, u, v, l = 0.007, roll = 0) => decal(THREE, S, egg, surface, points, color, [u, v, r * Math.sqrt(Math.max(0.05, 1 - (u / r) ** 2 - (v / (r * 1.22)) ** 2))], { lift: l, roll });
		const k = r / 0.2 * 1.28;
		if (face === "crack") {
			// The top broken : a jagged hole, the yolk inside
			decal(THREE, S, egg, surface, [[-0.11, 0.01], [-0.07, -0.035], [-0.035, 0.0], [0, -0.05], [0.04, -0.005], [0.075, -0.04], [0.11, 0.015], [0.07, 0.09], [-0.06, 0.095]], "#8a3a30", [0, 0.19, 0.08], { normal: [0, 0.8, 0.6], lift: 0.006 });
			decal(THREE, S, egg, surface, oval(0.062, 0.045), "#ffc828", [0, 0.2, 0.08], { normal: [0, 0.8, 0.6], lift: 0.012 });
		}
		for (const side of [-1, 1]) {
			const u = side * 0.075 * k, v = -0.015;
			if (face === "closed" || (face === "wink" && side === 1)) {
				on([[-0.04 * k, 0], [0, 0.028 * k], [0.04 * k, 0], [0.033 * k, -0.014 * k], [0, 0.008 * k], [-0.033 * k, -0.014 * k]], INK, u, v);
			} else {
				on(oval(0.029 * k, 0.042 * k), INK, u, v);
				on(oval(0.011 * k, 0.014 * k, -0.007 * k, 0.017 * k), "#ffffff", u, v, 0.012);
				if (face === "frown") on([[-0.045 * k, -0.008], [0.045 * k, -0.008], [0.045 * k, 0.014], [-0.045 * k, 0.014]], INK, u, v + 0.058 * k, 0.012, side * 0.4);
			}
		}
		if (face === "open") on(oval(0.026 * k, 0.018 * k), "#a83848", 0, -0.1 * k);
		else on([[-0.035 * k, 0], [0.035 * k, 0], [0.028 * k, 0.014 * k], [-0.028 * k, 0.014 * k]], INK, 0, -0.095 * k, 0.007, face === "frown" ? 0 : 0.2);
		root.add(egg);
		eggs.push({ egg, base: [x, y, z], lean, group });
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "noeunoeuf", 38, options, { span: 1.65, y: 0.45 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			for (const { egg, base, lean, group } of eggs) {
				const up = step !== 0 && (step > 0) === (group === 0);
				egg.position.set(base[0], base[1] + (up ? 0.09 : 0), base[2]);
				egg.rotation.z = lean + step * (group === 0 ? 0.14 : -0.14);
			}
		},
	};
}
