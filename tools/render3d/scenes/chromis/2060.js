// Rupestre (Pierre / Encre) : a bison painted in red ochre that has walked off the wall of a cave, its body flat-sided like a
// painting, its hump and its mane in charcoal black, its horns short strokes. It never evolves. It trudges
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { ochre: "#b8542e", dark: "#2a2220", belly: "#d4865a", horn: "#e8dcc0" };
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const t = 0.2;
	const legs = [];
	for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = new THREE.Group();
		leg.position.set(x * 0.06, 0.16, z * 0.16);
		body.add(leg);
		stroke(THREE, S, leg, { points: [[0, 0, 0], [0, -0.08, z * 0.01], [0, -0.16, 0]], width: 0.06, thick: 0.06, color: C.ochre, tip: C.dark, taper: 0.6 });
		legs.push(leg);
	}
	const torso = S.box(t, 0.2, 0.42, C.ochre, 0.4);
	torso.position.set(0, 0.24, -0.02);
	body.add(torso);
	const belly = S.box(t * 0.9, 0.05, 0.3, C.belly, 0.4);
	belly.position.set(0, 0.15, -0.02);
	body.add(belly);
	// The hump and the mane : charcoal
	const hump = S.blob(t * 0.55, 0.14, 0.18, C.dark);
	hump.position.set(0, 0.36, 0.08);
	body.add(hump);
	const head = new THREE.Group();
	head.position.set(0, 0.24, 0.25);
	body.add(head);
	head.add(S.box(t * 0.85, 0.17, 0.15, C.ochre, 0.4));
	const beard = S.blob(t * 0.3, 0.07, 0.05, C.dark);
	beard.position.set(0, -0.1, 0.04);
	head.add(beard);
	for (const side of [-1, 1]) {
		stroke(THREE, S, head, { points: [[side * 0.07, 0.07, 0.0], [side * 0.13, 0.09, 0.02], [side * 0.15, 0.14, 0.05]], width: 0.03, thick: 0.03, color: C.horn, taper: 0.4 });
	}
	S.eyes(THREE, head, { y: 0.01, spread: 0.045, face: 0.077, size: 0.75, blush: null });
	// The tail : a flick of charcoal
	stroke(THREE, S, body, { points: [[0, 0.3, -0.23], [0, 0.26, -0.29], [0, 0.18, -0.31]], width: 0.03, thick: 0.03, color: C.dark, taper: 0.6 });
	S.ink(root);
	return {
		root,
		views: sheet(S, "rupestre", 40, options, { span: 1.3, y: 0.3 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs[0].rotation.x = step * 0.35; legs[3].rotation.x = step * 0.35;
			legs[1].rotation.x = -step * 0.35; legs[2].rotation.x = -step * 0.35;
			head.rotation.x = Math.abs(step) * 0.08;
			body.position.y = Math.abs(step) * 0.01;
		},
	};
}
