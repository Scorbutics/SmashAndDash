// Oursinet (Eau / Venin) : a little sea urchin, deep violet, its spines tiny brushes dipped in colour at their tips (urchin.js
// : its line)
import { sheet } from "./parts.js";
import { buildUrchin } from "./urchin.js";

export function build(THREE, S, options = {}) {
	const b = buildUrchin(THREE, S, {
		colors: { shell: "#6a4a8c", spine: "#4a3466", feet: "#9a7ab8", tips: ["#f0d060", "#e8708a", "#70c8d8"] },
		r: 0.16, spines: [34, 0.1],
	});
	return { root: b.root, views: sheet(S, "oursinet", 40, options, { span: 1.1, y: 0.25 }), pose: b.pose };
}
