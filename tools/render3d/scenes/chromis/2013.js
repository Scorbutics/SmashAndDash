// Aquarose (Plante / Venin) : the flower in full bloom on a big toad, its petals rose to violet, each paler at its rim (a
// watercolour wash), the colour running down its sides ; a heart of gold (bud.js : its line)
import { sheet } from "./parts.js";
import { buildToad } from "./bud.js";

export function build(THREE, S, options = {}) {
	const t = buildToad(THREE, S, {
		colors: { skin: "#5eac92", spot: "#2e705e", belly: "#b4dcc8", feet: "#4a9078" },
		k: 1.2, bloom: 2,
		bud: { base: "#468e36", petals: ["#d8608a", "#f4c4d4"], inner: ["#9a62c0", "#dcc6ee"], heart: "#f2c84a" },
	});
	return { root: t.root, views: sheet(S, "aquarose", 40, options, { span: 1.6, y: 0.45 }), pose: t.pose };
}
