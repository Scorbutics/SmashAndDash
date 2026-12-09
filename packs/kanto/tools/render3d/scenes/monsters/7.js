// Carapuce (Squirtle), cute, in the manner of Cube World : a small light blue turtle, a big round head, big eyes low on
// the face, its brown shell with a cream rim, its yellow plastron, a curled tail. Its character sheet and a big view
import { sheet, turn } from "./common.js";
import { turtle } from "./squirtle_line.js";

export function build(THREE, S, options = {}) {
	const skin = "#3f9cf6";
	const t = turtle(THREE, S, {
		skin, skinDeep: "#2f6fa8", belly: "#f6dc8a", bellyLine: "#c9a054",
		shell: "#b86c34", shellDeep: "#8f4e22", rim: "#f6ecc4",
		headW: 0.6, headH: 0.52, headD: 0.5, spread: 0.13, eyeSize: 1.4, eyeColor: "#7a2a30",
	});
	// The tail : curled up, three blocks turning back on themselves
	const pieces = [[0, 0, 0, 0.14, 0.13, 0.14], [0, 0.04, -0.11, 0.15, 0.15, 0.15], [0, 0.15, -0.16, 0.13, 0.13, 0.13], [0, 0.22, -0.09, 0.1, 0.1, 0.1]];
	for (const [x, y, z, w, h, d] of pieces) {
		const piece = S.box(w, h, d, skin, 0.5);
		piece.position.set(x, y, z);
		t.tail.add(piece);
	}
	S.ink(t.root);

	const views = sheet(S, "carapuce", 36, options, { span: 1.3, y: 0.48 });
	return {
		root: t.root,
		views,
		pose(view) {
			turn(S, t.root, view);
			t.pose(view);
		},
	};
}
