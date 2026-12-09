// Meulastre (Pierre / Terre) : a pigment mill, two millstones stacked on stout legs, its crank of wood an arm, yellow ochre
// pouring out from between the stones (grind.js : its line)
import { sheet } from "./parts.js";
import { buildGrind } from "./grind.js";

export function build(THREE, S, options = {}) {
	const b = buildGrind(THREE, S, { colors: { stone: "#a49e94", dark: "#6a645a", powder: "#e0a83a", feet: "#4a463e", wood: "#8a6440" }, kind: "mill", k: 1.35 });
	return { root: b.root, views: sheet(S, "meulastre", 40, options, { span: 1.6, y: 0.45 }), pose: b.pose };
}
