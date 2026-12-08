// The line of Gommine (2004 Gommine, 2005 Gommaraud) : a rodent made of an eraser. Its body a soft rubber block, the head a
// rounder one in front, round ears, a small pink nose, ink whiskers ; a white streak down its back (the blank it gnaws in the
// drawings) ; its tail a short flat stub of rubber. The second one is the eraser of two colours, pink in front and blue
// behind, a scruffy tuft. It scurries. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { front, back, streak, ear, nose, eye, whisker, feet }, body: [w, h, d, y], head: [w, h, d, y, z],
//   ears, tail: [w, h, d], tuft, eyes }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildEraser(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const [bw, bh, bd, by] = spec.body;

	// The legs : four short stubs
	const legs = [];
	for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = S.box(0.08, by + 0.02, 0.09, C.feet, 0.4);
		leg.position.set(x * bw * 0.3, (by + 0.02) / 2, z * bd * 0.28);
		body.add(leg);
		legs.push(leg);
	}
	// The block : the colour of the front, the back half of its own colour, the streak along its top
	const torso = new THREE.Group();
	torso.position.y = by + bh / 2;
	body.add(torso);
	const front = S.box(bw, bh, bd * (C.back ? 0.55 : 1), C.front, 0.32);
	front.position.z = C.back ? bd * 0.225 : 0;
	torso.add(front);
	if (C.back) {
		const back = S.box(bw * 0.98, bh * 0.98, bd * 0.47, C.back, 0.32);
		back.position.z = -bd * 0.26;
		torso.add(back);
	}
	const streak = S.box(bw * 0.3, 0.03, bd * 0.84, C.streak, 0.4, { flat: true });
	streak.position.set(0, bh / 2 + 0.005, -bd * 0.02);
	streak.userData.noInk = true;
	torso.add(streak);
	// The tail : a flat stub of rubber
	const [tw, th, td] = spec.tail;
	const tail = S.box(tw, th, td, C.back ?? C.front, 0.35);
	tail.position.set(0, by + bh * 0.3, -bd / 2 - td * 0.4);
	tail.rotation.x = -0.35;
	body.add(tail);
	// The head
	const [hw, hh, hd, hy, hz] = spec.head;
	const head = new THREE.Group();
	head.position.set(0, hy, hz);
	body.add(head);
	head.add(S.box(hw, hh, hd, C.front, 0.42));
	for (const side of [-1, 1]) {
		const ear = new THREE.Group();
		ear.add(S.blob(spec.ears, spec.ears, 0.035, C.front));
		const inner = S.blob(spec.ears * 0.62, spec.ears * 0.62, 0.02, C.ear);
		inner.position.z = 0.02;
		ear.add(inner);
		ear.position.set(side * hw * 0.36, hh * 0.5 + spec.ears * 0.5, -hd * 0.1);
		ear.rotation.z = -side * 0.25;
		head.add(ear);
	}
	const e = spec.eyes ?? {};
	S.eyes(THREE, head, { y: e.y ?? 0.03, spread: e.spread ?? hw * 0.24, face: hd / 2 + 0.01, size: e.size ?? 0.85, blush: null });
	const nose = S.blob(0.035, 0.028, 0.03, C.nose);
	nose.position.set(0, -hh * 0.12, hd / 2 + 0.02);
	head.add(nose);
	for (const side of [-1, 1]) {
		for (const k of [0, 1]) {
			stroke(THREE, S, head, { points: [[side * 0.05, -hh * 0.14 - k * 0.025, hd / 2], [side * 0.13, -hh * 0.12 - k * 0.04, hd / 2 - 0.01], [side * 0.2, -hh * 0.1 - k * 0.06, hd / 2 - 0.03]], width: 0.014, thick: 0.01, color: C.whisker, taper: 0.5 });
		}
	}
	if (spec.tuft) {
		for (const [dx, lean] of [[-0.04, -0.3], [0, 0], [0.04, 0.3]]) {
			stroke(THREE, S, head, { points: [[dx, hh / 2 - 0.01, 0.02], [dx + lean * 0.04, hh / 2 + 0.06, 0.0], [dx + lean * 0.08, hh / 2 + 0.1, -0.04]], width: 0.05, thick: 0.03, color: C.back ?? C.front, tip: C.whisker, taper: 0.3 });
		}
	}
	S.ink(root);

	return {
		root,
		pose(view) {
			turn(S, root, view);
			// The scurry : the legs in pairs, the block bobbing, the tail wagging
			const step = stepOf(view);
			legs[0].position.z = bd * 0.28 + step * 0.04;
			legs[3].position.z = -bd * 0.28 + step * 0.04;
			legs[1].position.z = bd * 0.28 - step * 0.04;
			legs[2].position.z = -bd * 0.28 - step * 0.04;
			torso.position.y = by + bh / 2 + Math.abs(step) * 0.015;
			head.position.y = hy + Math.abs(step) * 0.02;
			tail.rotation.y = step * 0.3;
		},
	};
}
