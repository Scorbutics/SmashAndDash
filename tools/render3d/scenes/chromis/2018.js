// Godetin (Eau) : a glass jar of rinse water on little feet, a brush leaning in it, the water clouded blue, the colours rinsed
// curling at its top (jar.js : its line)
import { sheet } from "./parts.js";
import { buildJar } from "./jar.js";

export function build(THREE, S, options = {}) {
	const b = buildJar(THREE, S, {
		colors: { glass: "#d8eaf0", rim: "#b8d4e0", water: "#7aa6d4", swirl: ["#e888a8", "#f0d060", "#ffffff"], wood: "#c8965a", bristle: "#4a3a2e", feet: "#9cc0d8" },
		kind: "jar", k: 1.0,
	});
	return { root: b.root, views: sheet(S, "godetin", 40, options, { span: 1.1, y: 0.32 }), pose: b.pose };
}
