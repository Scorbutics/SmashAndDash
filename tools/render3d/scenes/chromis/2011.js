// Pousseau (Plante / Venin) : a small teal toad, its spots darker, a closed bud on its back like the tip of a brush, green
// at its base, a touch of rose at its tip (bud.js : its line)
import { sheet } from "./parts.js";
import { buildToad } from "./bud.js";

export function build(THREE, S, options = {}) {
	const t = buildToad(THREE, S, {
		colors: { skin: "#7cc4a8", spot: "#3e8a74", belly: "#c4ead8", feet: "#62a88e" },
		k: 0.85, bloom: 0,
		bud: { base: "#5fae46", tip: "#e47a9a" },
	});
	return { root: t.root, views: sheet(S, "pousseau", 40, options, { span: 1.2, y: 0.32 }), pose: t.pose };
}
