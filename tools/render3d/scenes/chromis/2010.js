// Nuancielle (Essaim / Vent) : the butterfly out of the varnish, its wings colour swatches (the bands of a palette : rose,
// orange, gold on the fore wings, teal and blue on the hind ones), its antennae two strokes of ink (tube.js : its line)
import { sheet } from "./parts.js";
import { buildButterfly } from "./tube.js";

export function build(THREE, S, options = {}) {
	const b = buildButterfly(THREE, S, {
		colors: { body: "#4a4458", antenna: "#4a4458", swatches: [["#e87a8a", "#f0a04a", "#f4d25a"], ["#4cb0a8", "#4a78c8"]] },
		wings: [0.46, 0.44],
		body: [0.08, 0.26],
	});
	return { root: b.root, views: sheet(S, "nuancielle", 40, options, { span: 1.4, y: 0.45 }), pose: b.pose };
}
