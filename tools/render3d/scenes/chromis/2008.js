// Tubeline (Essaim) : a caterpillar made of a tube of paint, soft green segments, the cream label round its middle, its end
// crimped flat ; it squeezes a curl of green paint out of its head (tube.js : its line)
import { sheet } from "./parts.js";
import { buildCaterpillar } from "./tube.js";

export function build(THREE, S, options = {}) {
	const c = buildCaterpillar(THREE, S, {
		colors: { body: "#8cc46a", band: "#f2e6c4", crimp: "#c9cdd2", paint: "#5aa83c", feet: "#5c7a48" },
		segments: [[0.13, 0.06], [0.125, -0.12], [0.12, -0.29], [0.105, -0.44]],
		band: 1,
		head: 0.17,
	});
	return { root: c.root, views: sheet(S, "tubeline", 38, options, { span: 1.2, y: 0.28 }), pose: c.pose };
}
