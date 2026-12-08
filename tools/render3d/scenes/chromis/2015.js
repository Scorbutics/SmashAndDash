// Braisillon (Feu) : a little pot of terracotta that walks on two feet, its rim rolled, an ember glowing in its open top,
// three licks of flame (kiln.js : its line)
import { sheet } from "./parts.js";
import { buildKiln } from "./kiln.js";

export function build(THREE, S, options = {}) {
	const b = buildKiln(THREE, S, {
		colors: { clay: "#d27a4a", rim: "#e49a66", ember: "#ff9a3a", glow: "#ffe27a", feet: "#a85a34" },
		kind: "pot", k: 1.0,
	});
	return { root: b.root, views: sheet(S, "braisillon", 40, options, { span: 1.1, y: 0.32 }), pose: b.pose };
}
