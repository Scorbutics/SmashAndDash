// Bourgeau (Plante / Encre) : the brush grown flat, its tuft fanned out like a fan brush, buds at the tips of its bristles,
// arms of twigs (brush.js : its line)
import { sheet } from "./parts.js";
import { buildBrush } from "./brush.js";

export function build(THREE, S, options = {}) {
	const b = buildBrush(THREE, S, {
		colors: { wood: "#d4a86c", grain: "#8e6638", tin: "#a8acb6", bristle: "#6eb84a", tip: "#2e5a22", bud: "#f0a0b8", feet: "#b88c58" },
		handle: [0.34, 0.42, 0.26], tuft: "fan", size: 0.3, arms: "twig",
	});
	return { root: b.root, views: sheet(S, "bourgeau", 40, options, { span: 1.3, y: 0.45 }), pose: b.pose };
}
