// Magicarpe (Magikarp), cute, in the manner of Cube World : a chubby fish of soft blocks, orange red with darker scales,
// the big blank eyes on the sides of its head, the gaping mouth ringed with cream lips, the long pale whiskers, the
// yellow crown of its dorsal fin, the yellow fins and the pale tail. It stands on its belly ; its walk : a flop, its body
// bending (the tail to one side, the head to the other) and rolling. Its character sheet for the map and a big view
import { sheet, turn, step as stepOf } from "./common.js";

const BODY = "#ea5a34";
const BODY_DEEP = "#c23a24";
const BELLY = "#f69a5c";
const FIN = "#f8d65a";
const TAIL = "#fae4a6";
const LIPS = "#fbeedc";
const MOUTH = "#9c2a2a";
const WHISKER = "#f4e2b0";

export function build(THREE, S, options = {}) {
	const P = S.PAL;
	const root = new THREE.Group();
	const body = new THREE.Group();
	body.position.y = 0.3;
	root.add(body);

	// The front : the head and the chest in one soft block
	const front = new THREE.Group();
	body.add(front);
	front.add(S.box(0.42, 0.48, 0.44, BODY, 0.42));
	const belly = S.box(0.3, 0.12, 0.34, BELLY, 0.45);
	belly.position.set(0, -0.19, 0.02);
	front.add(belly);
	// The scales : darker crescents on the sides
	for (const side of [-1, 1]) {
		for (const [y, z] of [[0.06, -0.04], [-0.06, -0.12], [-0.06, 0.02], [0.06, -0.18], [0.12, 0.08]]) {
			const scale = S.box(0.02, 0.07, 0.06, BODY_DEEP, 0.45, { flat: true });
			scale.position.set(side * 0.215, y, z);
			scale.userData.noInk = true;
			front.add(scale);
		}
	}
	// The eyes : big, white, a small black pupil (the blank stare), on the front corners of the head
	for (const side of [-1, 1]) {
		const eye = new THREE.Group();
		eye.position.set(side * 0.17, 0.08, 0.17);
		eye.rotation.y = side * 0.75;
		front.add(eye);
		const white = S.blob(0.09, 0.09, 0.03, "#ffffff", { flat: true });
		eye.add(white);
		const pupil = S.box(0.06, 0.07, 0.03, P.black, 0.5, { flat: true });
		pupil.position.set(side * 0.008, 0.0, 0.04);
		pupil.userData.noInk = true;
		eye.add(pupil);
		const glint = S.blob(0.012, 0.012, 0.006, "#ffffff", { flat: true });
		glint.position.set(-0.012, 0.018, 0.058);
		glint.userData.noInk = true;
		eye.add(glint);
	}
	// The gaping mouth : cream lips around a dark red hole
	const lips = S.part(new THREE.TorusGeometry(0.095, 0.042, 10, 20), LIPS);
	lips.position.set(0, -0.08, 0.23);
	front.add(lips);
	const hole = S.part(new THREE.CircleGeometry(0.075, 20), MOUTH, { flat: true });
	hole.position.set(0, -0.08, 0.226);
	hole.userData.noInk = true;
	front.add(hole);
	// The whiskers : from the corners of the upper lip, out and down
	for (const side of [-1, 1]) {
		const whisker = new THREE.Group();
		whisker.position.set(side * 0.1, -0.02, 0.24);
		whisker.rotation.z = side * 0.5;
		whisker.rotation.y = -side * 0.35;
		front.add(whisker);
		const root1 = S.box(0.13, 0.045, 0.045, WHISKER, 0.45);
		root1.position.x = side * 0.06;
		whisker.add(root1);
		const tip = S.box(0.045, 0.16, 0.045, WHISKER, 0.45);
		tip.position.set(side * 0.13, -0.06, 0);
		tip.rotation.z = side * 0.35;
		whisker.add(tip);
	}
	// The crown : the dorsal fin, yellow points along the back
	for (const [z, h, tilt] of [[0.1, 0.17, 0.35], [-0.01, 0.22, 0.05], [-0.13, 0.17, -0.3]]) {
		const spike = S.box(0.07, h, 0.15, FIN, 0.45);
		spike.position.set(0, 0.24 + h / 2 - 0.04, z);
		spike.rotation.x = -tilt;
		front.add(spike);
	}
	// The pectoral fins at its sides, the ventral fins under it (it stands on them)
	const fins = [];
	for (const side of [-1, 1]) {
		const fin = S.box(0.04, 0.12, 0.18, FIN, 0.45);
		fin.position.set(side * 0.24, -0.1, 0.06);
		fin.rotation.z = side * 0.7;
		front.add(fin);
		fins.push(fin);
		const ventral = S.box(0.08, 0.1, 0.12, FIN, 0.45);
		ventral.position.set(side * 0.1, -0.25, -0.06);
		ventral.rotation.x = 0.4;
		front.add(ventral);
	}
	// The back half and the tail : they bend in the flop
	const rear = new THREE.Group();
	rear.position.z = -0.16;
	body.add(rear);
	const back = S.box(0.32, 0.36, 0.22, BODY, 0.42);
	back.position.set(0, 0.0, -0.08);
	rear.add(back);
	for (const side of [-1, 1]) {
		const scale = S.box(0.02, 0.06, 0.05, BODY_DEEP, 0.45, { flat: true });
		scale.position.set(side * 0.165, 0.04, -0.12);
		scale.userData.noInk = true;
		rear.add(scale);
	}
	const tail = new THREE.Group();
	tail.position.z = -0.21;
	rear.add(tail);
	const stem = S.box(0.16, 0.18, 0.12, BODY, 0.42);
	stem.position.z = -0.02;
	tail.add(stem);
	for (const side of [-1, 1]) {
		const lobe = S.box(0.05, 0.24, 0.14, TAIL, 0.45);
		lobe.position.set(0, side * 0.09, -0.11);
		lobe.rotation.x = side * 0.6;
		tail.add(lobe);
	}
	S.ink(root);

	const views = sheet(S, "magicarpe", 44, options, { span: 1.4, y: 0.38 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// The flop : the tail swings to a side, the head to the other, the body rolls and lifts its nose
			const step = stepOf(view);
			rear.rotation.y = step * 0.45;
			tail.rotation.y = step * 0.35;
			front.rotation.y = -step * 0.12;
			body.rotation.z = step * 0.14;
			body.rotation.x = -0.1 - Math.abs(step) * 0.08;
			fins[0].rotation.z = -0.7 - step * 0.3;
			fins[1].rotation.z = 0.7 - step * 0.3;
		},
	};
}
