// The line of Rhinocorne (111 Rhinocorne, 112 Rhinoféros), in the manner of Cube World : grey blocks of rock, red eyes,
// the horn. Rhinocorne : low on four thick legs, the stone plates over its back ; Rhinoféros : upright on two legs, the
// drill of its horn, the ears, the crest, the tan belly, the heavy tail
import { v, group, block, paint, ball, oval, spike, eye, taper, scene } from "./kit_kanto.js";

export function buildRhinocorne(THREE, S, options) {
	const GREY = "#5c6894", DEEP = "#3c4470", PALE = "#8490b8", HORN = "#e4e8fc";
	const root = new THREE.Group();
	const body = group(THREE, root);
	const legs = [];
	for (const [side, front] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = group(THREE, body);
		block(S, leg, [0.19, 0.24, 0.2], DEEP, [0, 0.12, 0], [0, 0, 0], 0.3);
		for (const x of [-0.05, 0.05]) block(S, leg, [0.07, 0.07, 0.05], PALE, [x, 0.035, 0.1], [0, 0, 0], 0.3);
		leg.userData.base = [side * 0.23, 0, front > 0 ? 0.16 : -0.3];
		leg.position.set(...leg.userData.base);
		legs.push(leg);
	}
	block(S, body, [0.56, 0.36, 0.68], GREY, [0, 0.34, -0.08], [0, 0, 0], 0.36);
	block(S, body, [0.36, 0.14, 0.14], PALE, [0, 0.23, 0.22], [0, 0, 0], 0.4);
	// The plates of stone : rows over the back, overlapping
	for (let row = 0; row < 4; row++) {
		const z = 0.08 - row * 0.14;
		const xs = row % 2 ? [-0.22, -0.075, 0.075, 0.22] : [-0.17, 0, 0.17];
		for (const x of xs) {
			const y = 0.53 - Math.abs(x) * 0.34 - (row === 3 ? 0.05 : 0);
			block(S, body, [0.16, 0.09, 0.17], (row + Math.round(x * 10)) % 2 ? GREY : PALE, [x, y, z], [-0.35, 0, -x * 1.4], 0.22);
		}
	}
	// The ridge
	for (const [z, h] of [[0.02, 0.13], [-0.15, 0.15], [-0.3, 0.11]]) spike(THREE, S, body, 0.07, h, DEEP, [0, 0.55, z], [0, 1, -0.55]);
	const tail = group(THREE, body, [0, 0.35, -0.4]);
	spike(THREE, S, tail, 0.1, 0.24, DEEP, [0, 0, 0], [0, -0.1, -1]);

	const head = group(THREE, body, [0, 0.48, 0.34]);
	block(S, head, [0.42, 0.32, 0.32], GREY, [0, 0, 0], [0, 0, 0], 0.34);
	block(S, head, [0.31, 0.2, 0.24], GREY, [0, -0.07, 0.2], [0.1, 0, 0], 0.36);
	block(S, head, [0.27, 0.07, 0.2], PALE, [0, -0.19, 0.18], [0, 0, 0], 0.35);
	paint(S, head, [0.23, 0.018, 0.012], "#34303c", [0, -0.15, 0.322]);
	spike(THREE, S, head, 0.095, 0.31, HORN, [0, 0.01, 0.26], [0, 1, 0.75]);
	// The crest of the head, its frowning brows
	spike(THREE, S, head, 0.075, 0.19, PALE, [0, 0.13, 0.02], [0, 1, -0.2]);
	for (const side of [-1, 1]) {
		eye(THREE, S, head, [side * 0.135, 0.025, 0.168], { w: 0.085, h: 0.09, color: "#e43040", pupil: "#38101c", white: "#fbf8ef", yaw: side * 0.4 });
		block(S, head, [0.16, 0.06, 0.07], DEEP, [side * 0.14, 0.095, 0.155], [0, side * 0.4, side * 0.35], 0.35);
		spike(THREE, S, head, 0.065, 0.15, DEEP, [side * 0.17, 0.11, -0.07], [side * 0.7, 1, -0.4], 4, 0.6);
		paint(S, head, [0.03, 0.022, 0.012], "#34303c", [side * 0.07, -0.05, 0.325]);
	}

	return scene(S, root, options, { name: "rhinocorne", unit: 40, big: { span: 1.8, y: 0.42 } }, (step) => {
		for (let i = 0; i < 4; i++) {
			const [x, y, z] = legs[i].userData.base;
			const phase = i === 0 || i === 3 ? 1 : -1;
			legs[i].position.set(x, y + (step * phase > 0 ? 0.05 : 0), z + step * phase * 0.08);
		}
		body.position.y = step === 0 ? 0 : 0.025;
		head.rotation.z = -step * 0.06;
		tail.rotation.y = step * 0.35;
	});
}

export function buildRhinoferos(THREE, S, options) {
	const GREY = "#66729c", DEEP = "#444c78", PALE = "#8c98c0", HORN = "#e4b438", BELLY = "#c8a040";
	const root = new THREE.Group();
	const body = group(THREE, root);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = group(THREE, body);
		block(S, leg, [0.23, 0.26, 0.25], GREY, [0, 0.19, -0.01], [0, 0, 0], 0.34);
		block(S, leg, [0.23, 0.12, 0.31], DEEP, [0, 0.06, 0.04], [0, 0, 0], 0.3);
		for (const x of [-0.06, 0.06]) spike(THREE, S, leg, 0.035, 0.08, "#fbf8ef", [x, 0.045, 0.17], [0, -0.15, 1]);
		legs.push(leg);
	}
	const torso = group(THREE, body, [0, 0.48, -0.03]);
	block(S, torso, [0.55, 0.46, 0.4], GREY, [0, 0, 0], [0.12, 0, 0], 0.36);
	block(S, torso, [0.36, 0.3, 0.1], BELLY, [0, -0.075, 0.18], [0.12, 0, 0], 0.46);
	for (const y of [-0.03, -0.12]) paint(S, torso, [0.28, 0.018, 0.012], "#8c6820", [0, y, 0.237 + y * 0.12]);
	for (const x of [-1, 1]) block(S, torso, [0.22, 0.14, 0.09], PALE, [x * 0.12, 0.12, 0.19], [0.12, x * 0.2, -x * 0.15], 0.4);
	// The plates down its back
	for (let i = 0; i < 4; i++) block(S, torso, [0.3 - i * 0.03, 0.09, 0.09], DEEP, [0, 0.15 - i * 0.11, -0.2 - (i < 2 ? i : 2 - i * 0.5) * 0.012], [0.45, 0, 0], 0.25);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = group(THREE, body, [side * 0.32, 0.62, 0.0]);
		ball(S, arm, [0.11, 0.1, 0.11], PALE, [side * 0.01, 0, 0]);
		block(S, arm, [0.17, 0.25, 0.18], GREY, [side * 0.05, -0.11, 0.04], [-0.35, 0, side * 0.35], 0.38);
		block(S, arm, [0.15, 0.13, 0.17], PALE, [side * 0.09, -0.22, 0.13], [0, 0, 0], 0.35);
		for (const x of [-0.04, 0.04]) spike(THREE, S, arm, 0.028, 0.075, "#fbf8ef", [side * 0.09 + x, -0.24, 0.2], [0, -0.35, 1]);
		arms.push(arm);
	}
	const tail = group(THREE, body, [0, 0.32, -0.18]);
	const curve = taper(THREE, S, tail, [[0, 0.02, 0], [0.02, -0.12, -0.17], [0.14, -0.18, -0.36], [0.32, -0.17, -0.42]], (t) => 0.15 - t * 0.115, GREY);
	for (const t of [0.35, 0.65]) {
		const ring = S.part(new THREE.CylinderGeometry((0.15 - t * 0.115) * 1.1, (0.15 - t * 0.115) * 1.1, 0.035, 14), DEEP);
		ring.position.copy(curve.getPointAt(t));
		ring.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), curve.getTangentAt(t));
		tail.add(ring);
	}

	const head = group(THREE, body, [0, 0.86, 0.11]);
	block(S, head, [0.42, 0.31, 0.33], GREY, [0, 0, 0], [0, 0, 0], 0.34);
	block(S, head, [0.29, 0.19, 0.24], PALE, [0, -0.065, 0.2], [0.05, 0, 0], 0.36);
	block(S, head, [0.27, 0.07, 0.18], DEEP, [0, -0.18, 0.15], [0, 0, 0], 0.35);
	paint(S, head, [0.21, 0.02, 0.012], "#34303c", [0, -0.125, 0.325]);
	for (const x of [-0.07, 0.07]) spike(THREE, S, head, 0.022, 0.05, "#ffffff", [x, -0.12, 0.31], [0, -1, 0.1]);
	// The drill : the horn and its threads
	const horn = group(THREE, head, [0, 0.01, 0.28], [0.8, 0, 0]);
	spike(THREE, S, horn, 0.085, 0.3, HORN, [0, 0, 0], [0, 1, 0], 10);
	for (const [y, r] of [[0.06, 0.07], [0.13, 0.05], [0.2, 0.031]]) {
		const thread = S.part(new THREE.TorusGeometry(r, 0.01, 6, 16), "#a87818");
		thread.position.y = y;
		thread.rotation.x = Math.PI / 2 + 0.25;
		thread.userData.noInk = true;
		horn.add(thread);
	}
	spike(THREE, S, head, 0.08, 0.17, PALE, [0, 0.13, -0.01], [0, 1, -0.35]);
	for (const side of [-1, 1]) {
		eye(THREE, S, head, [side * 0.135, 0.04, 0.172], { w: 0.085, h: 0.09, color: "#e43040", pupil: "#38101c", white: "#fbf8ef", yaw: side * 0.4 });
		block(S, head, [0.16, 0.06, 0.07], DEEP, [side * 0.14, 0.112, 0.155], [0, side * 0.4, side * 0.38], 0.35);
		spike(THREE, S, head, 0.095, 0.23, PALE, [side * 0.17, 0.09, -0.05], [side * 0.75, 1, -0.2], 4, 0.45);
	}

	return scene(S, root, options, { name: "rhinoferos", unit: 38, big: { span: 1.95, y: 0.62 } }, (step) => {
		legs.forEach((leg, i) => {
			const s = step * (i ? -1 : 1);
			leg.position.set((i ? 1 : -1) * 0.19, s > 0 ? 0.055 : 0, s * 0.1);
		});
		arms.forEach((arm, i) => { arm.rotation.x = step * (i ? 1 : -1) * 0.4; });
		body.position.y = step === 0 ? 0 : 0.03;
		body.rotation.z = step * 0.03;
		tail.rotation.y = step * 0.22;
	});
}
