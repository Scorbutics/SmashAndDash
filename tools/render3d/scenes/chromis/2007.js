// Crépitonnerre (Foudre) : the spark of the storm grown up, a small storm cloud on legs : puffs of grey blue, two horns and a
// tail that are zigzags of lightning, ink at their tips ; little arms (spark.js : its line)
import { sheet } from "./parts.js";
import { buildSpark } from "./spark.js";

export function build(THREE, S, options = {}) {
	const puff = buildSpark(THREE, S, {
		colors: { body: "#8b97b4", puff: "#a7b2cc", feet: "#5f6a86", spark: "#ffcf2e" },
		body: [0.3, 0.38],
		puffs: [[-0.2, 0.14, -0.1, 0.17], [0.2, 0.14, -0.1, 0.17], [0, 0.24, -0.08, 0.17], [-0.26, -0.06, -0.06, 0.14], [0.26, -0.06, -0.06, 0.14], [0, 0.08, -0.24, 0.18]],
		sparks: [
			{ at: [-0.14, 0.3, 0.02], direction: [-0.35, 1, 0.1], size: 0.3, width: 0.07 },
			{ at: [0.14, 0.3, 0.02], direction: [0.35, 1, 0.1], size: 0.3, width: 0.07 },
			{ at: [0, -0.05, -0.32], direction: [0, 0.45, -1], size: 0.42, width: 0.09 },
		],
		feet: 0.07,
		arms: true,
		eyes: { y: 0.0, size: 1.0 },
	});
	return { root: puff.root, views: sheet(S, "crepitonnerre", 36, options, { span: 1.7, y: 0.5 }), pose: puff.pose };
}
