// Cinabrin (Dragon) : a small seal of soapstone that hops on its square foot, inked with cinnabar ; a knob for a head, two
// little horns, a curl of tail (seal.js : its line)
import { sheet } from "./parts.js";
import { buildSeal } from "./seal.js";

export function build(THREE, S, options = {}) {
	const b = buildSeal(THREE, S, { colors: { stone: "#e0b07a", dark: "#a87448", paste: "#d0302a", horn: "#f4e6c8", mark: "#e8c050" }, k: 1.0 });
	return { root: b.root, views: sheet(S, "cinabrin", 40, options, { span: 1.0, y: 0.25 }), pose: b.pose };
}
