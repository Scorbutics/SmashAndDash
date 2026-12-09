import { buildRoyal } from "./nidoran_line.js";

export function build(THREE, S, options = {}) {
	return buildRoyal(THREE, S, options, {
		name: "nidoking", unit: 37, big: { span: 1.9, y: 0.65 },
		color: "#ac38e0", deep: "#7418a8", inner: "#0c9088", belly: "#f4ecd4", plate: "#bcae90", chest: null,
		ear: { width: 0.18, height: 0.39, lean: 0.72, notch: true },
		horn: 0.28, hornColor: "#e8c8f0", spikeHeight: 0.24, spikeColor: "#8438a4", male: true, frown: 0.45,
	});
}
