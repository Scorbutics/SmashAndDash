// Rondoudou (Jigglypuff) : the pink balloon (jigglypuff_line.js)
import { buildBalloon } from "./jigglypuff_line.js";

export function build(THREE, S, options = {}) {
	return buildBalloon(THREE, S, options, {
		name: "rondoudou", unit: 40, big: { span: 1.2, y: 0.38 }, skin: "#fa9cba", deep: "#dc7698", curl: "#ee80a6",
		size: [0.6, 0.57, 0.54], eye: 1.25, eyeY: -0.01, ear: [0.13, 0.26, 0.62], belly: null,
	});
}
