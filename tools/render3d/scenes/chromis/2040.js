// Soufflard (Encre / Vent) : an accordion standing, its end boards its hands, the long red pleats its body, a row of keys
// down one side, a strap of brass ; its song carries across the plains (bellows.js : its line)
import { sheet } from "./parts.js";
import { buildBellows } from "./bellows.js";

export function build(THREE, S, options = {}) {
	const b = buildBellows(THREE, S, {
		colors: { wood: "#3a2e2a", leather: "#c84a42", fold: "#2a2224", brass: "#d8a840", keys: "#f4efe2", feet: "#3a2e2a" },
		kind: "accordion",
	});
	return { root: b.root, views: sheet(S, "soufflard", 40, options, { span: 1.3, y: 0.32 }), pose: b.pose };
}
