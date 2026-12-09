// Leydebatterie (Foudre / Pierre) : three Leyden jars on a tray of wood on four legs, their brass balls wired together, sparks
// leaping between them ; the middle one the biggest, its face (leyden.js : its line)
import { sheet } from "./parts.js";
import { buildLeyden } from "./leyden.js";

export function build(THREE, S, options = {}) {
	const b = buildLeyden(THREE, S, { colors: { glass: "#cfe2e6", tin: "#a8acb4", cork: "#98683e", brass: "#d8a840", wood: "#8a6440", wire: "#3a3430" }, battery: true });
	return { root: b.root, views: sheet(S, "leydebatterie", 40, options, { span: 1.4, y: 0.4 }), pose: b.pose };
}
