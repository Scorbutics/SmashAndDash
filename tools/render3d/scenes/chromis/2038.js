// Craiéclat (Lumière / Pierre) : a big block of chalk, drawings scratched on its sides (a sun, a star, a spiral), chunky arms,
// sparks of light round it (chalk.js : its line)
import { sheet } from "./parts.js";
import { buildChalk } from "./chalk.js";

export function build(THREE, S, options = {}) {
	const b = buildChalk(THREE, S, {
		colors: { chalk: "#eeeae0", dust: "#fbfaf6", glow: "#fff0a0", scratch: "#8a867c", feet: "#cfcabc" },
		size: [0.38, 0.5, 0.32], block: true, drawings: true,
	});
	return { root: b.root, views: sheet(S, "craieclat", 40, options, { span: 1.4, y: 0.4 }), pose: b.pose };
}
