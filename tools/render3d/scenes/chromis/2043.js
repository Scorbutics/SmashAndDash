// Molettin (Pierre / Terre) : a little muller of grey stone, the bell painters grind their pigments with, on two feet, a ring
// of ultramarine powder at its base (grind.js : its line)
import { sheet } from "./parts.js";
import { buildGrind } from "./grind.js";

export function build(THREE, S, options = {}) {
	const b = buildGrind(THREE, S, { colors: { stone: "#a8a6a0", dark: "#76746e", powder: "#3a5ac0", feet: "#8a8780" }, kind: "muller", k: 1.0 });
	return { root: b.root, views: sheet(S, "molettin", 40, options, { span: 1.1, y: 0.28 }), pose: b.pose };
}
