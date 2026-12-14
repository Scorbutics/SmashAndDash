// Tabliot (Ombre / Feu) : a small leather apron with no one in it, its hem frayed into smoke ; it floats (apron.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildApron } from "./apron.js";

export function build(THREE, S, options = {}) {
	const b = buildApron(THREE, S, {
		colors: { leather: "#7a5038", dark: "#3e2c26", strap: "#5a3a28", smoke: "#6a6080", ember: "#ff6a1c", glow: "#ffd060", tool: "#a07a50" },
		kind: "apron",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "tabliot", 64, options, { span: 1.0, y: 0.28 }), pose: b.pose };
}
