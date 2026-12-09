// Phareau (Eau / Lumière) : the float grown into a small lighthouse standing in the sea on its rock, banded white and red, its
// lamp aglow, its beam sweeping, the foam round its foot (float.js : its line)
import { sheet } from "./parts.js";
import { buildLighthouse } from "./float.js";

export function build(THREE, S, options = {}) {
	const b = buildLighthouse(THREE, S, {
		colors: { rock: "#7a7670", foam: "#f4f8fa", white: "#f6f0e2", red: "#d84a3a", lamp: "#ffe27a", roof: "#3a3e4a", glass: "#fff8d8" },
	});
	return { root: b.root, views: sheet(S, "phareau", 44, options, { span: 1.6, y: 0.5 }), pose: b.pose };
}
