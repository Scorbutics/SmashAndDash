// Carabaffe (Wartortle), cute, in the manner of Cube World : a lavender blue turtle a little taller than Carapuce, its
// white furry ears curling up from the sides of its head, its big fluffy white tail streaked with blue, the brown shell
// with a cream rim, the yellow plastron. Its character sheet and a big view
import { sheet, turn } from "./common.js";
import { turtle } from "./squirtle_line.js";

export function build(THREE, S, options = {}) {
	const skin = "#6378f2";
	const fur = "#f4f2fb";
	const streak = "#a9b8f4";
	const t = turtle(THREE, S, {
		scale: 1.15, skin, skinDeep: "#3a4fa8", belly: "#f6d27a", bellyLine: "#c9a054",
		shell: "#a8602e", shellDeep: "#7d421c", rim: "#f6ecc4", claws: true,
		headW: 0.58, headH: 0.5, headD: 0.5, spread: 0.13, eyeSize: 1.3, eyeColor: "#6a2430", brows: false,
	});
	const k = t.k;
	// The ears : feathery white tufts, three soft blocks curling up and back from the sides of the head
	const ears = [];
	for (const side of [-1, 1]) {
		const ear = new THREE.Group();
		const tufts = [[0.02, 0, 0, 0.15, 0.2, 0.16], [0.1, 0.14, -0.04, 0.2, 0.2, 0.14], [0.13, 0.28, -0.1, 0.17, 0.17, 0.12], [0.06, 0.37, -0.15, 0.11, 0.11, 0.1]];
		for (const [x, y, z, w, h, d] of tufts) {
			const tuft = S.box(w * k, h * k, d * k, fur, 0.5);
			tuft.position.set(side * x * k, y * k, z * k);
			tuft.rotation.z = -side * 0.3;
			ear.add(tuft);
		}
		const inner = S.box(0.05 * k, 0.12 * k, 0.02 * k, streak, 0.45, { flat: true });
		inner.position.set(side * 0.03 * k, 0.06 * k, 0.085 * k);
		inner.userData.noInk = true;
		ear.add(inner);
		ear.position.set(side * 0.3 * k, 0.06 * k, -0.02 * k);
		ear.rotation.z = -side * 0.3;
		ear.rotation.x = -0.25;
		t.head.add(ear);
		ears.push(ear);
		// A finer stroke on the fur (the brush swells too much on the small tufts)
		S.ink(ear, 0.6);
		ear.traverse((child) => { if (child.isMesh) child.userData.noInk = true; });
	}
	// The tail : big, fluffy, curling up behind the shell, white with blue streaks
	const tufts = [[0, 0, 0, 0.18, 0.16, 0.18, fur], [0, 0.06, -0.14, 0.24, 0.22, 0.2, fur], [0, 0.22, -0.2, 0.26, 0.24, 0.2, fur], [0, 0.38, -0.14, 0.2, 0.18, 0.16, fur]];
	for (const [x, y, z, w, h, d, color] of tufts) {
		const tuft = S.box(w, h, d, color, 0.5);
		tuft.position.set(x, y, z);
		t.tail.add(tuft);
	}
	for (const [y, z] of [[0.1, -0.245], [0.26, -0.305]]) {
		const line = S.box(0.16, 0.035, 0.02, streak, 0.4, { flat: true });
		line.position.set(0, y, z);
		line.userData.noInk = true;
		t.tail.add(line);
	}
	S.ink(t.root);

	const views = sheet(S, "carabaffe", 36, options, { span: 1.6, y: 0.62 });
	return {
		root: t.root,
		views,
		pose(view) {
			turn(S, t.root, view);
			t.pose(view, { tailSway: 0.3 });
			const step = view.column === 1 ? 0 : 1;
			for (const ear of ears) ear.rotation.x = -0.25 - 0.08 * step;
		},
	};
}
