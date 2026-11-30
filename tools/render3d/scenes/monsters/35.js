// Mélofée (Clefairy) : the little pink fairy (clefairy_line.js)
import { buildFairy } from "./clefairy_line.js";

export function build(THREE, S, options = {}) {
	return buildFairy(THREE, S, options, {
		name: "melofee", unit: 40, big: { span: 1.3, y: 0.42 }, skin: "#f494b2", deep: "#d87498", curl: "#e87c9e",
		size: [0.55, 0.5, 0.46], eye: 0.95, ear: [0.1, 0.32, 0.72], wing: 2, wingLength: 0.24, wingColor: "#e87894", tail: 1,
	});
}
