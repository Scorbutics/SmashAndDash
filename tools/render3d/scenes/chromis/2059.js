// Florilège (Plante / Esprit) : a big album wide open, its pressed flowers springing back to life out of its pages, stems and
// blossoms in the air (herbarium.js : its line)
import { sheet } from "./parts.js";
import { buildHerbarium } from "./herbarium.js";

export function build(THREE, S, options = {}) {
	const b = buildHerbarium(THREE, S, { colors: { paper: "#f4ecd8", cover: "#6a3a5a", stem: "#4a8a3a", heart: "#f2c840", feet: "#4a2a40", flowers: ["#e05a7a", "#6a7ae0", "#f0a040", "#b060d0", "#f4f0e8"] }, kind: "album", k: 1.3 });
	return { root: b.root, views: sheet(S, "florilege", 40, options, { span: 1.5, y: 0.42 }), pose: b.pose };
}
