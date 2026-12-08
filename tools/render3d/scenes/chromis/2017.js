// Fournaise (Feu / Pierre) : a great bottle kiln of brick that walks, bound with iron, fire at its open mouth, its door aglow ;
// the glazes it fired run down its shoulders (celadon, cobalt, ochre, oxblood) (kiln.js : its line)
import { sheet } from "./parts.js";
import { buildKiln } from "./kiln.js";

export function build(THREE, S, options = {}) {
	const b = buildKiln(THREE, S, {
		colors: { brick: "#a8573a", mortar: "#5a4a44", ember: "#ff7a28", glow: "#ffd060", feet: "#6e3a24" },
		kind: "bottle", k: 1.35,
		glazes: ["#8cc4a4", "#3a64b8", "#e0a640", "#9a2e2e"],
	});
	return { root: b.root, views: sheet(S, "fournaise", 40, options, { span: 1.8, y: 0.62 }), pose: b.pose };
}
