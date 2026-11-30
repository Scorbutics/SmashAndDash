// The line of Psykokwak (54 Psykokwak, 55 Akwakwak), in the manner of Cube World : two ducks standing. Psykokwak : round,
// yellow, a huge head with three black hairs, the blank stare, the wide cream bill, its hands raised to its aching head.
// Akwakwak : tall, blue, the swept crest, the red gem on its forehead, the sharp eyes, webbed hands, a long tail
import { block, decal, spike, plate, scene } from "./water_parts.js";

export function psyduck(THREE, S, options) {
	const Y = "#f6c93c";
	const BILL = "#f8e6b0";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		foot.position.set(side * 0.13, 0, 0.04);
		block(S, foot, 0.17, 0.07, 0.24, BILL, 0, 0.035, 0.03);
		body.add(foot);
		feet.push(foot);
	}
	block(S, body, 0.42, 0.34, 0.34, Y, 0, 0.23, 0);
	spike(THREE, S, body, 0.09, 0.2, Y, [0, 0.16, -0.15], [0, 0.35, -1]);
	const head = new THREE.Group();
	head.position.y = 0.62;
	body.add(head);
	block(S, head, 0.6, 0.48, 0.48, Y, 0, 0, 0, 0.45);
	// The three hairs
	for (const [x, tilt] of [[-0.05, 0.55], [0, 0], [0.05, -0.55]]) {
		const hair = new THREE.Group();
		hair.position.set(x, 0.22, 0);
		hair.rotation.z = tilt;
		block(S, hair, 0.035, 0.2, 0.035, "#2c2a26", 0, 0.09, 0);
		head.add(hair);
	}
	// The blank stare : white eyes, small pupils
	for (const side of [-1, 1]) {
		decal(S, head, 0.17, 0.17, 0.03, "#ffffff", side * 0.15, 0.04, 0.236, 0.5);
		decal(S, head, 0.055, 0.065, 0.03, "#2c2a26", side * 0.14, 0.035, 0.252);
	}
	// The bill : wide and flat, the line of the mouth
	block(S, head, 0.38, 0.09, 0.24, BILL, 0, -0.1, 0.28, 0.48);
	block(S, head, 0.3, 0.06, 0.18, "#e8cd88", 0, -0.17, 0.25, 0.45);
	for (const side of [-1, 1]) decal(S, head, 0.025, 0.012, 0.025, "#8a6a30", side * 0.05, -0.058, 0.35);
	// The hands on the head
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.23, 0.3, 0.05);
		const upper = block(S, arm, 0.1, 0.24, 0.11, Y, side * 0.07, 0.07, 0.0);
		upper.rotation.z = -side * 0.7;
		block(S, arm, 0.12, 0.13, 0.13, Y, side * 0.12, 0.2, 0.03);
		body.add(arm);
		arms.push(arm);
	}
	return scene(S, root, options, { name: "psykokwak", unit: 34, big: { span: 1.4, y: 0.5 } }, (step) => {
		feet[0].position.z = 0.04 + step * 0.09;
		feet[1].position.z = 0.04 - step * 0.09;
		body.position.y = step === 0 ? 0 : 0.035;
		feet[0].position.y = step < 0 ? 0.02 : (step > 0 ? -0.035 : 0);
		feet[1].position.y = step > 0 ? 0.02 : (step < 0 ? -0.035 : 0);
		body.rotation.z = step * 0.09;
		head.rotation.z = -step * 0.14;
		arms[0].position.y = 0.3 + step * 0.03;
		arms[1].position.y = 0.3 - step * 0.03;
	});
}

export function golduck(THREE, S, options) {
	const B = "#1a72f0";
	const DEEP = "#35619f";
	const BILL = "#f6dc78";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.13, 0, 0);
		block(S, leg, 0.12, 0.26, 0.14, B, 0, 0.17, -0.01);
		block(S, leg, 0.17, 0.07, 0.25, B, 0, 0.035, 0.06);
		for (const x of [-0.055, 0, 0.055]) decal(S, leg, 0.03, 0.035, 0.035, "#f4f0e0", x, 0.035, 0.19);
		body.add(leg);
		legs.push(leg);
	}
	block(S, body, 0.36, 0.38, 0.28, B, 0, 0.45, 0);
	const tail = new THREE.Group();
	tail.position.set(0, 0.34, -0.12);
	body.add(tail);
	const t1 = block(S, tail, 0.15, 0.14, 0.28, B, 0, -0.04, -0.1);
	t1.rotation.x = -0.4;
	spike(THREE, S, tail, 0.075, 0.3, B, [0, -0.1, -0.2], [0, 0.1, -1]);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.2, 0.57, 0);
		const upper = block(S, arm, 0.1, 0.28, 0.11, B, side * 0.07, -0.1, 0.02);
		upper.rotation.z = side * 0.55;
		block(S, arm, 0.14, 0.13, 0.12, B, side * 0.16, -0.25, 0.04);
		for (const x of [-0.045, 0.02]) spike(THREE, S, arm, 0.025, 0.09, "#f4f0e0", [side * 0.16 + x, -0.29, 0.07], [x, -1, 0.5]);
		body.add(arm);
		arms.push(arm);
	}
	const head = new THREE.Group();
	head.position.y = 0.87;
	body.add(head);
	block(S, head, 0.46, 0.38, 0.4, B, 0, 0, 0, 0.45);
	// The bill : long and flat
	block(S, head, 0.27, 0.08, 0.28, BILL, 0, -0.09, 0.27, 0.48);
	block(S, head, 0.21, 0.05, 0.2, "#e0b94e", 0, -0.15, 0.23, 0.45);
	// The eyes : narrow, red, under a heavy line
	for (const side of [-1, 1]) {
		decal(S, head, 0.12, 0.1, 0.03, "#ffffff", side * 0.13, 0.025, 0.196);
		decal(S, head, 0.055, 0.09, 0.03, "#c4253c", side * 0.115, 0.022, 0.212);
		const brow = decal(S, head, 0.15, 0.035, 0.03, "#23385e", side * 0.13, 0.09, 0.212);
		brow.rotation.z = side * 0.3;
	}
	// The gem
	const gem = S.blob(0.05, 0.06, 0.035, "#ee3650");
	gem.position.set(0, 0.13, 0.2);
	head.add(gem);
	// The crest : long points swept back and up
	for (const [x, y, dx, dy, len] of [[0, 0.14, 0, 0.8, 0.34], [-0.15, 0.11, -0.55, 0.55, 0.3], [0.15, 0.11, 0.55, 0.55, 0.3], [-0.19, -0.02, -0.8, 0.15, 0.22], [0.19, -0.02, 0.8, 0.15, 0.22]]) {
		spike(THREE, S, head, 0.075, len, B, [x, y, -0.06], [dx, dy, -0.55], { sides: 5 });
	}
	decal(S, head, 0.06, 0.02, 0.2, DEEP, 0, 0.188, -0.02);
	return scene(S, root, options, { name: "akwakwak", unit: 35, big: { span: 1.8, y: 0.65 } }, (step) => {
		legs[0].position.z = step * 0.11;
		legs[1].position.z = -step * 0.11;
		legs[0].position.y = step < 0 ? 0.02 : (step > 0 ? -0.035 : 0);
		legs[1].position.y = step > 0 ? 0.02 : (step < 0 ? -0.035 : 0);
		arms[0].rotation.x = step * 0.45;
		arms[1].rotation.x = -step * 0.45;
		body.position.y = step === 0 ? 0 : 0.035;
		tail.rotation.y = step * 0.35;
		head.rotation.z = -step * 0.05;
	});
}
