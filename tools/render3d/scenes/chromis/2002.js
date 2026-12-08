// Fusaigle (Encre / Vent) : Fusinet grown bolder, the charcoal pressed harder. Darker, the wings hatched thick, a crest of
// three strokes swept back, two strokes for its tail (sparrow.js : its line)
import { sheet } from "./parts.js";
import { buildSparrow } from "./sparrow.js";

const INK = "#1b1712";

export function build(THREE, S, options = {}) {
	const tail = (dx, lift) => ({ points: [[dx, 0, 0], [dx * 1.4, 0, -0.1], [dx * 1.8, 0.03, -0.21], [dx * 2.2, 0.1 + lift, -0.31], [dx * 2.4, 0.2 + lift, -0.37], [dx * 2.4, 0.31 + lift, -0.36], [dx * 2.2, 0.39 + lift, -0.29]], width: 0.15, thick: 0.035, color: "#3c3e48", tip: INK, taper: 0.15 });
	const crest = (dx, h) => ({ points: [[dx, 0, 0.04], [dx * 1.3, 0.06 * h, -0.04], [dx * 1.6, 0.1 * h, -0.13], [dx * 1.8, 0.11 * h, -0.22]], width: 0.07, color: "#34343e", tip: INK, taper: 0.2 });
	const bird = buildSparrow(THREE, S, {
		colors: { body: "#8f95a3", belly: "#eceae4", cap: "#2c2c34", wing: "#5f6574", bar: "#22222a", beak: "#2a2725", feet: "#45454d" },
		body: [0.56, 0.5, 0.52, 0.34],
		leg: 0.1,
		head: [0.5, 0.45, 0.46, 0.74, 0.07],
		wing: [0.36, 0.4, 0.48],
		bars: 3,
		tails: [tail(-0.04, 0), tail(0.04, -0.05)],
		crest: [crest(0, 1.2), crest(-0.06, 0.9), crest(0.06, 0.9)],
		flap: 1.0,
		eyes: { y: 0.0, size: 0.95 },
	});
	return { root: bird.root, views: sheet(S, "fusaigle", 40, options, { span: 1.6, y: 0.5 }), pose: bird.pose };
}
