import { buildYoung } from "./nidoran_line.js";

export function build(THREE, S, options = {}) {
	return buildYoung(THREE, S, options, {
		name: "nidorina", unit: 35, big: { span: 1.7, y: 0.5 },
		color: "#24b4fc", deep: "#0c7cc8", spot: "#2478b0", inner: "#2058c0", belly: "#c8ecfa",
		bulk: 1.18, head: 1.08, headY: 0.65, headZ: 0.2,
		ear: { width: 0.17, height: 0.36, lean: 0.75, notch: true },
		horn: 0.1, hornColor: "#2c94c8", spikes: 3, spikeHeight: 0.17, spikeColor: "#2c94c8", tuft: 0.12, whiskers: true, frown: 0.12,
	});
}
