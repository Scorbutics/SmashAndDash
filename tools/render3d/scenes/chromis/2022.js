// Épongeon (Eau) : a soft round sea sponge on little legs, ochre yellow, its pores dark ; it comes out of the water onto the
// beach (sponge.js : its line)
import { sheet } from "./parts.js";
import { buildSponge } from "./sponge.js";

export function build(THREE, S, options = {}) {
	const b = buildSponge(THREE, S, {
		colors: { sponge: "#e6c060", pore: "#9a7428", feet: "#c8a048" },
		lumps: [[0, 0.24, 0, 0.17]], k: 1.0, pores: 26,
	});
	return { root: b.root, views: sheet(S, "epongeon", 40, options, { span: 1.1, y: 0.28 }), pose: b.pose };
}
