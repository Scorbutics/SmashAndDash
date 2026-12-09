// Oursinard (Eau / Venin) : the urchin grown big, its spines long brushes dipped in four colours
// (urchin.js : its line)
import { sheet } from "./parts.js";
import { buildUrchin } from "./urchin.js";

export function build(THREE, S, options = {}) {
	const b = buildUrchin(THREE, S, {
		colors: { shell: "#563a78", spine: "#3a2654", feet: "#8a6aa8", tips: ["#f0c040", "#e0506e", "#40b8c8", "#8ad060"] },
		r: 0.25, spines: [46, 0.2],
	});
	return { root: b.root, views: sheet(S, "oursinard", 40, options, { span: 1.5, y: 0.4 }), pose: b.pose };
}
