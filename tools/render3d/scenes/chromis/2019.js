// Carafon (Eau) : a big glass jug on little feet, half full of blue water, its handle an arm, its spout a nose (jar.js : its
// line)
import { sheet } from "./parts.js";
import { buildJar } from "./jar.js";

export function build(THREE, S, options = {}) {
	const b = buildJar(THREE, S, {
		colors: { glass: "#d4e8ee", rim: "#a8c8d8", water: "#5a8ccc", swirl: ["#a0d0f0", "#ffffff", "#e8b0c8"], feet: "#8cb4d0" },
		kind: "jug", k: 1.0,
	});
	return { root: b.root, views: sheet(S, "carafon", 40, options, { span: 1.3, y: 0.42 }), pose: b.pose };
}
