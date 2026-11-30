// Kangourex (Kangaskhan), in the manner of Cube World : a big brown mother on two heavy legs, the dark plate of its head
// over its brow, the tan ears, the plates of its chest, the thick arms, the heavy tail on the ground ; its young in the
// pouch of its belly, its little head out. Its character sheet for the map (8 directions, the walk) and a big view
import { v, group, block, paint, ball, oval, spike, eye, taper, scene } from "./kit_kanto.js";

const FUR = "#883020", DEEP = "#581810", PLATE = "#34304c", TAN = "#e4a428", PALE = "#f4d48c", JOEY = "#6c507c";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = group(THREE, root);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = group(THREE, body);
		block(S, leg, [0.23, 0.28, 0.27], FUR, [0, 0.2, -0.02]);
		block(S, leg, [0.21, 0.12, 0.33], DEEP, [0, 0.06, 0.05]);
		for (const x of [-0.055, 0.055]) spike(THREE, S, leg, 0.032, 0.075, "#fbf8ef", [x, 0.045, 0.2], [0, -0.15, 1]);
		legs.push(leg);
	}
	const torso = group(THREE, body, [0, 0.5, -0.04]);
	block(S, torso, [0.54, 0.5, 0.39], FUR, [0, 0, 0], [0.1, 0, 0], 0.44);
	for (const x of [-1, 1]) block(S, torso, [0.22, 0.14, 0.09], DEEP, [x * 0.115, 0.12, 0.18], [0.1, x * 0.2, -x * 0.15], 0.45);
	// The ridge of its back
	for (let i = 0; i < 3; i++) paint(S, torso, [0.2 - i * 0.04, 0.03, 0.012], DEEP, [0, 0.08 - i * 0.09, -0.2], [0.1, 0, 0]);
	// The pouch and the young in it
	block(S, torso, [0.4, 0.22, 0.17], TAN, [0, -0.14, 0.19], [0, 0, 0], 0.46);
	paint(S, torso, [0.28, 0.025, 0.07], "#8c5c10", [0, -0.032, 0.22]);
	const joey = group(THREE, torso, [0, 0.025, 0.285]);
	joey.scale.setScalar(1.15);
	block(S, joey, [0.2, 0.16, 0.15], JOEY, [0, 0, 0], [0, 0, 0], 0.46);
	block(S, joey, [0.11, 0.07, 0.07], "#b498bc", [0, -0.035, 0.065], [0, 0, 0], 0.46);
	for (const x of [-1, 1]) {
		eye(THREE, S, joey, [x * 0.052, 0.018, 0.078], { w: 0.035, h: 0.05, color: "#18101c", yaw: x * 0.3 });
		spike(THREE, S, joey, 0.045, 0.11, JOEY, [x * 0.075, 0.055, -0.01], [x * 0.7, 1, 0], 4, 0.5);
	}
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = group(THREE, body, [side * 0.31, 0.64, 0.0]);
		block(S, arm, [0.17, 0.26, 0.18], FUR, [side * 0.045, -0.09, 0.05], [-0.45, 0, side * 0.38]);
		block(S, arm, [0.14, 0.13, 0.19], FUR, [side * 0.075, -0.2, 0.15]);
		for (const x of [-0.035, 0.035]) spike(THREE, S, arm, 0.027, 0.075, "#fbf8ef", [side * 0.075 + x, -0.22, 0.23], [0, -0.35, 1]);
		arms.push(arm);
	}
	const tail = group(THREE, body, [0, 0.32, -0.19]);
	taper(THREE, S, tail, [[0, 0.02, 0], [0.03, -0.13, -0.19], [0.17, -0.19, -0.37], [0.36, -0.17, -0.41]], (t) => 0.15 - t * 0.115, FUR);

	const head = group(THREE, body, [0, 0.9, 0.06]);
	block(S, head, [0.42, 0.33, 0.36], FUR, [0, 0, 0], [0, 0, 0], 0.44);
	block(S, head, [0.27, 0.17, 0.2], FUR, [0, -0.075, 0.17], [0, 0, 0], 0.44);
	// The dark plate : over the top and the back of the head, its crest
	block(S, head, [0.45, 0.19, 0.38], PLATE, [0, 0.11, -0.035], [-0.06, 0, 0], 0.45);
	block(S, head, [0.35, 0.18, 0.15], PLATE, [0, 0.0, -0.15], [0, 0, 0], 0.45);
	spike(THREE, S, head, 0.095, 0.17, PLATE, [0, 0.17, 0.04], [0, 1, 0.3], 4, 0.6);
	paint(S, head, [0.05, 0.035, 0.015], "#3c1c14", [0, -0.035, 0.272]);
	paint(S, head, [0.14, 0.018, 0.012], "#3c1c14", [0, -0.115, 0.272]);
	for (const side of [-1, 1]) {
		eye(THREE, S, head, [side * 0.125, 0.005, 0.178], { w: 0.075, h: 0.085, color: "#c82830", pupil: "#28080c", white: "#fbf8ef", yaw: side * 0.4 });
		// The ears : tan, out at the sides
		const ear = group(THREE, head, [side * 0.2, 0.08, -0.04], [0, side * 0.25, -side * 1.05]);
		spike(THREE, S, ear, 0.1, 0.25, TAN, [0, 0, 0], [0, 1, 0], 4, 0.45);
		spike(THREE, S, ear, 0.055, 0.15, PALE, [0, 0.02, 0.03], [0, 1, 0], 4, 0.25);
	}

	return scene(S, root, options, { name: "kangourex", unit: 38, big: { span: 1.95, y: 0.62 } }, (step) => {
		legs.forEach((leg, i) => {
			const s = step * (i ? -1 : 1);
			leg.position.set((i ? 1 : -1) * 0.18, s > 0 ? 0.055 : 0, s * 0.1);
		});
		arms.forEach((arm, i) => { arm.rotation.x = step * (i ? 1 : -1) * 0.35; });
		body.position.y = step === 0 ? 0 : 0.035;
		body.rotation.z = step * 0.03;
		joey.rotation.z = -step * 0.2;
		tail.rotation.y = step * 0.22;
	});
}
