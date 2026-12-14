// Creuseton (Métal / Feu) : a small crucible of cast iron on four stubby legs, its spout its nose, its lugs its ears, molten metal in its
// mouth (crucible.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildCrucible } from "./crucible.js";

export function build(THREE, S, options = {}) {
	const b = buildCrucible(THREE, S, {
		colors: { iron: "#5a5450", rim: "#3e3a38", soot: "#2e2a28", metal: "#ff8a24", glow: "#ffe08a", legs: "#3a3634", chain: "#6a625a" },
		kind: "crucible",
		k: 0.95,
	});
	return { root: b.root, views: sheet(S, "creuseton", 48, options, { span: 1.1, y: 0.24 }), pose: b.pose };
}
