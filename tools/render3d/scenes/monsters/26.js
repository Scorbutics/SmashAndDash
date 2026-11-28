// Raichu, the evolution of Pikachu (25.js) in the same hand, in the manner of Cube World : orange, a rounder body and its
// cream belly, the big ears brown outside, yellow inside, their tips curled out, the yellow cheeks, brown paws and feet,
// the long thin dark tail ending in a yellow lightning bolt
import { sheet, turn, step as stepOf } from "./common.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const P = S.PAL;
	const orange = "#f09a2c", cream = "#f8e2a6", brown = "#8a5226", inner = "#f8d44c", dark = "#3a2a22";

	const feet = [];
	for (const side of [-1, 1]) {
		const foot = S.box(0.15, 0.09, 0.19, brown, 0.45);
		foot.position.set(side * 0.12, 0.045, 0.03);
		body.add(foot);
		feet.push(foot);
	}
	const torso = S.box(0.44, 0.36, 0.36, orange, 0.42);
	torso.position.y = 0.24;
	body.add(torso);
	const belly = S.box(0.3, 0.26, 0.06, cream, 0.5);
	belly.position.set(0, 0.22, 0.165);
	belly.userData.noInk = true;
	body.add(belly);
	const paws = [];
	for (const side of [-1, 1]) {
		const paw = S.box(0.1, 0.1, 0.1, brown, 0.5);
		paw.position.set(side * 0.18, 0.27, 0.18);
		body.add(paw);
		paws.push(paw);
	}
	const head = new THREE.Group();
	head.position.y = 0.66;
	body.add(head);
	head.add(S.box(0.64, 0.5, 0.5, orange, 0.36));
	// The ears : big, brown outside, yellow inside, out and back, their tips curled outwards
	for (const side of [-1, 1]) {
		const ear = new THREE.Group();
		const base = S.box(0.17, 0.3, 0.09, brown, 0.45);
		base.position.y = 0.15;
		ear.add(base);
		const top = S.box(0.12, 0.14, 0.08, brown, 0.45);
		top.position.set(0, 0.34, 0);
		ear.add(top);
		const lining = S.box(0.1, 0.24, 0.02, inner, 0.45, { flat: true });
		lining.position.set(0, 0.14, 0.05);
		lining.userData.noInk = true;
		ear.add(lining);
		// (the curl : a ring rolled out at the tip)
		const curl = S.part(new THREE.TorusGeometry(0.055, 0.032, 8, 20, Math.PI * 1.4), brown);
		curl.position.set(side * 0.05, 0.42, 0);
		curl.rotation.z = -0.5;
		curl.rotation.y = side > 0 ? 0 : Math.PI;
		ear.add(curl);
		ear.position.set(side * 0.21, 0.22, -0.04);
		ear.rotation.z = -side * 0.55;
		ear.rotation.x = -0.12;
		head.add(ear);
	}
	S.eyes(THREE, head, { y: 0.0, spread: 0.13, face: 0.255, size: 1.2, blush: null });
	// The yellow cheeks, the little nose and the smile
	for (const side of [-1, 1]) {
		const cheek = S.box(0.12, 0.1, 0.04, "#fce640", 0.5, { flat: true });
		cheek.position.set(side * 0.235, -0.1, 0.235);
		cheek.userData.noInk = true;
		head.add(cheek);
	}
	const nose = S.box(0.025, 0.018, 0.02, P.black, 0.4, { flat: true });
	nose.position.set(0, -0.06, 0.255);
	nose.userData.noInk = true;
	head.add(nose);
	const mouth = S.box(0.07, 0.02, 0.02, brown, 0.4, { flat: true });
	mouth.position.set(0, -0.11, 0.255);
	mouth.userData.noInk = true;
	head.add(mouth);
	// The tail : long and thin, dark, rising behind in a curve, the lightning bolt at its end
	const tail = new THREE.Group();
	tail.position.set(0, 0.14, -0.17);
	body.add(tail);
	const curve = new THREE.CatmullRomCurve3([[0, 0, 0], [0, -0.04, -0.14], [0.02, 0.02, -0.3], [0.04, 0.16, -0.42], [0.06, 0.34, -0.46]].map(([x, y, z]) => new THREE.Vector3(x, y, z)));
	tail.add(S.part(new THREE.TubeGeometry(curve, 40, 0.025, 8, false), dark));
	const bolt = new THREE.Group();
	for (const [y, z, w, h, angle] of [[0, 0, 0.12, 0.12, 0.4], [0.1, 0.02, 0.1, 0.16, -0.7], [0.22, -0.02, 0.2, 0.2, 0.5]]) {
		const piece = S.box(0.06, h, w, P.yellow, 0.35);
		piece.position.set(0, y, z);
		piece.rotation.x = angle;
		bolt.add(piece);
	}
	bolt.position.copy(curve.getPoint(1));
	bolt.position.y += 0.03;
	tail.add(bolt);
	S.ink(root);

	const views = sheet(S, "raichu", 37, options, { span: 1.6, y: 0.55 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// The walk : a hop, the feet in turn, the tail sways
			const step = stepOf(view);
			feet[0].position.z = 0.03 + step * 0.08;
			feet[1].position.z = 0.03 - step * 0.08;
			paws[0].position.y = 0.27 + step * 0.03;
			paws[1].position.y = 0.27 - step * 0.03;
			body.position.y = step === 0 ? 0 : 0.04;
			head.rotation.z = -step * 0.05;
			tail.rotation.y = step * 0.15;
		},
	};
}
