// Tambourin (Foudre) : a little red drum on two legs, its rims white, its cords in zigzags, two drumsticks its arms ; each beat
// a spark of thunder over its skin (drum.js : its line)
import { sheet } from "./parts.js";
import { buildDrum } from "./drum.js";

export function build(THREE, S, options = {}) {
	const b = buildDrum(THREE, S, { colors: { shell: "#d0483a", rim: "#f2ece0", skin: "#f4e8c8", cord: "#e8c040", feet: "#7a3a2e", stick: "#c8a06a", felt: "#f2ece0" }, kind: "drum" });
	return { root: b.root, views: sheet(S, "tambourin", 40, options, { span: 1.1, y: 0.3 }), pose: b.pose };
}
