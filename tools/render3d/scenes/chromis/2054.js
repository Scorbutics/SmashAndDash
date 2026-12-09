// Repentin (Ombre) : a faint figure, grey violet, dabs of cream paint over its lower half that do not quite hide it ; it
// floats (repentir.js : its line)
import { sheet } from "./parts.js";
import { buildRepentir } from "./repentir.js";

export function build(THREE, S, options = {}) {
	const b = buildRepentir(THREE, S, { colors: { figure: "#8a7ea0", sketch: "#4a4258", over: "#f0e6cc", over2: "#e6d8b4", eye: "#fff6d8" }, k: 1.0 });
	return { root: b.root, views: sheet(S, "repentin", 40, options, { span: 1.2, y: 0.36 }), pose: b.pose };
}
