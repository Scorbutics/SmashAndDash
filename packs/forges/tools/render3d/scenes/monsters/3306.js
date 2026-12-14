// Tenaillon (Métal / Encre) : a pair of tongs stood on their reins, the rivet its face, the jaws its horns (tongs.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildTongs } from "./tongs.js";

export function build(THREE, S, options = {}) {
	const b = buildTongs(THREE, S, {
		colors: { iron: "#5c5852", dark: "#3c3834", rivet: "#8a7a62", leather: "#8a5a34", hot: "#ff7a1c", glow: "#ffd870" },
		kind: "tongs",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "tenaillon", 56, options, { span: 1.0, y: 0.25 }), pose: b.pose };
}
