// Roucarnage (Pidgeot), cute, in the manner of Cube World : a big brown bird, the cream face and belly, the black stripes
// behind its eyes, its long plume of yellow feathers flowing back from a red root, its broad wings, its long fan of red and
// yellow tail feathers, pink feet. It hops, flapping its big wings. Its character sheet for the map and a big view
import { sheet } from "./common.js";
import { buildBird } from "./bird.js";

const BROWN = "#a26026", CREAM = "#f6e2b2", RED = "#e0463a", YELLOW = "#f6cc40";

export function build(THREE, S, options = {}) {
	const bird = buildBird(THREE, S, {
		colors: { brown: BROWN, cream: CREAM, beak: "#8c7e7a", feet: "#e49a94", wingTip: "#e8c88a" },
		body: [0.56, 0.56, 0.5, 0.4],
		leg: 0.12,
		head: [0.54, 0.46, 0.48, 0.96, 0.07],
		wing: [0.5, 0.42, 0.64],
		flap: 0.85,
		// The plume : red at its root on the forehead, long yellow feathers flowing back and down
		crest: [[0, 0.0, 0.14, 0.14, 0.1, 0.12, RED, -0.2]],
		plumes: [
			{ points: [[0, 0.03, 0.1], [0, 0.14, -0.06], [0, 0.12, -0.3], [0, 0.0, -0.5], [0, -0.18, -0.62]], size: [0.16, 0.1], color: YELLOW },
			{ points: [[0, 0.0, 0.0], [0, 0.05, -0.2], [0, -0.06, -0.4]], size: [0.1, 0.08], color: RED },
		],
		tail: [
			[0, -0.02, -0.18, 0.14, 0.05, 0.42, RED, 0.35, 0, 0],
			[-0.13, -0.01, -0.15, 0.12, 0.05, 0.36, YELLOW, 0.3, -0.4, 0],
			[0.13, -0.01, -0.15, 0.12, 0.05, 0.36, YELLOW, 0.3, 0.4, 0],
			[-0.22, 0.0, -0.1, 0.1, 0.05, 0.28, RED, 0.25, -0.8, 0],
			[0.22, 0.0, -0.1, 0.1, 0.05, 0.28, RED, 0.25, 0.8, 0],
		],
		tailAt: [0.32, -0.25],
		eyes: { y: -0.03, size: 1.1 },
	});
	return { root: bird.root, views: sheet(S, "roucarnage", 40, options, { span: 1.9, y: 0.7 }), pose: bird.pose };
}
