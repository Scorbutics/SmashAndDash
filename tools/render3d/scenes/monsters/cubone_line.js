// The line of Osselait (104 Osselait, 105 Ossatueur), in the manner of Cube World : a small brown body, a cream belly,
// the skull worn as a helmet over its big head (its horns, its dark eye holes, its snout), the bone in its hand
import { v, group, block, paint, ball, oval, spike, eye, taper, scene } from "./kit_kanto.js";

function bone(THREE, S, parent, length, k) {
	const g = group(THREE, parent);
	const shaft = S.part(new THREE.CylinderGeometry(0.034 * k, 0.034 * k, length, 10), "#f2eee0");
	g.add(shaft);
	for (const y of [-1, 1]) for (const x of [-1, 1]) ball(S, g, [0.053 * k, 0.05 * k, 0.05 * k], "#f2eee0", [x * 0.036 * k, y * length / 2, 0]);
	return g;
}

// "o" : { name, unit, big, hide, deep, belly, boneDeep, angry }
export function buildOsse(THREE, S, options, o) {
	const SKULL = "#d6dcf0", HOLE = "#4a2c18";
	const root = new THREE.Group();
	const body = group(THREE, root);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = group(THREE, body);
		block(S, foot, [0.17, 0.13, 0.23], o.hide, [0, 0.065, 0]);
		for (const x of [-0.04, 0.04]) paint(S, foot, [0.04, 0.045, 0.02], "#fbf8ef", [x, 0.035, 0.115]);
		feet.push(foot);
	}
	const torso = group(THREE, body, [0, 0.27, -0.02]);
	block(S, torso, [0.39, 0.33, 0.31], o.hide, [0, 0, 0], [0, 0, 0], 0.44);
	block(S, torso, [0.28, 0.24, 0.1], o.belly, [0, -0.025, 0.13], [0, 0, 0], 0.48);
	// The ridge of its back
	for (let i = 0; i < 3; i++) spike(THREE, S, torso, 0.045, 0.09, o.deep, [0, 0.05 - i * 0.09, -0.135], [0, 0.3, -1]);
	for (const x of [-1, 1]) paint(S, torso, [0.03, 0.2, 0.012], o.deep, [x * 0.065, -0.035, -0.156], [0, 0, x * 0.4]);
	const tail = group(THREE, body, [0, 0.19, -0.15]);
	taper(THREE, S, tail, [[0, 0, 0], [0.02, -0.06, -0.14], [0.12, -0.07, -0.26]], (t) => 0.09 - t * 0.065, o.hide);

	const arms = [];
	for (const side of [-1, 1]) {
		const arm = group(THREE, body, [side * 0.22, 0.34, 0.03]);
		block(S, arm, [0.11, 0.2, 0.12], o.hide, [side * 0.03, -0.06, 0.04], [-0.55, 0, side * 0.45]);
		ball(S, arm, [0.065, 0.065, 0.065], o.hide, [side * 0.08, -0.13, 0.1]);
		arms.push(arm);
	}
	// The bone, held in its right hand (its left side seen from the front : -x)
	const club = bone(THREE, S, arms[0], o.angry ? 0.5 : 0.4, o.angry ? 1.12 : 1);
	club.position.set(-0.13, o.angry ? -0.04 : -0.1, 0.15);
	club.rotation.set(0.35, 0, o.angry ? 0.35 : 1.15);

	const head = group(THREE, body, [0, 0.67, 0.03]);
	// The brown chin under the skull
	block(S, head, [0.34, 0.2, 0.3], o.hide, [0, -0.14, 0.02], [0, 0, 0], 0.46);
	paint(S, head, [0.09, 0.016, 0.014], HOLE, [0, -0.17, 0.172]);
	// The skull : the helmet, its snout
	block(S, head, [0.54, 0.36, 0.44], SKULL, [0, 0.05, -0.015], [0, 0, 0], 0.4);
	block(S, head, [0.27, 0.2, 0.23], SKULL, [0, -0.065, 0.2], [0.12, 0, 0], 0.4);
	for (const x of [-1, 1]) {
		oval(S, head, [0.022, 0.016, 0.012], HOLE, [x * 0.05, -0.04, 0.325]);
		// The teeth of the skull
		spike(THREE, S, head, 0.028, 0.065, SKULL, [x * 0.09, -0.14, 0.28], [0, -1, 0.1]);
		// The eye holes, the eyes deep in them
		const socket = group(THREE, head, [x * 0.155, 0.05, 0.207], [0, x * 0.36, 0]);
		oval(S, socket, [0.082, o.angry ? 0.072 : 0.092, 0.018], HOLE, [0, 0, 0]);
		paint(S, socket, [0.05, o.angry ? 0.06 : 0.08, 0.02], "#18100c", [-x * 0.008, -0.008, 0.014]);
		paint(S, socket, [0.024, 0.028, 0.016], "#ffffff", [-x * 0.008 - 0.01, 0.014, 0.026]);
		// The brow of the skull
		block(S, head, [0.19, 0.06, 0.07], SKULL, [x * 0.14, o.angry ? 0.122 : 0.158, 0.2], [0, x * 0.34, x * (o.angry ? 0.42 : 0.08)]);
		// The horns at the corners of the skull
		spike(THREE, S, head, o.angry ? 0.085 : 0.09, o.angry ? 0.21 : 0.17, SKULL, [x * 0.19, 0.18, -0.03], [x * (o.angry ? 0.85 : 0.5), 1, -0.15], 4, 0.7);
	}
	if (o.angry) spike(THREE, S, head, 0.06, 0.14, SKULL, [0, 0.2, -0.17], [0, 0.55, -1], 4, 0.7);
	// A crack on the top and the back of the skull
	paint(S, head, [0.016, 0.012, 0.14], "#a8a498", [0.04, 0.231, 0.0], [0, 0.4, 0]);
	paint(S, head, [0.32, 0.018, 0.012], "#b8b4a8", [0, -0.06, -0.236]);

	return scene(S, root, options, o, (step) => {
		feet.forEach((foot, i) => {
			const s = step * (i ? -1 : 1);
			foot.position.set((i ? 1 : -1) * 0.13, s > 0 ? 0.05 : 0, 0.03 + s * 0.095);
		});
		arms.forEach((arm, i) => { arm.rotation.x = step * (i ? 1 : -1) * 0.45; });
		body.position.y = step === 0 ? 0 : 0.035;
		head.rotation.z = -step * 0.07;
		tail.rotation.y = step * 0.25;
	});
}
