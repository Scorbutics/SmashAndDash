// Leydon (Foudre) : a Leyden jar on two feet, its glass wrapped in tin to the middle, a cork, a brass rod up to a ball that
// crackles with sparks (leyden.js : its line)
import { sheet } from "./parts.js";
import { buildLeyden } from "./leyden.js";

export function build(THREE, S, options = {}) {
	const b = buildLeyden(THREE, S, { colors: { glass: "#d4e6ea", tin: "#b8bcc2", cork: "#a8784a", brass: "#d8a840", feet: "#8a9098" } });
	return { root: b.root, views: sheet(S, "leydon", 40, options, { span: 1.1, y: 0.32 }), pose: b.pose };
}
