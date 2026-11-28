// Krabby, cute, in the manner of Cube World : the little red crab, cream below, big eyes on short stalks, two spikes, the
// mouth blowing bubbles, its two claws held up ahead (crab_line.js : the crabs of its line)
import { buildCrab } from "./crab_line.js";

export function build(THREE, S, options = {}) {
	return buildCrab(THREE, S, options, {
		name: "krabby", unit: 46, k: 1, big: { span: 1.3, y: 0.3 },
		red: "#e8582e", redDeep: "#a83418", cream: "#f6dca4", eyeBall: "#fbf0d8",
		claws: [1.1, 1.1], tilts: [0.6, 0.6],
		spikes: [[-0.16, -0.08, 0.17, 0.35], [0.16, -0.08, 0.17, -0.35]],
		ridges: [],
		bubbles: [[-0.07, -0.1, 0.26, 0.035], [0.06, -0.08, 0.27, 0.045], [0.0, -0.02, 0.29, 0.03]],
	});
}
