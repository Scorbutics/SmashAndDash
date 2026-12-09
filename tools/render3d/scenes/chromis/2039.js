// Soufflot (Encre / Vent) : a painter's little bellows, its boards of honey wood, the pleated leather between them, a nozzle
// of brass its mouth ; it puffs a song (bellows.js : its line)
import { sheet } from "./parts.js";
import { buildBellows } from "./bellows.js";

export function build(THREE, S, options = {}) {
	const b = buildBellows(THREE, S, {
		colors: { wood: "#d4a466", leather: "#a85a46", fold: "#7a3e32", brass: "#e0b04a", feet: "#a07848" },
		kind: "bellows",
	});
	return { root: b.root, views: sheet(S, "soufflot", 40, options, { span: 1.1, y: 0.22 }), pose: b.pose };
}
