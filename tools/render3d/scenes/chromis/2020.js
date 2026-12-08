// Fontaine (Eau / Esprit) : a walking fountain of grey stone, three basins stacked, the water spilling from one to the next,
// moss on the lowest ; its face on the column, its eyes half closed, calm and wise (jar.js : its line)
import { sheet } from "./parts.js";
import { buildJar } from "./jar.js";

export function build(THREE, S, options = {}) {
	const b = buildJar(THREE, S, {
		colors: { stone: "#b4b0a8", water: "#6aa0d8", swirl: ["#c8e4f8"], moss: "#6e9a4a", feet: "#8a867e" },
		kind: "fountain", k: 1.3,
	});
	return { root: b.root, views: sheet(S, "fontaine", 40, options, { span: 1.7, y: 0.55 }), pose: b.pose };
}
