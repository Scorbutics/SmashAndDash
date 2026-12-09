// Pastillard (Essaim / Pierre) : the pill bug grown big, its pans cracked and worn hollow by the brushes, their colours duller
// (pillbug.js : its line)
import { sheet } from "./parts.js";
import { buildPillbug } from "./pillbug.js";

export function build(THREE, S, options = {}) {
	const b = buildPillbug(THREE, S, {
		colors: { tray: "#e6e0d2", head: "#6e6a74", leg: "#48444e", crack: "#3a3430", pans: ["#b83838", "#d88a30", "#d8b840", "#3e8a48", "#2e5ea8", "#643c8c", "#8a5a3a"] },
		k: 1.45, worn: true,
	});
	return { root: b.root, views: sheet(S, "pastillard", 40, options, { span: 1.5, y: 0.28 }), pose: b.pose };
}
