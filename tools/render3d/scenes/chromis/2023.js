// Spongiaire (Eau / Terre) : a big sponge of lumps on a foot of wet sand, the colours it soaked up (cobalt, carmine, viridian)
// in patches, dripping (sponge.js : its line)
import { sheet } from "./parts.js";
import { buildSponge } from "./sponge.js";

export function build(THREE, S, options = {}) {
	const b = buildSponge(THREE, S, {
		colors: { sponge: "#d8ac4c", pore: "#8a6420", feet: "#b08a46", sand: "#d8c49a", soaked: ["#3a64b8", "#c43a4a", "#3a9a78"] },
		lumps: [[0, 0.3, 0.04, 0.17], [-0.15, 0.42, -0.08, 0.13], [0.14, 0.44, -0.06, 0.12], [0, 0.56, -0.12, 0.11], [0, 0.24, -0.16, 0.15]],
		k: 1.25, pores: 16, arms: true, seed: 23,
	});
	return { root: b.root, views: sheet(S, "spongiaire", 40, options, { span: 1.5, y: 0.45 }), pose: b.pose };
}
