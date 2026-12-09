// Mainpeinte (Pierre / Esprit) : the stencil of a hand blown in red ochre on the wall of a cave, come to life : a hand
// standing, its palm its face, a halo of specks of pigment round it where it was blown. It never evolves. It walks on two of
// its fingers
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { ochre: "#c0582e", speck: "#d8845a", deep: "#8a3a1e" };
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const t = 0.06;
	// Its two walking fingers
	const walkers = [];
	for (const side of [-1, 1]) {
		const f = new THREE.Group();
		f.position.set(side * 0.05, 0.16, 0);
		body.add(f);
		stroke(THREE, S, f, { points: [[0, 0, 0], [side * 0.01, -0.08, 0.01], [0, -0.155, 0.02]], width: 0.05, thick: t * 0.8, color: C.ochre, taper: 0.7 });
		walkers.push(f);
	}
	const hand = new THREE.Group();
	hand.position.y = 0.26;
	body.add(hand);
	hand.add(S.box(0.22, 0.2, t, C.ochre, 0.45));
	// The other fingers up, the thumb out
	for (const [x, l, a] of [[-0.075, 0.16, 0.1], [-0.025, 0.19, 0.03], [0.025, 0.18, -0.03], [0.075, 0.14, -0.1]]) {
		stroke(THREE, S, hand, { points: [[x, 0.08, 0], [x - a * 0.3, 0.08 + l * 0.5, 0], [x - a * 0.6, 0.08 + l, 0]], width: 0.045, thick: t * 0.85, color: C.ochre, taper: 0.7 });
	}
	stroke(THREE, S, hand, { points: [[0.1, -0.02, 0], [0.16, 0.03, 0], [0.2, 0.09, 0]], width: 0.05, thick: t * 0.85, color: C.ochre, taper: 0.7 });
	S.eyes(THREE, hand, { y: 0.0, spread: 0.05, face: t / 2 + 0.004, size: 0.75, blush: C.speck });
	// The halo of blown specks round its outline, flat in its plane
	const rand = S.random(61);
	for (let i = 0; i < 26; i++) {
		const a = rand() * Math.PI * 2, r = 0.17 + rand() * 0.1;
		const s = 0.008 + rand() * 0.01;
		const speck = S.blob(s, s, s, i % 3 ? C.speck : C.deep, { flat: true });
		speck.position.set(Math.cos(a) * r * 1.1, 0.06 + Math.sin(a) * r, (rand() - 0.5) * 0.04);
		speck.userData.noInk = true;
		hand.add(speck);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "mainpeinte", 40, options, { span: 1.2, y: 0.36 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			walkers[0].rotation.x = step * 0.4;
			walkers[1].rotation.x = -step * 0.4;
			hand.rotation.z = step * 0.06;
			hand.position.y = 0.26 + Math.abs(step) * 0.015;
		},
	};
}
