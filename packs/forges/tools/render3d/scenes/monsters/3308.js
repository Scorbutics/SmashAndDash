// Cadenet (Métal / Nuit) : a padlock of brass on two legs, its shackle a hoop on its head, its keyhole its mouth (lock.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildLock } from "./lock.js";

export function build(THREE, S, options = {}) {
	const b = buildLock(THREE, S, {
		colors: { body: "#c09440", edge: "#8a6a2c", shackle: "#9a9a98", plate: "#d8b058", hole: "#1e1a18", legs: "#6a5428" },
		kind: "padlock",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "cadenet", 64, options, { span: 1.0, y: 0.25 }), pose: b.pose };
}
