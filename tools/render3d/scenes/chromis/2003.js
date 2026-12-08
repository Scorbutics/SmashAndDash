// Sanguaigle (Encre / Vent) : the last of the line takes its colour, the red chalk (sanguine) over the charcoal. Big, the wings
// held a little open, hatched in charcoal ; a crest and a tail of long strokes, red then ink at their tips (sparrow.js)
import { sheet } from "./parts.js";
import { buildSparrow } from "./sparrow.js";

const INK = "#1b1712", RED = "#b4533a";

export function build(THREE, S, options = {}) {
	const tail = (dx, lift, long) => ({ points: [[dx, 0, 0], [dx * 1.5, -0.01, -0.12], [dx * 2, 0.0, -0.25], [dx * 2.5, 0.06 + lift, -0.38 * long], [dx * 2.8, 0.16 + lift, -0.46 * long], [dx * 2.9, 0.29 + lift, -0.47 * long], [dx * 2.7, 0.4 + lift, -0.4 * long]], width: 0.15, thick: 0.035, color: RED, tip: INK, taper: 0.15 });
	const crest = (dx, h) => ({ points: [[dx, 0, 0.05], [dx * 1.3, 0.07 * h, -0.05], [dx * 1.7, 0.12 * h, -0.16], [dx * 2, 0.13 * h, -0.28], [dx * 2.1, 0.1 * h, -0.36]], width: 0.075, color: RED, tip: INK, taper: 0.2 });
	const bird = buildSparrow(THREE, S, {
		colors: { body: "#c06a4e", belly: "#f2dcc4", cap: "#4c2a24", wing: "#8e4434", bar: "#2a1c1a", beak: "#2a2422", feet: "#4a3a36" },
		body: [0.66, 0.6, 0.62, 0.42],
		leg: 0.12,
		head: [0.56, 0.5, 0.52, 0.9, 0.09],
		wing: [0.46, 0.52, 0.6],
		bars: 4,
		spread: 0.35,
		tails: [tail(-0.05, 0, 1), tail(0, 0.04, 1.1), tail(0.05, 0, 1)],
		crest: [crest(0, 1.3), crest(-0.07, 1.0), crest(0.07, 1.0)],
		flap: 0.8,
		eyes: { y: 0.01, size: 0.95 },
	});
	return { root: bird.root, views: sheet(S, "sanguaigle", 38, options, { span: 1.9, y: 0.6 }), pose: bird.pose };
}
