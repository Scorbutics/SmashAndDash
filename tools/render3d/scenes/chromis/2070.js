// Sigillaire (Dragon / Feu) : the beast of the seal grown free of it : a squat guardian of vermilion stone on four short legs,
// curls of mane around its big head, two horns ; on its back its seal, a square block, its mark glowing gold ; its tail a curl
// of flame. It walks heavily. (The line : seal.js)
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { stone: "#c8422e", dark: "#7a2418", belly: "#e8a070", mane: "#5a1a14", horn: "#f4e6c8", seal: "#d89a5a", paste: "#a81a14", mark: "#ffd860", flame: "#ff9a30", tip: "#c82a1a" };
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = S.box(0.13, 0.16, 0.14, C.stone, 0.35);
		leg.position.set(x * 0.17, 0.08, z * 0.17);
		body.add(leg);
		const paw = S.box(0.15, 0.05, 0.16, C.dark, 0.35);
		paw.position.y = -0.055;
		paw.position.z = 0.01;
		leg.add(paw);
		legs.push(leg);
	}
	const torso = new THREE.Group();
	torso.position.y = 0.3;
	body.add(torso);
	torso.add(S.box(0.48, 0.24, 0.56, C.stone, 0.35));
	const belly = S.box(0.36, 0.04, 0.44, C.belly, 0.4);
	belly.position.y = -0.11;
	torso.add(belly);
	// Its seal on its back : the block, red paste at its top, the mark glowing
	const seal = S.box(0.26, 0.16, 0.26, C.seal, 0.2);
	seal.position.set(0, 0.2, -0.06);
	torso.add(seal);
	const paste = S.box(0.26, 0.025, 0.26, C.paste, 0.2);
	paste.position.set(0, 0.29, -0.06);
	torso.add(paste);
	const mark = S.box(0.14, 0.006, 0.14, C.mark, 0.1, { flat: true });
	mark.position.set(0, 0.305, -0.06);
	torso.add(mark);
	// The head : big, a muzzle, horns, curls of mane around
	const head = new THREE.Group();
	head.position.set(0, 0.46, 0.33);
	body.add(head);
	head.add(S.box(0.34, 0.28, 0.28, C.stone, 0.4));
	const muzzle = S.box(0.22, 0.1, 0.1, C.belly, 0.4);
	muzzle.position.set(0, -0.08, 0.15);
	head.add(muzzle);
	const nose = S.blob(0.05, 0.03, 0.025, C.dark);
	nose.position.set(0, -0.04, 0.2);
	head.add(nose);
	S.eyes(THREE, head, { y: 0.04, spread: 0.08, face: 0.141, size: 0.85, blush: null });
	for (const side of [-1, 1]) {
		const horn = S.part(new THREE.ConeGeometry(0.03, 0.14, 6), C.horn);
		horn.position.set(side * 0.1, 0.18, -0.06);
		horn.rotation.x = -0.6;
		horn.rotation.z = -side * 0.25;
		head.add(horn);
		for (const [y, z] of [[0.06, -0.02], [-0.06, 0.0], [0.13, -0.1]]) {
			const curl = S.blob(0.06, 0.06, 0.05, C.mane);
			curl.position.set(side * 0.19, y, z);
			head.add(curl);
		}
	}
	// The tail : a curl of flame
	stroke(THREE, S, torso, { points: [[0, 0.04, -0.28], [0, 0.1, -0.38], [0, 0.22, -0.4], [0, 0.3, -0.33]], width: 0.1, thick: 0.08, color: C.flame, tip: C.tip, taper: 0.3 });
	S.ink(root);
	return {
		root,
		views: sheet(S, "sigillaire", 40, options, { span: 1.7, y: 0.42 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs[0].position.z = 0.17 + step * 0.05;
			legs[3].position.z = -0.17 + step * 0.05;
			legs[1].position.z = 0.17 - step * 0.05;
			legs[2].position.z = -0.17 - step * 0.05;
			torso.position.y = 0.3 + Math.abs(step) * 0.015;
			head.rotation.z = step * 0.05;
		},
	};
}
