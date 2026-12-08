// Gommine (Encre) : a little rodent made of a pink eraser, the white streak down its back (the blank it gnaws in the drawings),
// round ears, ink whiskers, a stub of a tail (eraser.js : its line)
import { sheet } from "./parts.js";
import { buildEraser } from "./eraser.js";

export function build(THREE, S, options = {}) {
	const rodent = buildEraser(THREE, S, {
		colors: { front: "#e8a2a6", streak: "#fbf8f0", ear: "#f6c8c6", nose: "#c45a66", whisker: "#2a2622", feet: "#d08a90" },
		body: [0.38, 0.24, 0.52, 0.06],
		head: [0.36, 0.32, 0.3, 0.34, 0.3],
		ears: 0.08,
		tail: [0.12, 0.05, 0.14],
		eyes: { size: 0.85 },
	});
	return { root: rodent.root, views: sheet(S, "gommine", 34, options, { span: 1.3, y: 0.32 }), pose: rodent.pose };
}
