// Louchard (Métal / Feu) : a ladle, its bowl the body brimming with molten metal, its long iron handle a third leg behind (crucible.js :
// its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildCrucible } from "./crucible.js";

export function build(THREE, S, options = {}) {
	const b = buildCrucible(THREE, S, {
		colors: { iron: "#62584e", rim: "#443c36", soot: "#2e2a28", metal: "#ff7a1c", glow: "#ffd870", legs: "#3a3430", chain: "#6a625a" },
		kind: "ladle",
		k: 1.05,
	});
	return { root: b.root, views: sheet(S, "louchard", 54, options, { span: 1.4, y: 0.3 }), pose: b.pose };
}
