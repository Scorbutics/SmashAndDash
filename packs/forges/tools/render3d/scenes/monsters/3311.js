// Basaltard (Pierre / Feu) : a cluster of basalt columns of every height, the fire in their seams (basalt.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildBasalt } from "./basalt.js";

export function build(THREE, S, options = {}) {
	const b = buildBasalt(THREE, S, {
		colors: { stone: "#121624", top: "#383c4e", dark: "#0c0e16", seam: "#ff5a18", glow: "#ffc860" },
		kind: "cluster",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "basaltard", 70, options, { span: 1.4, y: 0.35 }), pose: b.pose };
}
