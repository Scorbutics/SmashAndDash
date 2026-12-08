// Pousseau (Plante / Encre) : a small round paintbrush that walks, its handle of pale wood (its face), a band of tin, its
// tuft of young grass gathered to a point, a lick bent back (brush.js : its line)
import { sheet } from "./parts.js";
import { buildBrush } from "./brush.js";

export function build(THREE, S, options = {}) {
	const b = buildBrush(THREE, S, {
		colors: { wood: "#e2c08a", grain: "#a8804e", tin: "#b8bcc4", bristle: "#8ccc58", tip: "#3e6a2a", feet: "#c8a06a" },
		handle: [0.3, 0.3, 0.26], tuft: "point", size: 0.26,
	});
	return { root: b.root, views: sheet(S, "pousseau", 40, options, { span: 1.2, y: 0.36 }), pose: b.pose };
}
