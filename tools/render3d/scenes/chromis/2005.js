// Gommaraud (Encre) : the eraser of two colours, pink in front, blue behind ; bigger, a scruffy tuft, the streak of the blank
// it leaves down its back (eraser.js : its line)
import { sheet } from "./parts.js";
import { buildEraser } from "./eraser.js";

export function build(THREE, S, options = {}) {
	const rodent = buildEraser(THREE, S, {
		colors: { front: "#e39aa0", back: "#6f8fc8", streak: "#fbf8f0", ear: "#f4c2c2", nose: "#b84c5a", whisker: "#2a2622", feet: "#5d78ad" },
		body: [0.5, 0.32, 0.72, 0.09],
		head: [0.46, 0.4, 0.38, 0.47, 0.42],
		ears: 0.1,
		tail: [0.16, 0.07, 0.2],
		tuft: true,
		eyes: { size: 0.9 },
	});
	return { root: rodent.root, views: sheet(S, "gommaraud", 34, options, { span: 1.6, y: 0.4 }), pose: rodent.pose };
}
