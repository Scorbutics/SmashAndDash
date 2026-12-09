// Grotadmorv : a great heap of sludge, a heavy brow over small eyes, a huge dark mouth, thick arms of slime. Its walk :
// it oozes
import { sheet } from "./common.js";
import { oval } from "./surface.js";
import { sludge, SLUDGE_DEEP } from "./grimer_line.js";

export function build(THREE, S, options = {}) {
	const g = sludge(THREE, S, { profile: [[0, 0], [0.55, 0.005], [0.6, 0.07], [0.51, 0.16], [0.44, 0.36], [0.41, 0.58], [0.35, 0.78], [0.23, 0.93], [0.1, 0.99], [0, 1.0]], lean: 0.13, seed: 89 });
	for (const side of [-1, 1]) {
		g.on([[-0.085, side * -0.02 + 0.025], [0.085, side * 0.02 + 0.025], [0.06, -0.05], [-0.06, -0.05]], "#240c30", side * 0.15, 0.71, 0.007);
		g.on([[-0.064, side * -0.017 + 0.01], [0.064, side * 0.017 + 0.01], [0.044, -0.036], [-0.044, -0.036]], "#ffffff", side * 0.15, 0.71, 0.013);
		g.on(oval(0.022, 0.028), "#1c0c24", side * 0.135, 0.695, 0.019);
		g.on([[-0.12, -0.02 + side * -0.04], [0.12, -0.02 + side * 0.04], [0.11, 0.025 + side * 0.04], [-0.11, 0.025 + side * -0.04]], SLUDGE_DEEP, side * 0.16, 0.78, 0.02);
	}
	g.on([[-0.25, 0.03], [-0.15, 0.085], [0.15, 0.085], [0.25, 0.03], [0.19, -0.11], [0, -0.15], [-0.19, -0.11]], "#240a2c", 0, 0.46, 0.009);
	g.on([[-0.14, -0.015], [0, 0.015], [0.14, -0.015], [0.09, -0.055], [-0.09, -0.055]], "#b8487c", 0, 0.37, 0.016);
	// Drips over the mouth
	for (const [x, h] of [[-0.12, 0.07], [0.08, 0.1], [0.16, 0.05]]) g.on([[-0.028, 0.02], [0.028, 0.02], [0.012, -h], [-0.012, -h]], "#b078c4", x, 0.535, 0.022);
	for (const side of [-1, 1]) g.arms.push(g.arm(side, 0.37, 0.4, 0.1, 1.15));
	g.drop(0.47, -0.3, 0.14);
	g.drop(-0.4, -0.38, 0.15);
	g.drop(-0.54, 0.2, 0.1);
	g.drop(0.05, -0.56, 0.12);
	S.ink(g.root);
	return { root: g.root, views: sheet(S, "grotadmorv", 37, options, { span: 2.3, y: 0.45 }), pose: g.pose };
}
