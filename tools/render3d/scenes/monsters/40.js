// Grodoudou (Wigglytuff) : taller, the long rabbit ears, the white belly (jigglypuff_line.js)
import { buildBalloon } from "./jigglypuff_line.js";

export function build(THREE, S, options = {}) {
	return buildBalloon(THREE, S, options, {
		name: "grodoudou", unit: 39, big: { span: 1.7, y: 0.58 }, skin: "#f48cb0", deep: "#d66c94", curl: "#e4709c",
		size: [0.62, 0.72, 0.54], eye: 1.25, eyeY: 0.08, ear: [0.115, 0.56, 0.45], belly: "#fbf6f2",
	});
}
