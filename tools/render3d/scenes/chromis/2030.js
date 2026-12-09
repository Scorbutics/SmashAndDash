// Graphiphasme (Essaim / Encre) : the pencil grown long, green, on tall thin legs, the lines it draws trailing behind it
// (pencil.js : its line)
import { sheet } from "./parts.js";
import { buildPencil } from "./pencil.js";

export function build(THREE, S, options = {}) {
	const b = buildPencil(THREE, S, {
		colors: { paint: "#3e8a5a", facet: "#2e6e46", wood: "#e8c896", lead: "#2a2a2e", tin: "#c8b070", eraser: "#e07a88", leg: "#2e2e34" },
		length: 0.66, width: 0.12, legs: 0.24,
		lines: [[-0.04, 0.3], [0.05, 0.22]],
	});
	return { root: b.root, views: sheet(S, "graphiphasme", 40, options, { span: 1.5, y: 0.3 }), pose: b.pose };
}
