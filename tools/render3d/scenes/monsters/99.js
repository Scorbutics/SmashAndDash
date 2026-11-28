// Krabboss (Kingler), in the manner of Cube World : the big red crab, its crown of spikes, eyes on stalks, the mouth
// blowing bubbles, one huge claw ridged with spikes beside a small one (crab_line.js : the crabs of its line)
import { buildCrab } from "./crab_line.js";

export function build(THREE, S, options = {}) {
	return buildCrab(THREE, S, options, {
		name: "krabboss", unit: 44, offsetX: -0.12, tilts: [0.5, 1.1], clawZ: [0.14, 0.02], k: 1.15, big: { span: 1.8, y: 0.4 },
		red: "#e05030", redDeep: "#9c2e18", cream: "#f6dca4", eyeBall: "#fbf0d8",
		claws: [0.8, 2],
		spikes: [[-0.19, -0.06, 0.13, 0.5], [-0.07, -0.08, 0.18, 0.15], [0.07, -0.08, 0.18, -0.15], [0.19, -0.06, 0.13, -0.5]],
		ridges: [[0, -0.04, 0.07], [0, 0.04, 0.08], [0, 0.12, 0.06]],
		bubbles: [[-0.07, -0.1, 0.26, 0.03], [0.05, -0.08, 0.27, 0.04]],
	});
}
