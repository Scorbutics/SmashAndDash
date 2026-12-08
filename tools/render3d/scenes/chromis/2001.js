// Fusinet (Encre / Vent) : a little sparrow drawn in one charcoal stroke. Pale grey, the belly paper white, a black cap, the
// wings hatched ; its tail a single brush stroke that sweeps back and curls up. It hops (sparrow.js : its line)
import { sheet } from "./parts.js";
import { buildSparrow } from "./sparrow.js";

const INK = "#1b1712";

export function build(THREE, S, options = {}) {
	const bird = buildSparrow(THREE, S, {
		colors: { body: "#aab0bc", belly: "#f4f2ec", cap: "#34343e", wing: "#7e8594", bar: "#2e2e36", beak: "#2a2725", feet: "#4e4e56" },
		body: [0.46, 0.4, 0.42, 0.27],
		leg: 0.08,
		head: [0.44, 0.4, 0.4, 0.6, 0.05],
		wing: [0.26, 0.3, 0.38],
		bars: 2,
		tails: [{ points: [[0, 0, 0], [0, 0.0, -0.08], [0, 0.03, -0.16], [0, 0.09, -0.23], [0, 0.17, -0.27], [0, 0.25, -0.27], [0, 0.32, -0.23], [0, 0.36, -0.16], [0, 0.36, -0.1]], width: 0.17, thick: 0.035, color: "#4a4c58", tip: INK, taper: 0.15 }],
		crest: [],
		eyes: { y: 0.0, size: 0.9 },
	});
	return { root: bird.root, views: sheet(S, "fusinet", 40, options, { span: 1.3, y: 0.42 }), pose: bird.pose };
}
