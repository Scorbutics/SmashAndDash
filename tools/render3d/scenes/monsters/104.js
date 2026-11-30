import { buildOsse } from "./cubone_line.js";

export function build(THREE, S, options = {}) {
	return buildOsse(THREE, S, options, {
		name: "osselait", unit: 34, big: { span: 1.5, y: 0.45 },
		hide: "#a86008", deep: "#6c3804", belly: "#f6d88c", angry: false,
	});
}
