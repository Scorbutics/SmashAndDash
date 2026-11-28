// Rattata, cute, in the manner of Cube World : the purple rat, its cream muzzle and two big teeth, big red eyes, round
// ears, a curled tail standing behind it (rattata_line.js : the rats of its line)
import { buildRat } from "./rattata_line.js";

export function build(THREE, S, options = {}) {
	return buildRat(THREE, S, options, {
		name: "rattata", unit: 31, big: { span: 1.5, y: 0.4 },
		fur: "#9a5ad8", furDeep: "#7442b0", cream: "#f2e2b4", earInner: "#f0b8c8", eye: "#d8303a",
		teeth: 0.1, ears: "round", tail: "curl", tailRadius: 0.035,
		whiskers: { length: 0.14, count: 2, color: "#4a3a52", thick: 0.014, droop: 0 },
	});
}
