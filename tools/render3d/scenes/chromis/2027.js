// Flottin (Eau) : a quill float of a fishing line, a spindle of cork, its tip yellow, a green quill out of each end, little fins ; it
// bobs and splashes, and it is what bites the most (float.js : its line)
import { sheet } from "./parts.js";
import { buildFloat } from "./float.js";

export function build(THREE, S, options = {}) {
	const b = buildFloat(THREE, S, {
		colors: { top: "#f0c83a", bottom: "#c8a070", quill: "#4a8a4a", fin: "#8ab8d8" },
	});
	return { root: b.root, views: sheet(S, "flottin", 40, options, { span: 1.0, y: 0.25 }), pose: b.pose };
}
