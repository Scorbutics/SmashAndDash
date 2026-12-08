// Crépitin (Foudre) : a speck of static the storms bring out. A round puff, paper white, bristling with yellow zigzags whose
// tips are ink ; two little feet. It bounces (spark.js : its line)
import { sheet } from "./parts.js";
import { buildSpark } from "./spark.js";

export function build(THREE, S, options = {}) {
	const sparks = [];
	const around = [[0, 1, 0], [0.7, 0.75, 0.1], [-0.7, 0.75, 0.1], [0.95, 0.15, 0.2], [-0.95, 0.15, 0.2], [0.4, 0.8, -0.5], [-0.4, 0.8, -0.5], [0, 0.4, -0.95], [0.75, 0.2, -0.6], [-0.75, 0.2, -0.6]];
	for (const [x, y, z] of around) {
		const n = Math.hypot(x, y, z);
		sparks.push({ at: [x / n * 0.19, y / n * 0.18, z / n * 0.18], direction: [x, y, z], size: 0.16, width: 0.045 });
	}
	const puff = buildSpark(THREE, S, {
		colors: { body: "#fbf3d6", feet: "#e8d49a", spark: "#ffcf2e" },
		body: [0.2, 0.25],
		feet: 0.05,
		sparks,
		eyes: { size: 0.95, blush: "#f4a63c" },
	});
	return { root: puff.root, views: sheet(S, "crepitin", 40, options, { span: 1.2, y: 0.3 }), pose: puff.pose };
}
