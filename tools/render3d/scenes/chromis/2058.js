// Herbier (Plante) : a book of pressed flowers standing half open, its green cloth covers spread back, its pages its face, the
// flowers pressed flat on them (herbarium.js : its line)
import { sheet } from "./parts.js";
import { buildHerbarium } from "./herbarium.js";

export function build(THREE, S, options = {}) {
	const b = buildHerbarium(THREE, S, { colors: { paper: "#f2ead6", cover: "#4a7a4a", stem: "#4a7a34", heart: "#f0c040", feet: "#3e6a3e", flowers: ["#d8607a", "#7a8ad8", "#e8a040", "#b070c0"] }, kind: "book", k: 1.1 });
	return { root: b.root, views: sheet(S, "herbier", 40, options, { span: 1.2, y: 0.32 }), pose: b.pose };
}
