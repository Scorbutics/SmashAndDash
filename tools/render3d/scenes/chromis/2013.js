// Aquarose (Plante / Encre) : an old brush grown tall as a young tree, its handle a trunk on roots, its tuft a big round mop
// crowned with roses of watercolour (rose, violet, apricot), their colour running down the bristles ; arms of twigs in leaf
// (brush.js : its line)
import { sheet } from "./parts.js";
import { buildBrush } from "./brush.js";

export function build(THREE, S, options = {}) {
	const b = buildBrush(THREE, S, {
		colors: { wood: "#b88a58", grain: "#6e4c2a", tin: "#9aa0a8", bristle: "#5aa040", tip: "#2a5020", feet: "#8a6440" },
		handle: [0.44, 0.58, 0.36], tuft: "mop", size: 0.32, arms: "leaf", roots: true,
		roses: [["#d8507a", "#f6c0d0"], ["#8a56b8", "#dcc8f0"], ["#e8884a", "#f8d8b8"]],
	});
	return { root: b.root, views: sheet(S, "aquarose", 40, options, { span: 1.6, y: 0.6 }), pose: b.pose };
}
