// Métamorph (Ditto) : a lilac puddle of soft jelly, its two bumps, the dot eyes and the wide smile. The walk : it
// squashes and stretches, leaning one way then the other
import { sheet, turn, step as stepOf } from "./common.js";
import { block, flat, ball } from "./mammals_kit.js";

export function build(THREE, S, options = {}) {
	const lilac = "#9c5cec";
	const root = new THREE.Group();
	// (one jelly per step : its lumps spread another way)
	const jellies = [1, 0, -1].map((step) => {
		const g = new THREE.Group();
		root.add(g);
		const wide = step === 0 ? 1 : 0.93, high = step === 0 ? 1 : 1.12;
		block(S, g, [0.54 * wide, 0.42 * high, 0.42], lilac, [step * 0.025, 0.23 * high, 0], [0, 0, -step * 0.08], 0.5);
		// the puddle around its foot
		for (const [x, z, rx, rz] of [[-0.22, 0.08, 0.14, 0.13], [0.22, 0.06, 0.15, 0.13], [0.02, 0.15, 0.19, 0.11], [-0.05, -0.15, 0.2, 0.12], [0.18, -0.1, 0.12, 0.11]]) {
			const out = 1 + (x * step > 0 ? 0.28 : 0);
			ball(S, g, [rx * out, 0.075, rz], lilac, [x * out * wide, 0.07, z + (x < 0 ? -1 : 1) * step * 0.03]);
		}
		// the two bumps of its head
		for (const side of [-1, 1]) {
			const tall = 1 + (side === step ? 0.35 : 0);
			ball(S, g, [0.1, 0.105 * tall, 0.1], lilac, [side * 0.14 * wide + step * 0.05, 0.4 * high + (tall - 1) * 0.04, -0.01]);
		}
		const face = 0.212, x = step * 0.035;
		for (const side of [-1, 1]) {
			flat(S, g, [0.045, 0.055, 0.025], "#2c2030", [x + side * 0.11, 0.3 * high, face]);
			flat(S, g, [0.07, 0.022, 0.02], "#4c2450", [x + side * 0.1, 0.19 * high, face + 0.002], [0, 0, side * 0.4]);
		}
		flat(S, g, [0.15, 0.022, 0.02], "#4c2450", [x, 0.175 * high, face + 0.003]);
		return g;
	});
	S.ink(root);

	return {
		root,
		views: sheet(S, "metamorph", 39, options, { span: 1.1, y: 0.28 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			jellies.forEach((g, i) => { g.visible = i === 1 - step; });
		},
	};
}
