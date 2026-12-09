// Encrion (Eau / Encre) : a little glass inkwell on feet, half full of blue-black ink, its paper label its face, a quill stuck
// in its neck (ink.js : its line)
import { sheet } from "./parts.js";
import { buildInk } from "./ink.js";

export function build(THREE, S, options = {}) {
	const b = buildInk(THREE, S, { colors: { glass: "#d6e6ec", ink: "#23305a", label: "#f4ead2", quill: "#e8e2d4", vane: "#f6f2ea", feet: "#a8c0cc" }, kind: "well", k: 1.0 });
	return { root: b.root, views: sheet(S, "encrion", 40, options, { span: 1.1, y: 0.28 }), pose: b.pose };
}
