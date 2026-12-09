// Craillon (Lumière) : a stick of white chalk standing, its top worn round, its face powdered pink at the cheeks, sparks of
// moonlight round it (chalk.js : its line)
import { sheet } from "./parts.js";
import { buildChalk } from "./chalk.js";

export function build(THREE, S, options = {}) {
	const b = buildChalk(THREE, S, {
		colors: { chalk: "#f4f2ea", dust: "#ffffff", glow: "#fff2a8", scratch: "#9a968c", feet: "#d8d4c8" },
		size: [0.2, 0.36, 0.2],
	});
	return { root: b.root, views: sheet(S, "craillon", 40, options, { span: 1.1, y: 0.3 }), pose: b.pose };
}
