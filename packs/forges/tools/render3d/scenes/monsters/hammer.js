// The line of Maillotin (3304 Maillotin, 3305 Martinet) : the hammers of the Forges. The first a small mallet standing on its
// handle : its head of wood capped with iron at both ends lies across, its face the front of the head ; the handle its one leg, an
// iron ferrule its foot, two wedges of the haft its little hands ; it hops. The second a trip hammer of a mill (a martinet) : a frame
// of beams on four stout feet, two posts behind holding the pivot, a long helve forward, the iron head at its end its face ; behind
// the pivot the cam wheel that lifts its tail, a heated bar on the anvil under its head. It nods as it walks.
// Kept apart from the tools of the base (the pencil, the brush, the eraser : drawing, not striking) and from any armoured beast : a
// tool of wood and iron, the head its face, never an animal's body.
// (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { wood, dark, iron, cap, band, hot, glow }, kind: "mallet" | "trip", k (its size) }
import { turn, step as stepOf } from "/scenes/chromis/parts.js";

export function buildHammer(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	let nod = null, head, bob = body, faceZ, faceY, spread, eyeSize;
	// A head of a hammer : a block of wood along x, its two ends capped with iron, bands where they meet
	const hammerHead = (w, h, d) => {
		const g = new THREE.Group();
		g.add(S.box(w * 0.62, h, d, C.wood, 0.4));
		for (const side of [-1, 1]) {
			const cap = S.box(w * 0.2, h * 1.06, d * 1.06, C.cap, 0.35);
			cap.position.x = side * w * 0.4;
			g.add(cap);
			const band = S.box(w * 0.04, h * 1.1, d * 1.1, C.band, 0.2);
			band.position.x = side * w * 0.31;
			g.add(band);
		}
		return g;
	};
	if (spec.kind === "mallet") {
		// The handle, its one leg, the ferrule its foot ; the head on top
		const handleH = 0.2 * k, w = 0.36 * k, h = 0.2 * k, d = 0.2 * k;
		const foot = S.box(0.08 * k, 0.04 * k, 0.08 * k, C.iron, 0.4);
		foot.position.y = 0.02 * k;
		body.add(foot);
		const handle = S.box(0.06 * k, handleH, 0.06 * k, C.dark, 0.4);
		handle.position.y = 0.04 * k + handleH / 2;
		body.add(handle);
		head = hammerHead(w, h, d);
		head.position.y = 0.04 * k + handleH + h / 2 - 0.01 * k;
		body.add(head);
		// The wedges of the haft, its little hands, out of the collar
		for (const side of [-1, 1]) {
			const hand = S.box(0.05 * k, 0.07 * k, 0.04 * k, C.wood, 0.45);
			hand.position.set(side * 0.06 * k, 0.04 * k + handleH * 0.7, 0.02 * k);
			hand.rotation.z = side * 0.6;
			body.add(hand);
			legs.push(hand);
		}
		faceZ = d / 2 + 0.005; faceY = -0.01 * k; spread = 0.07 * k; eyeSize = 0.8 * k;
	} else {
		// The frame : two sills on four feet, a crossbeam ; the posts behind with the pivot
		const sillY = 0.1 * k, sillL = 0.56 * k;
		for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
			const f = S.box(0.11 * k, sillY, 0.12 * k, C.dark, 0.4);
			f.position.set(x * 0.13 * k, sillY / 2, z * 0.18 * k);
			body.add(f);
			legs.push(f);
		}
		const frame = new THREE.Group();
		frame.position.y = sillY;
		body.add(frame);
		bob = frame;
		for (const side of [-1, 1]) {
			const sill = S.box(0.1 * k, 0.09 * k, sillL, C.wood, 0.4);
			sill.position.set(side * 0.13 * k, 0.035 * k, -0.02 * k);
			frame.add(sill);
			const post = S.box(0.1 * k, 0.3 * k, 0.1 * k, C.wood, 0.4);
			post.position.set(side * 0.13 * k, 0.15 * k + 0.07 * k, -0.12 * k);
			frame.add(post);
		}
		const cross = S.box(0.36 * k, 0.08 * k, 0.09 * k, C.dark, 0.4);
		cross.position.set(0, 0.04 * k, 0.16 * k);
		frame.add(cross);
		// The anvil under its head, a bar glowing on it
		const anvil = S.box(0.16 * k, 0.1 * k, 0.12 * k, C.iron, 0.3);
		anvil.position.set(0, 0.11 * k, 0.26 * k);
		frame.add(anvil);
		const bar = S.box(0.22 * k, 0.035 * k, 0.045 * k, C.hot, 0.5);
		bar.position.set(0, 0.175 * k, 0.26 * k);
		bar.userData.noInk = true;
		frame.add(bar);
		const ember = S.box(0.08 * k, 0.037 * k, 0.047 * k, C.glow, 0.5);
		ember.position.set(0.03 * k, 0.177 * k, 0.26 * k);
		ember.userData.noInk = true;
		frame.add(ember);
		// The pivot, its axle across the posts ; the helve nods on it
		const pivotY = 0.33 * k;
		const axle = S.box(0.38 * k, 0.06 * k, 0.06 * k, C.band, 0.3);
		axle.position.set(0, pivotY, -0.12 * k);
		frame.add(axle);
		nod = new THREE.Group();
		nod.position.set(0, pivotY, -0.12 * k);
		frame.add(nod);
		const helve = S.box(0.09 * k, 0.09 * k, 0.5 * k, C.dark, 0.4);
		helve.position.set(0, 0, 0.17 * k);
		nod.add(helve);
		for (const z of [0.06, 0.26]) {
			const ring = S.box(0.105 * k, 0.105 * k, 0.03 * k, C.band, 0.2);
			ring.position.set(0, 0, z * k);
			nod.add(ring);
		}
		// Its tail behind the pivot, pressed by the cam wheel
		const tail = S.box(0.08 * k, 0.08 * k, 0.12 * k, C.dark, 0.4);
		tail.position.set(0, 0, -0.08 * k);
		nod.add(tail);
		// The head, upright across the end of the helve : its face forward
		const w = 0.38 * k, h = 0.27 * k, d = 0.22 * k;
		head = hammerHead(w, h, d);
		head.position.set(0, -0.03 * k, 0.44 * k);
		nod.add(head);
		// The cam wheel behind, its teeth that lift the tail
		const wheel = new THREE.Group();
		wheel.position.set(0, 0.17 * k, -0.25 * k);
		frame.add(wheel);
		const disc = S.part(new THREE.CylinderGeometry(0.075 * k, 0.075 * k, 0.07 * k, 12, 1), C.dark);
		disc.rotation.z = Math.PI / 2;
		wheel.add(disc);
		for (let i = 0; i < 4; i++) {
			const a = i * Math.PI / 2;
			const tooth = S.box(0.05 * k, 0.05 * k, 0.05 * k, C.band, 0.3);
			tooth.position.set(0, Math.sin(a) * 0.09 * k, Math.cos(a) * 0.09 * k);
			wheel.add(tooth);
		}
		const hub = S.box(0.08 * k, 0.04 * k, 0.04 * k, C.iron, 0.3);
		wheel.add(hub);
		legs.push(wheel);
		faceZ = d / 2 + 0.005; faceY = -0.015 * k; spread = 0.085 * k; eyeSize = 1.05 * k;
	}
	S.eyes(THREE, head, { y: faceY, spread, face: faceZ, size: eyeSize, blush: "#e88a5a" });
	S.ink(root);
	const bobY = bob.position.y;
	const nodX = nod ? nod.rotation.x : 0;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			if (spec.kind === "mallet") {
				// (It hops on its handle : up at each step, its hands swing)
				body.position.y = Math.abs(step) * 0.035 * k;
				body.rotation.z = step * 0.06;
				for (const [i, l] of legs.entries()) l.rotation.x = (i ? step : -step) * 0.5;
			} else {
				// (Its feet go by pairs, the helve nods, the wheel turns)
				for (const [i, l] of legs.entries()) {
					if (i < 4) l.rotation.x = ((i === 0 || i === 3) ? step : -step) * 0.3;
					else l.rotation.x = step * 0.6;
				}
				bob.position.y = bobY + Math.abs(step) * 0.01 * k;
				nod.rotation.x = nodX + step * 0.12;
			}
		},
	};
}
