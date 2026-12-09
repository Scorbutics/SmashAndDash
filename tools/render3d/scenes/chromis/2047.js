// Encrier (Eau / Encre) : a big inkwell of cut glass, two quills in its neck, the ink lapping over its rim and down its facets
// (ink.js : its line)
import { sheet } from "./parts.js";
import { buildInk } from "./ink.js";

export function build(THREE, S, options = {}) {
	const b = buildInk(THREE, S, { colors: { glass: "#cfe2ea", ink: "#1e2a52", label: "#f0e4c8", quill: "#e2dccc", vane: "#f6f2ea", feet: "#98b4c2" }, kind: "cut", k: 1.15 });
	return { root: b.root, views: sheet(S, "encrier", 40, options, { span: 1.3, y: 0.34 }), pose: b.pose };
}
