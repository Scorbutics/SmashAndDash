// Électrode : a great ball white on top, red under, smiling eyes and a wide toothy grin. Its walk : it hops and rocks
import { sheet } from "./common.js";
import { sphere, RED, WHITE, INK } from "./voltorb_line.js";

export function build(THREE, S, options = {}) {
	const v = sphere(THREE, S, 0.5, WHITE, RED);
	for (const side of [-1, 1]) {
		// Heavy slanted brows and the eyes shut in a grin
		const c = Math.cos(side * 0.45), s = Math.sin(side * 0.45);
		v.on([[-0.11, -0.022], [0.11, -0.022], [0.11, 0.022], [-0.11, 0.022]].map(([a, b]) => [a * c - b * s, a * s + b * c]), INK, side * 0.18, 0.25);
		v.on([[-0.085, -0.025], [0, 0.04], [0.085, -0.025], [0.065, -0.055], [0, -0.002], [-0.065, -0.055]], INK, side * 0.17, 0.13);
	}
	const grin = [[-0.28, 0.07], [-0.14, 0.035], [0, 0.025], [0.14, 0.035], [0.28, 0.07], [0.2, -0.07], [0.08, -0.12], [-0.08, -0.12], [-0.2, -0.07]];
	v.on(grin.map(([a, b]) => [a * 1.09, (b + 0.02) * 1.16 - 0.02]), INK, 0, -0.09, 0.008);
	v.on(grin, "#ffffff", 0, -0.09, 0.015);
	v.on([[-0.23, -0.004], [0.23, -0.004], [0.23, -0.022], [-0.23, -0.022]], "#8c7c84", 0, -0.1, 0.022);
	for (const x of [-0.13, -0.045, 0.045, 0.13]) v.on([[-0.006, 0.115], [0.006, 0.115], [0.006, -0.005], [-0.006, -0.005]], "#8c7c84", x, -0.19 + Math.abs(x) * 0.15, 0.023);
	S.ink(v.root);
	return { root: v.root, views: sheet(S, "electrode", 40, options, { span: 1.55, y: 0.5 }), pose: v.pose };
}
