// Roucoups (Pidgeotto), cute, in the manner of Cube World : a taller brown bird, the cream face and belly, the black
// stripes behind its eyes, its crest of red feathers rising back from a yellow root, its long tail of red and cream
// feathers, pink feet. It hops, flapping its wings. Its character sheet for the map and a big view
import { sheet } from "./common.js";
import { buildBird } from "./bird.js";

const BROWN = "#9e5e28", CREAM = "#f4dcaa", RED = "#e2483a", YELLOW = "#f4c63c";

export function build(THREE, S, options = {}) {
	const bird = buildBird(THREE, S, {
		colors: { brown: BROWN, cream: CREAM, beak: "#8c7e7a", feet: "#e49a94" },
		body: [0.5, 0.48, 0.44, 0.34],
		leg: 0.1,
		head: [0.52, 0.44, 0.46, 0.8, 0.05],
		wing: [0.4, 0.36, 0.52],
		flap: 1.0,
		// The crest : red feathers rising back from a yellow root
		crest: [
			[0, 0.03, 0.1, 0.12, 0.14, 0.12, YELLOW, -0.3],
			[0, 0.14, 0.0, 0.1, 0.3, 0.1, RED, -0.7],
			[-0.07, 0.1, -0.04, 0.08, 0.24, 0.08, RED, -0.9, 0, 0.35],
			[0.07, 0.1, -0.04, 0.08, 0.24, 0.08, RED, -0.9, 0, -0.35],
		],
		tail: [
			[0, -0.02, -0.14, 0.12, 0.05, 0.32, RED, 0.35, 0, 0],
			[-0.1, -0.01, -0.11, 0.1, 0.05, 0.27, CREAM, 0.3, -0.4, 0],
			[0.1, -0.01, -0.11, 0.1, 0.05, 0.27, CREAM, 0.3, 0.4, 0],
		],
		tailAt: [0.28, -0.22],
		eyes: { y: -0.03, size: 1.1 },
	});
	return { root: bird.root, views: sheet(S, "roucoups", 38, options, { span: 1.6, y: 0.6 }), pose: bird.pose };
}
