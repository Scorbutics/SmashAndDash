// Rattatac (Raticate), in the manner of Cube World : the big tan rat, its cream face and belly, cheek tufts, long white
// whiskers, big teeth, jagged ears, the long thin tail (rattata_line.js : the rats of its line)
import { buildRat } from "./rattata_line.js";

export function build(THREE, S, options = {}) {
	return buildRat(THREE, S, options, {
		name: "rattatac", unit: 33, scale: 1.4, big: { span: 2, y: 0.55 },
		fur: "#d0843a", furDeep: "#a85e26", cream: "#f4e2b2", earInner: "#e8a0a8", eye: "#2c2a26",
		teeth: 0.13, ears: "jagged", tail: "long", tailRadius: 0.025, tailColor: "#e8c88c", tuft: true,
		whiskers: { length: 0.24, count: 3, color: "#fbf8ef", thick: 0.022, droop: 0.05, ink: true },
	});
}
