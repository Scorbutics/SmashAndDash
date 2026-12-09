// Mélodelfe (Clefable) : taller and paler, long ears, large wings (clefairy_line.js)
import { buildFairy } from "./clefairy_line.js";

export function build(THREE, S, options = {}) {
	return buildFairy(THREE, S, options, {
		name: "melodelfe", unit: 41, big: { span: 1.55, y: 0.54 }, skin: "#fab4c2", deep: "#e48ca2", curl: "#ee94aa",
		size: [0.6, 0.68, 0.48], eye: 1.0, ear: [0.11, 0.46, 0.7], wing: 3, wingLength: 0.38, wingColor: "#e86890", tail: 1.15,
	});
}
