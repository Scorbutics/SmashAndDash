import { buildOsse } from "./cubone_line.js";

export function build(THREE, S, options = {}) {
	return buildOsse(THREE, S, options, {
		name: "ossatueur", unit: 40, big: { span: 1.5, y: 0.45 },
		hide: "#c47818", deep: "#804808", belly: "#fae4a0", angry: true,
	});
}
