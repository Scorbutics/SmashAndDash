// Martinet (Métal / Force) : a trip hammer of a mill on its frame, the iron head its face, a hot bar on its anvil (hammer.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildHammer } from "./hammer.js";

export function build(THREE, S, options = {}) {
	const b = buildHammer(THREE, S, {
		colors: { wood: "#9a6a3e", dark: "#6a4428", iron: "#46423e", cap: "#5e5a54", band: "#34302c", hot: "#ff7a1c", glow: "#ffd870" },
		kind: "trip",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "martinet", 66, options, { span: 1.4, y: 0.3 }), pose: b.pose };
}
