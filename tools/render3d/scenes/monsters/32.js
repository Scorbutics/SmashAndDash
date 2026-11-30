import { buildYoung } from "./nidoran_line.js";

export function build(THREE, S, options = {}) {
	return buildYoung(THREE, S, options, {
		name: "nidoran_m", unit: 33, big: { span: 1.5, y: 0.48 },
		color: "#bc44ec", deep: "#8420b4", spot: "#7c309c", inner: "#109c90", belly: "#ecc8f4",
		bulk: 0.92, head: 1.03, headY: 0.55, headZ: 0.14,
		ear: { width: 0.17, height: 0.43, lean: 0.62 },
		horn: 0.22, hornColor: "#9444b0", spikes: 3, spikeHeight: 0.14, spikeColor: "#9444b0", whiskers: true, frown: 0.25,
	});
}
