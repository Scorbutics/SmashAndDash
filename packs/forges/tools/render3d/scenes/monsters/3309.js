// Girouard (Métal / Lumière) : a cockerel of wrought iron on its arrow, its tail of scrolls, the cross of the winds round its legs
// (vane.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildVane } from "./vane.js";

export function build(THREE, S, options = {}) {
	const b = buildVane(THREE, S, {
		colors: { iron: "#5a5450", dark: "#322e2a", gold: "#e8b040", shine: "#fff4b8", plate: "#c0903c" },
		kind: "cock",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "girouard", 74, options, { span: 1.3, y: 0.38 }), pose: b.pose };
}
