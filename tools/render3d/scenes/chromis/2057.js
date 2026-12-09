// Herbelin (Plante) : a sheet of paper folded in two, standing on its fold, a green leaf pressed in it showing at its edge
// (herbarium.js : its line)
import { sheet } from "./parts.js";
import { buildHerbarium } from "./herbarium.js";

export function build(THREE, S, options = {}) {
	const b = buildHerbarium(THREE, S, { colors: { paper: "#f2ead6", leaf: "#6aae4a", stem: "#4a7a34", heart: "#f0c040", feet: "#c8b890", flowers: [] }, kind: "sheet", k: 1.0 });
	return { root: b.root, views: sheet(S, "herbelin", 40, options, { span: 1.1, y: 0.3 }), pose: b.pose };
}
