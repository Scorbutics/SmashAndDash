// Crayonnet (Essaim) : a small stick insect whose body is a yellow pencil, its head the sharpened end, its tail the pink
// eraser in its band of tin, its legs thin lines (pencil.js : its line)
import { sheet } from "./parts.js";
import { buildPencil } from "./pencil.js";

export function build(THREE, S, options = {}) {
	const b = buildPencil(THREE, S, {
		colors: { paint: "#f0c03a", facet: "#d8a42a", wood: "#e8c896", lead: "#3a3a3e", tin: "#b8bcc4", eraser: "#e8909a", leg: "#4a4a50" },
		length: 0.42, width: 0.11, legs: 0.11,
	});
	return { root: b.root, views: sheet(S, "crayonnet", 40, options, { span: 1.1, y: 0.2 }), pose: b.pose };
}
