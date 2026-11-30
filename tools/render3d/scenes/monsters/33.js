import { buildYoung } from "./nidoran_line.js";

export function build(THREE, S, options = {}) {
	return buildYoung(THREE, S, options, {
		name: "nidorino", unit: 35, big: { span: 1.7, y: 0.52 },
		color: "#b034e4", deep: "#7814ac", spot: "#702490", inner: "#0c8c84", belly: "#e4bcf0",
		bulk: 1.18, head: 1.05, headY: 0.64, headZ: 0.22,
		ear: { width: 0.19, height: 0.42, lean: 0.7, notch: true },
		horn: 0.32, hornColor: "#8834a8", spikes: 4, spikeHeight: 0.23, sideSpikes: true, spikeColor: "#8834a8", frown: 0.4,
	});
}
