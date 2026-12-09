// Stylographe (Eau / Force) : a fountain pen standing, lacquered deep blue, bands and clip of gold, its fist a golden nib that
// strikes, ink dripping from it (ink.js : its line)
import { sheet } from "./parts.js";
import { buildInk } from "./ink.js";

export function build(THREE, S, options = {}) {
	const b = buildInk(THREE, S, { colors: { lacquer: "#24356e", gold: "#e0b048", ink: "#1a2448", feet: "#1e2a58" }, kind: "pen", k: 1.25 });
	return { root: b.root, views: sheet(S, "stylographe", 40, options, { span: 1.5, y: 0.45 }), pose: b.pose };
}
