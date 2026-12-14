// Girouet (Métal / Lumière) : a chick of wrought iron, its comb gilded, its tail a vane (vane.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildVane } from "./vane.js";

export function build(THREE, S, options = {}) {
	const b = buildVane(THREE, S, {
		colors: { iron: "#5e5852", dark: "#36322e", gold: "#e0a83a", shine: "#fff2b0", plate: "#b8873a" },
		kind: "chick",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "girouet", 64, options, { span: 1.0, y: 0.25 }), pose: b.pose };
}
