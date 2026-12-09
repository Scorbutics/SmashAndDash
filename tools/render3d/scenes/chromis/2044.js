// Mortaro (Pierre / Terre) : a stone mortar walking, its pestle held as a club, a puff of vermilion over its bowl (grind.js :
// its line)
import { sheet } from "./parts.js";
import { buildGrind } from "./grind.js";

export function build(THREE, S, options = {}) {
	const b = buildGrind(THREE, S, { colors: { stone: "#b4aea2", dark: "#6e685e", powder: "#d8442e", puff: "#ec8a6a", feet: "#8a8478" }, kind: "mortar", k: 1.1 });
	return { root: b.root, views: sheet(S, "mortaro", 40, options, { span: 1.3, y: 0.38 }), pose: b.pose };
}
