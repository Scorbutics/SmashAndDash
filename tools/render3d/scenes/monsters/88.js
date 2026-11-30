// Tadmorv : a little mound of purple sludge with round eyes, a wide mouth and two arms of slime. Its walk : it oozes
import { sheet } from "./common.js";
import { oval } from "./surface.js";
import { sludge } from "./grimer_line.js";

export function build(THREE, S, options = {}) {
	const g = sludge(THREE, S, { profile: [[0, 0], [0.4, 0.005], [0.45, 0.045], [0.37, 0.1], [0.29, 0.22], [0.27, 0.36], [0.24, 0.5], [0.17, 0.59], [0.08, 0.64], [0, 0.65]], lean: 0.1, seed: 88 });
	for (const side of [-1, 1]) {
		g.on(oval(0.092, 0.106), "#2c1238", side * 0.115, 0.43, 0.006);
		g.on(oval(0.076, 0.09), "#ffffff", side * 0.115, 0.43, 0.012);
		g.on(oval(0.032, 0.042), "#1c0c24", side * 0.1, 0.42, 0.018);
	}
	g.on([[-0.15, 0.035], [-0.07, 0.015], [0.07, 0.015], [0.15, 0.035], [0.11, -0.045], [0, -0.08], [-0.11, -0.045]], "#38123c", 0, 0.26, 0.008);
	g.on(oval(0.065, 0.025), "#c85484", 0, 0.205, 0.015);
	for (const side of [-1, 1]) g.arms.push(g.arm(side, 0.23, 0.24, 0.07, 0.95));
	g.drop(0.38, -0.2, 0.1);
	g.drop(-0.33, -0.28, 0.12);
	g.drop(-0.42, 0.17, 0.07);
	S.ink(g.root);
	return { root: g.root, views: sheet(S, "tadmorv", 39, options, { span: 1.7, y: 0.35 }), pose: g.pose };
}
