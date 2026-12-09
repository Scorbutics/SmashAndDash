// Repentir (Ombre / Esprit) : the covered figure rising out of its canvas, the stretcher of wood behind it, half its body still
// under dabs of cream paint, its arms reaching (repentir.js : its line)
import { sheet } from "./parts.js";
import { buildRepentir } from "./repentir.js";

export function build(THREE, S, options = {}) {
	const b = buildRepentir(THREE, S, { colors: { figure: "#6e6090", sketch: "#3a3248", over: "#eee2c4", over2: "#e2d4b0", canvas: "#e8dcc0", wood: "#8a6440", eye: "#fff2c8" }, k: 1.3, canvas: true });
	return { root: b.root, views: sheet(S, "repentir", 40, options, { span: 1.6, y: 0.5 }), pose: b.pose };
}
