// Maillotin (Métal / Force) : a small mallet standing on its handle, it hops (hammer.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildHammer } from "./hammer.js";

export function build(THREE, S, options = {}) {
	const b = buildHammer(THREE, S, {
		colors: { wood: "#b07a48", dark: "#7a5030", iron: "#4a4642", cap: "#6c6862", band: "#3a3632", hot: "#ff7a1c", glow: "#ffd870" },
		kind: "mallet",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "maillotin", 56, options, { span: 1.1, y: 0.25 }), pose: b.pose };
}
