import { buildYoung } from "./nidoran_line.js";

export function build(THREE, S, options = {}) {
	return buildYoung(THREE, S, options, {
		name: "nidoran_f", unit: 33, big: { span: 1.5, y: 0.45 },
		color: "#3ce0d4", deep: "#18a8a8", spot: "#2c9490", inner: "#2470d0", belly: "#c4f4e4",
		bulk: 0.92, head: 1.05, headY: 0.55, headZ: 0.14,
		ear: { width: 0.17, height: 0.35, lean: 0.75 },
		horn: 0.08, hornColor: "#3cb0aa", spikes: 2, spikeHeight: 0.11, spikeColor: "#3cb0aa", whiskers: true, frown: -0.1,
	});
}
