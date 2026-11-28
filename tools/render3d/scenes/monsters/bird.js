// The birds of the line of Roucool (16 Roucool, 17 Roucoups, 18 Roucarnage), in the manner of Cube World : a soft round
// body, a big head, big eyes low on the face and the black stripe behind them, a grey beak, the cream face and belly, the
// folded wings at its sides, the crest and the tail of each species (feathers : soft blocks), pink feet. The walk : hops,
// the wings flapping open. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { brown, cream, beak, feet }, body: [w, h, d, y], head: [w, h, d, y, z], leg, wing: [h, d, y],
//   crest: [feathers], plumes: [{ points, size: [w, h], color }], tail: [feathers], tailAt: [y, z], flap, eyes }, a feather [x, y, z, w, h, d, colour, rx, ry, rz]
import { turn, step as stepOf } from "./common.js";

function feathers(S, group, list) {
	for (const [x, y, z, w, h, d, color, rx = 0, ry = 0, rz = 0] of list) {
		const feather = S.box(w, h, d, color, 0.42);
		feather.position.set(x, y, z);
		feather.rotation.set(rx, ry, rz);
		group.add(feather);
	}
}

// A plume : soft blocks joined from a point to the next ([x, y, z] in the group), w x h thick
function plume(THREE, S, group, { points, size: [w, h], color }) {
	for (let i = 0; i + 1 < points.length; i++) {
		const a = new THREE.Vector3(...points[i]), b = new THREE.Vector3(...points[i + 1]);
		const length = a.distanceTo(b) + h * 0.8;
		const piece = S.box(w * (1 - i * 0.12), h, length, color, 0.45);
		piece.position.copy(a.clone().add(b).multiplyScalar(0.5));
		piece.quaternion.setFromUnitVectors(new THREE.Vector3(0, 0, 1), b.clone().sub(a).normalize());
		group.add(piece);
	}
}

export function buildBird(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const [bw, bh, bd, by] = spec.body;

	// The feet : pink, three toes forward, a short leg
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		const leg = S.box(0.06, spec.leg, 0.06, C.feet, 0.4);
		leg.position.y = spec.leg / 2;
		foot.add(leg);
		for (const angle of [-0.45, 0, 0.45]) {
			const toe = S.box(0.045, 0.04, 0.12, C.feet, 0.4);
			toe.position.set(Math.sin(angle) * 0.04, 0.02, 0.04 + Math.cos(angle) * 0.02);
			toe.rotation.y = angle;
			foot.add(toe);
		}
		foot.position.set(side * bw * 0.22, 0, 0.02);
		body.add(foot);
		feet.push(foot);
	}
	// The body : brown, the cream belly
	const torso = new THREE.Group();
	torso.position.y = by;
	body.add(torso);
	torso.add(S.box(bw, bh, bd, C.brown, 0.48));
	const belly = S.box(bw * 0.66, bh * 0.72, 0.08, C.cream, 0.45);
	belly.position.set(0, -bh * 0.08, bd / 2 - 0.02);
	torso.add(belly);
	// The wings : folded at its sides, their cream tips ; they open from the shoulder
	const [wh, wd, wy] = spec.wing;
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		// (Tucked : the blade narrows down and back, its tip out behind)
		const blade = S.box(0.08, wh, wd, C.brown, 0.48);
		blade.position.set(side * 0.02, -wh / 2 + 0.04, -0.04);
		blade.rotation.x = 0.22;
		blade.scale.z = 0.9;
		wing.add(blade);
		const tip = S.box(0.07, wh * 0.36, wd * 0.5, C.wingTip ?? C.cream, 0.45);
		tip.position.set(side * 0.03, -wh * 0.78 + 0.04, -wd * 0.42);
		tip.rotation.x = 0.6;
		wing.add(tip);
		wing.position.set(side * (bw / 2 - 0.01), wy, 0);
		body.add(wing);
		wings.push(wing);
	}
	// The tail : its feathers fanned behind
	const tail = new THREE.Group();
	tail.position.set(0, spec.tailAt[0], spec.tailAt[1]);
	feathers(S, tail, spec.tail);
	body.add(tail);
	// The head : big, the cream face, the eyes and the black stripe behind them, the beak, the crest
	const [hw, hh, hd, hy, hz] = spec.head;
	const head = new THREE.Group();
	head.position.set(0, hy, hz);
	body.add(head);
	head.add(S.box(hw, hh, hd, C.brown, 0.46));
	const face = S.box(hw * 0.84, hh * 0.62, 0.1, C.cream, 0.45);
	face.position.set(0, -hh * 0.14, hd / 2 - 0.035);
	head.add(face);
	const e = spec.eyes ?? {};
	const eyeY = e.y ?? -0.03, spread = e.spread ?? hw * 0.25, faceZ = hd / 2 + 0.025;
	S.eyes(THREE, head, { y: eyeY, spread, face: faceZ, size: e.size ?? 1.1, blush: null });
	for (const side of [-1, 1]) {
		// (The stripe : from the corner of the eye along the side of the head)
		const back = S.box(0.02, 0.045 * (e.size ?? 1.1), hd * 0.42, S.PAL.black, 0.4, { flat: true });
		back.position.set(side * (hw / 2 - 0.012), eyeY + 0.01, hd * 0.2);
		back.rotation.x = -0.12;
		back.userData.noInk = true;
		head.add(back);
	}
	const beak = new THREE.Group();
	const upper = S.box(0.1, 0.07, 0.1, C.beak, 0.4);
	beak.add(upper);
	const hook = S.box(0.05, 0.06, 0.05, C.beak, 0.4);
	hook.position.set(0, -0.03, 0.05);
	hook.rotation.x = 0.4;
	beak.add(hook);
	beak.position.set(0, eyeY - 0.08, hd / 2 + 0.04);
	head.add(beak);
	const crest = new THREE.Group();
	crest.position.set(0, hh / 2, 0);
	feathers(S, crest, spec.crest);
	head.add(crest);
	for (const p of spec.plumes ?? []) plume(THREE, S, crest, p);
	S.ink(root);

	return {
		root,
		pose(view) {
			turn(S, root, view);
			// The hop : the feet apart, the body squashed down and the wings flapping open, the tail up
			const step = stepOf(view);
			const hop = step === 0 ? 0 : 1;
			feet[0].position.z = 0.02 + step * 0.05;
			feet[1].position.z = 0.02 - step * 0.05;
			torso.scale.set(1 + hop * 0.04, 1 - hop * 0.05, 1);
			for (const [i, wing] of wings.entries()) {
				const side = i === 0 ? -1 : 1;
				wing.rotation.z = side * (hop * (spec.flap ?? 1.1) * (step > 0 ? 1 : 0.7));
				wing.rotation.x = -hop * 0.15;
			}
			tail.rotation.x = -hop * 0.2;
			head.position.y = spec.head[3] - hop * 0.02;
			head.rotation.z = -step * 0.05;
			head.rotation.x = hop * 0.06;
		},
	};
}
