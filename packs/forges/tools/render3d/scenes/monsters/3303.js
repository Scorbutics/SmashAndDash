// Coulefer (Métal / Feu) : the great crucible hung in its yoke, its trunnions its shoulders, its chains its arms ; it tilts and pours a
// thread of molten metal (crucible.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildCrucible } from "./crucible.js";

export function build(THREE, S, options = {}) {
	const b = buildCrucible(THREE, S, {
		colors: { iron: "#4e4a48", rim: "#34302e", soot: "#242120", metal: "#ff6a14", glow: "#ffe6a0", legs: "#302c2a", chain: "#7a7066" },
		kind: "great",
		k: 1.0,
	});
	return { root: b.root, views: sheet(S, "coulefer", 52, options, { span: 1.7, y: 0.42 }), pose: b.pose };
}
