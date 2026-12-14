// Tenaillard (Métal / Encre) : a farrier's tongs, leather on its thighs, a bar red hot in its jaws (tongs.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildTongs } from "./tongs.js";

export function build(THREE, S, options = {}) {
	const b = buildTongs(THREE, S, {
		colors: { iron: "#56524c", dark: "#36322e", rivet: "#9a8462", leather: "#8a5230", hot: "#ff7a1c", glow: "#ffd870" },
		kind: "farrier",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "tenaillard", 64, options, { span: 1.2, y: 0.4 }), pose: b.pose };
}
