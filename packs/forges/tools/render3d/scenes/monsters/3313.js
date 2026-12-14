// Tabliard (Ombre / Feu) : the great apron of a master smith, scorched, its pocket full of tools, its hem smouldering (apron.js : its
// line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildApron } from "./apron.js";

export function build(THREE, S, options = {}) {
	const b = buildApron(THREE, S, {
		colors: { leather: "#6a4432", dark: "#34241e", strap: "#4e3222", smoke: "#5e5476", ember: "#ff6a1c", glow: "#ffd060", tool: "#9a7448" },
		kind: "master",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "tabliard", 66, options, { span: 1.3, y: 0.38 }), pose: b.pose };
}
