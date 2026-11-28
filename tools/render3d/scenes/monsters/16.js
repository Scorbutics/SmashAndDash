// Roucool (Pidgey), cute, in the manner of Cube World : a small round brown bird, its big head, the cream face and belly,
// the black stripes behind its eyes, a small tuft of feathers on its head, brown and cream tail feathers, pink feet. It
// hops, flapping its wings. Its character sheet for the map and a big view
import { sheet } from "./common.js";
import { buildBird } from "./bird.js";

const BROWN = "#9e5e28", CREAM = "#f4dcaa", DARK = "#7a4a22";

export function build(THREE, S, options = {}) {
	const bird = buildBird(THREE, S, {
		colors: { brown: BROWN, cream: CREAM, beak: "#8c7e7a", feet: "#e49a94" },
		body: [0.46, 0.34, 0.42, 0.25],
		leg: 0.08,
		head: [0.52, 0.44, 0.46, 0.6, 0.03],
		wing: [0.28, 0.32, 0.36],
		flap: 1.1,
		// The tuft : brown and cream feathers leaning back
		crest: [[0, 0.04, 0.1, 0.1, 0.16, 0.1, DARK, -0.5], [0.04, 0.03, 0.0, 0.08, 0.13, 0.08, CREAM, -0.8, 0, -0.3]],
		tail: [[0, 0, -0.08, 0.12, 0.05, 0.2, DARK, 0.3, 0, 0], [-0.09, 0, -0.06, 0.1, 0.05, 0.17, CREAM, 0.3, -0.4, 0], [0.09, 0, -0.06, 0.1, 0.05, 0.17, CREAM, 0.3, 0.4, 0]],
		tailAt: [0.22, -0.22],
		eyes: { y: -0.02, size: 1.15 },
	});
	return { root: bird.root, views: sheet(S, "roucool", 40, options, { span: 1.3, y: 0.45 }), pose: bird.pose };
}
