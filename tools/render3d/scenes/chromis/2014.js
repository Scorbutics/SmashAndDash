// Sylvaine (Plante) : a quiet fawn of the woods, a soft brown, its back a cape of moss, its ears two leaves, little antlers of
// twigs that bud at their tips ; it never evolves, rare, in the brambles. It steps lightly
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { body: "#c49a6c", pale: "#f0e2c8", moss: "#6fa04a", moss2: "#8cbc5a", leaf: "#7cb850", twig: "#6a5038", hoof: "#5a4632", bud: "#b8dc78" };
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = new THREE.Group();
		leg.position.set(x * 0.1, 0.26, z * 0.15);
		const shin = S.box(0.065, 0.24, 0.07, C.body, 0.4);
		shin.position.y = -0.12;
		leg.add(shin);
		const hoof = S.box(0.07, 0.05, 0.08, C.hoof, 0.35);
		hoof.position.y = -0.24;
		leg.add(hoof);
		body.add(leg);
		legs.push(leg);
	}
	const torso = new THREE.Group();
	torso.position.y = 0.34;
	body.add(torso);
	torso.add(S.box(0.28, 0.2, 0.44, C.body, 0.45));
	const belly = S.box(0.2, 0.04, 0.32, C.pale, 0.4);
	belly.position.y = -0.09;
	torso.add(belly);
	// The cape of moss on its back, two greens, faceted
	const rand = S.random(2014);
	for (const [x, z, r] of [[0, 0.06, 0.12], [-0.06, -0.1, 0.1], [0.06, -0.1, 0.1], [0, -0.18, 0.08]]) {
		const m = S.clump(r, rand() < 0.5 ? C.moss : C.moss2, rand, 1);
		m.position.set(x, 0.1, z);
		m.scale.y = 0.5;
		torso.add(m);
	}
	const tail = S.blob(0.05, 0.06, 0.04, C.pale);
	tail.position.set(0, 0.05, -0.23);
	torso.add(tail);
	// The neck and the head
	const head = new THREE.Group();
	head.position.set(0, 0.6, 0.2);
	body.add(head);
	const neck = S.box(0.12, 0.2, 0.12, C.body, 0.4);
	neck.position.set(0, 0.47, 0.17);
	neck.rotation.x = 0.3;
	body.add(neck);
	head.add(S.box(0.28, 0.24, 0.24, C.body, 0.45));
	const muzzle = S.box(0.14, 0.1, 0.1, C.pale, 0.45);
	muzzle.position.set(0, -0.07, 0.13);
	head.add(muzzle);
	const nose = S.blob(0.025, 0.02, 0.02, "#3a2c22");
	nose.position.set(0, -0.04, 0.185);
	head.add(nose);
	S.eyes(THREE, head, { y: 0.02, spread: 0.075, face: 0.121, size: 0.85, blush: null });
	for (const side of [-1, 1]) {
		// Its ears : two leaves, a vein of ink
		const ear = new THREE.Group();
		ear.position.set(side * 0.15, 0.06, -0.02);
		ear.rotation.z = -side * 1.0;
		ear.rotation.y = side * 0.3;
		head.add(ear);
		const leaf = S.blob(0.05, 0.11, 0.015, C.leaf);
		leaf.position.y = 0.09;
		ear.add(leaf);
		// The antlers : a twig, a fork, a bud at each tip
		const a = [side * 0.06, 0.12, -0.03];
		const mid = [side * 0.1, 0.22, -0.06];
		const top = [side * 0.11, 0.32, -0.04];
		const fork = [side * 0.18, 0.27, -0.09];
		stroke(THREE, S, head, { points: [a, mid, top], width: 0.035, thick: 0.03, color: C.twig, taper: 0.6 });
		stroke(THREE, S, head, { points: [mid, fork], width: 0.025, thick: 0.022, color: C.twig, taper: 0.7 });
		for (const p of [top, fork]) {
			const bud = S.blob(0.025, 0.03, 0.025, C.bud);
			bud.position.set(...p);
			head.add(bud);
		}
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "sylvaine", 40, options, { span: 1.4, y: 0.45 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs[0].rotation.x = step * 0.35;
			legs[3].rotation.x = step * 0.35;
			legs[1].rotation.x = -step * 0.35;
			legs[2].rotation.x = -step * 0.35;
			torso.position.y = 0.34 + Math.abs(step) * 0.015;
			head.rotation.x = step * 0.04;
		},
	};
}
