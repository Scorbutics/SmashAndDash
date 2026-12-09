// Blairot (Encre) : a young badger, grey, its face white with two black stripes, its tail a shaving brush (badger.js : its
// line)
import { sheet } from "./parts.js";
import { buildBadger } from "./badger.js";

export function build(THREE, S, options = {}) {
	const b = buildBadger(THREE, S, {
		colors: { fur: "#a8a4a0", belly: "#5a5652", face: "#f4f2ec", stripe: "#2a2826", handle: "#c8a878", tuft: "#d8d0c4", feet: "#4a4642", ink: "#2a2826" },
		k: 0.9,
	});
	return { root: b.root, views: sheet(S, "blairot", 40, options, { span: 1.2, y: 0.28 }), pose: b.pose };
}
