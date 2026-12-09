// Blairaud (Encre / Force) : the badger grown big and strong, a crest of bristles down its back, its tail a big shaving brush
// dipped in ink (badger.js : its line)
import { sheet } from "./parts.js";
import { buildBadger } from "./badger.js";

export function build(THREE, S, options = {}) {
	const b = buildBadger(THREE, S, {
		colors: { fur: "#8e8a86", belly: "#3e3a36", face: "#f2efe8", stripe: "#1e1c1a", handle: "#a8885a", tuft: "#c8c0b4", feet: "#36322e", ink: "#1e1c1a" },
		k: 1.3, crest: true,
	});
	return { root: b.root, views: sheet(S, "blairaud", 40, options, { span: 1.5, y: 0.38 }), pose: b.pose };
}
