// Basaltin (Pierre / Feu) : a single short column of basalt, a seam of fire across it (basalt.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildBasalt } from "./basalt.js";

export function build(THREE, S, options = {}) {
	const b = buildBasalt(THREE, S, {
		colors: { stone: "#141826", top: "#3a3e50", dark: "#0e1018", seam: "#ff5a18", glow: "#ffc860" },
		kind: "column",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "basaltin", 72, options, { span: 1.0, y: 0.25 }), pose: b.pose };
}
