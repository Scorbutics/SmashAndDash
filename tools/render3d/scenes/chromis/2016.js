// Fourneau (Feu) : a squat kiln of red brick under a dome, its chimney smoking behind, the arch of its door aglow on its belly
// (kiln.js : its line)
import { sheet } from "./parts.js";
import { buildKiln } from "./kiln.js";

export function build(THREE, S, options = {}) {
	const b = buildKiln(THREE, S, {
		colors: { brick: "#b65a3c", mortar: "#e8c8a0", ember: "#ff8a30", glow: "#ffd86a", smoke: "#cfc8bc", feet: "#8a4428" },
		kind: "kiln", k: 1.0,
	});
	return { root: b.root, views: sheet(S, "fourneau", 40, options, { span: 1.3, y: 0.42 }), pose: b.pose };
}
