// Pastillon (Essaim / Pierre) : a pill bug whose plates are the pans of a box of watercolours, a cake of colour in each white
// tray (pillbug.js : its line)
import { sheet } from "./parts.js";
import { buildPillbug } from "./pillbug.js";

export function build(THREE, S, options = {}) {
	const b = buildPillbug(THREE, S, {
		colors: { tray: "#f2efe6", head: "#8a8690", leg: "#5a5660", crack: "#3a3430", pans: ["#d83a3a", "#f0a030", "#f0d040", "#4aa050", "#3a70c8", "#7a4aa8"] },
		k: 1.0,
	});
	return { root: b.root, views: sheet(S, "pastillon", 40, options, { span: 1.1, y: 0.18 }), pose: b.pose };
}
