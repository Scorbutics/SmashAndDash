import { buildRoyal } from "./nidoran_line.js";

export function build(THREE, S, options = {}) {
	return buildRoyal(THREE, S, options, {
		name: "nidoqueen", unit: 37, big: { span: 1.85, y: 0.6 },
		color: "#3478f4", deep: "#1c48c4", inner: "#a05c34", belly: "#f4d894", plate: "#c89448", chest: "#f4d894",
		ear: { width: 0.17, height: 0.32, lean: 0.85, notch: true },
		horn: 0.13, hornColor: "#3c68c0", spikeHeight: 0.17, spikeColor: "#3c68c0", male: false, frown: 0.2,
	});
}
