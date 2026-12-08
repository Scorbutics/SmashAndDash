// Vernicoque (Essaim) : the tube hardened into a cocoon of amber varnish, standing, glossy, its drips running down ; its eyes
// half closed, it waits (tube.js : its line)
import { sheet } from "./parts.js";
import { buildCocoon } from "./tube.js";

export function build(THREE, S, options = {}) {
	const c = buildCocoon(THREE, S, {
		colors: { shell: "#d6923a", gloss: "#fbe8b8", drip: "#b06a22", band: "#f2e6c4" },
		size: [0.4, 0.66, 0.36],
	});
	return { root: c.root, views: sheet(S, "vernicoque", 40, options, { span: 1.2, y: 0.38 }), pose: c.pose };
}
