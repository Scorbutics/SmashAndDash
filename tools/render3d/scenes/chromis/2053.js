// Timbalonnerre (Foudre / Vent) : a big kettledrum of copper on three legs, screws round its rim, two mallets its arms,
// lightning leaping off its skin (drum.js : its line)
import { sheet } from "./parts.js";
import { buildDrum } from "./drum.js";

export function build(THREE, S, options = {}) {
	const b = buildDrum(THREE, S, { colors: { shell: "#c07840", rim: "#5a5650", skin: "#f2e6c8", feet: "#4a4640", stick: "#8a6440", felt: "#e8e0d0" }, kind: "kettle" });
	return { root: b.root, views: sheet(S, "timbalonnerre", 40, options, { span: 1.5, y: 0.45 }), pose: b.pose };
}
