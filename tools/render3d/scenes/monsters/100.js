// Voltorbe : a ball red on top, white under, two angry eyes. Its walk : it hops and rocks
import { sheet } from "./common.js";
import { oval } from "./surface.js";
import { sphere, RED, WHITE, INK } from "./voltorb_line.js";

export function build(THREE, S, options = {}) {
	const v = sphere(THREE, S, 0.38, RED, WHITE);
	for (const side of [-1, 1]) {
		const eye = [[-0.09, side * -0.045 + 0.04], [0.09, side * 0.045 + 0.04], [0.07, -0.045], [0, -0.065], [-0.07, -0.045]];
		v.on(eye.map(([a, b]) => [a * 1.5, b * 1.52]), INK, side * 0.145, 0.115, 0.006);
		v.on(eye.map(([a, b]) => [a * 1.25, b * 1.25]), "#ffffff", side * 0.145, 0.115, 0.013);
		v.on(oval(0.033, 0.045), INK, side * 0.118, 0.094, 0.019);
	}
	S.ink(v.root);
	return { root: v.root, views: sheet(S, "voltorbe", 38, options, { span: 1.4, y: 0.42 }), pose: v.pose };
}
