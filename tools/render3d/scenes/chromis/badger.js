// The line of Blairot (2041 Blairot, 2042 Blairaud) : a badger whose fur is the bristles of a shaving brush (a "blaireau" in
// French, both). A low grey body, its face white with two black stripes over the crown, behind the eyes, its tail a shaving brush (a handle of
// horn, a tuft) ; the second bigger, a crest of bristles down its back, its face striped by strokes of ink. It trots. (Not a
// scene : the pipeline renders the numbered ones.)
//   spec : { colors: { fur, belly, face, stripe, handle, tuft, feet, ink }, k, crest }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildBadger(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = S.box(0.09 * k, 0.1 * k, 0.1 * k, C.feet, 0.4);
		leg.position.set(x * 0.13 * k, 0.05 * k, z * 0.15 * k);
		body.add(leg);
		legs.push(leg);
	}
	const torso = new THREE.Group();
	torso.position.y = 0.18 * k;
	body.add(torso);
	torso.add(S.box(0.34 * k, 0.2 * k, 0.46 * k, C.fur, 0.42));
	const belly = S.box(0.26 * k, 0.04 * k, 0.36 * k, C.belly, 0.4);
	belly.position.y = -0.09 * k;
	torso.add(belly);
	// The bristles : short strokes along its back
	for (let i = 0; i < (spec.crest ? 6 : 3); i++) {
		const z = (0.15 - i * (spec.crest ? 0.06 : 0.1)) * k;
		stroke(THREE, S, torso, { points: [[0, 0.09 * k, z], [0, (0.15 + (spec.crest ? 0.04 : 0)) * k, z - 0.03 * k], [0, (0.18 + (spec.crest ? 0.06 : 0)) * k, z - 0.07 * k]], width: 0.06 * k, thick: 0.04 * k, color: C.fur, tip: C.ink, taper: 0.3 });
	}
	// The head : white, two black stripes from the nose over the eyes to the ears
	const head = new THREE.Group();
	head.position.set(0, 0.24 * k, 0.27 * k);
	body.add(head);
	head.add(S.box(0.26 * k, 0.2 * k, 0.22 * k, C.face, 0.42));
	const snout = S.box(0.12 * k, 0.09 * k, 0.1 * k, C.face, 0.42);
	snout.position.set(0, -0.04 * k, 0.13 * k);
	head.add(snout);
	const nose = S.blob(0.03 * k, 0.025 * k, 0.02 * k, C.ink);
	nose.position.set(0, -0.02 * k, 0.185 * k);
	head.add(nose);
	for (const side of [-1, 1]) {
		// On the crown and the cheeks, behind the eyes : the face stays white around them
		const stripe = S.box(0.045 * k, 0.012, 0.15 * k, C.stripe, 0.4);
		stripe.position.set(side * 0.07 * k, 0.1 * k, -0.035 * k);
		head.add(stripe);
		const side2 = S.box(0.012, 0.08 * k, 0.1 * k, C.stripe, 0.4);
		side2.position.set(side * 0.131 * k, 0.04 * k, -0.05 * k);
		head.add(side2);
		const ear = S.blob(0.035 * k, 0.03 * k, 0.02 * k, C.stripe);
		ear.position.set(side * 0.1 * k, 0.1 * k, -0.08 * k);
		head.add(ear);
	}
	S.eyes(THREE, head, { y: 0.02 * k, spread: 0.065 * k, face: 0.111 * k, size: 0.8 * k, blush: null });
	// The tail : a shaving brush, its handle of horn, its tuft
	const tail = new THREE.Group();
	tail.position.set(0, 0.22 * k, -0.23 * k);
	body.add(tail);
	const handle = S.box(0.07 * k, 0.07 * k, 0.1 * k, C.handle, 0.4);
	handle.position.z = -0.04 * k;
	tail.add(handle);
	stroke(THREE, S, tail, { points: [[0, 0, -0.09 * k], [0, 0.04 * k, -0.15 * k], [0, 0.1 * k, -0.19 * k]], width: 0.12 * k, thick: 0.11 * k, color: C.tuft, tip: C.ink, taper: 0.45 });
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs[0].position.z = 0.15 * k + step * 0.04 * k;
			legs[3].position.z = -0.15 * k + step * 0.04 * k;
			legs[1].position.z = 0.15 * k - step * 0.04 * k;
			legs[2].position.z = -0.15 * k - step * 0.04 * k;
			torso.position.y = 0.18 * k + Math.abs(step) * 0.012;
			tail.rotation.y = step * 0.3;
		},
	};
}
