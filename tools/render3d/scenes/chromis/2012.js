// Bourgeau (Plante / Venin) : the toad grown, its bud half open, the rose of its petals bulging out between the sepals
// (bud.js : its line)
import { sheet } from "./parts.js";
import { buildToad } from "./bud.js";

export function build(THREE, S, options = {}) {
	const t = buildToad(THREE, S, {
		colors: { skin: "#6cb89c", spot: "#367e68", belly: "#bce2d0", feet: "#559c82" },
		k: 1.0, bloom: 1,
		bud: { base: "#4e9e3c", tip: "#e2708e" },
	});
	return { root: t.root, views: sheet(S, "bourgeau", 40, options, { span: 1.3, y: 0.38 }), pose: t.pose };
}
