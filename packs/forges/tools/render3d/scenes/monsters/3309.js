// Verrouillard (Métal / Nuit) : the lock of a strongroom, a case of dark iron, its bolts its arms, its keyhole in brass its mouth
// (lock.js : its line)
import { sheet } from "/scenes/chromis/parts.js";
import { buildLock } from "./lock.js";

export function build(THREE, S, options = {}) {
	const b = buildLock(THREE, S, {
		colors: { body: "#4a4652", edge: "#2e2c34", shackle: "#a4a4a6", plate: "#d0a64c", hole: "#181418", legs: "#34323a" },
		kind: "strongroom",
		k: 1,
	});
	return { root: b.root, views: sheet(S, "verrouillard", 76, options, { span: 1.3, y: 0.35 }), pose: b.pose };
}
