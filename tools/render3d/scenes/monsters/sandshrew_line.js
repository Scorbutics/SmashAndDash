// The pangolins of the line of Sabelette (27 Sabelette, 28 Sablaireau), in the manner of Cube World : a soft sandy
// block standing on two stubby feet, a cream belly, big eyes, pointed ears, claws. Sabelette : the bricks of its hide on
// its head and back, a thick tail ; Sablaireau : the mane of brown spikes on its head and back, the long white claws
import { v, group, block, paint, ball, spike, eye, taper, scene } from "./kit_kanto.js";

export function buildSabelette(THREE, S, options) {
	const HIDE = "#e8ac24", LINE = "#a8701c", CREAM = "#fbeab8";
	const root = new THREE.Group();
	const body = group(THREE, root);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = group(THREE, body, [side * 0.14, 0, 0.04]);
		block(S, foot, [0.16, 0.11, 0.22], HIDE, [0, 0.055, 0]);
		for (const x of [-0.04, 0.04]) spike(THREE, S, foot, 0.025, 0.07, "#fbf8ef", [x, 0.04, 0.1], [0, -0.2, 1]);
		feet.push(foot);
	}
	const torso = group(THREE, body, [0, 0.27, -0.02]);
	block(S, torso, [0.44, 0.36, 0.36], HIDE, [0, 0, 0], [0, 0, 0], 0.3);
	block(S, torso, [0.32, 0.27, 0.1], CREAM, [0, -0.02, 0.15], [0, 0, 0], 0.48);
	// The bricks of the back and of the flanks (on the flat of the faces)
	for (const y of [0.075, -0.02]) paint(S, torso, [0.25, 0.018, 0.012], LINE, [0, y, -0.181]);
	for (const [x, y] of [[-0.06, 0.028], [0.06, 0.028], [0, -0.065], [0, 0.115]]) paint(S, torso, [0.018, 0.08, 0.012], LINE, [x, y, -0.181]);
	for (const side of [-1, 1]) {
		for (const y of [0.05, -0.04]) paint(S, torso, [0.012, 0.018, 0.15], LINE, [side * 0.221, y, -0.03]);
		paint(S, torso, [0.012, 0.08, 0.018], LINE, [side * 0.221, 0.005, -0.03]);
	}
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = group(THREE, body, [side * 0.22, 0.33, 0.1]);
		block(S, arm, [0.11, 0.18, 0.12], HIDE, [side * 0.02, -0.04, 0.03], [-0.5, 0, side * 0.35]);
		for (const x of [-0.025, 0.03]) spike(THREE, S, arm, 0.025, 0.09, "#fbf8ef", [side * 0.04 + x, -0.12, 0.08], [0, -0.6, 0.8]);
		arms.push(arm);
	}
	const head = group(THREE, body, [0, 0.65, 0.05]);
	block(S, head, [0.52, 0.4, 0.42], HIDE, [0, 0, 0], [0, 0, 0], 0.3);
	block(S, head, [0.28, 0.16, 0.14], CREAM, [0, -0.11, 0.18], [0, 0, 0], 0.48);
	paint(S, head, [0.05, 0.032, 0.02], "#4a3020", [0, -0.07, 0.255]);
	paint(S, head, [0.09, 0.016, 0.02], "#7a4a28", [0, -0.14, 0.252]);
	for (const side of [-1, 1]) {
		eye(THREE, S, head, [side * 0.15, 0.0, 0.218], { w: 0.1, h: 0.13, color: "#1c2c3c", yaw: side * 0.3 });
		paint(S, head, [0.07, 0.035, 0.02], "#2c9cc0", [side * 0.158, -0.04, 0.242], [0, side * 0.3, 0]);
		spike(THREE, S, head, 0.085, 0.2, HIDE, [side * 0.18, 0.14, -0.02], [side * 0.6, 1, -0.2], 4, 0.55);
		spike(THREE, S, head, 0.04, 0.1, LINE, [side * 0.19, 0.17, 0.015], [side * 0.6, 1, -0.2], 4, 0.3);
	}
	// The bricks of the head : on its top and back
	for (const z of [-0.06, 0.05]) paint(S, head, [0.27, 0.012, 0.018], LINE, [0, 0.2, z]);
	for (const [x, z] of [[-0.06, -0.005], [0.06, -0.005], [0, 0.085], [0, -0.09]]) paint(S, head, [0.018, 0.012, 0.09], LINE, [x, 0.2, z]);
	for (const y of [0.045, -0.055]) paint(S, head, [0.27, 0.018, 0.012], LINE, [0, y, -0.211]);
	for (const [x, y] of [[0, 0.09], [-0.07, -0.005], [0.07, -0.005], [0, -0.095]]) paint(S, head, [0.018, 0.085, 0.012], LINE, [x, y, -0.211]);
	const tail = group(THREE, body, [0, 0.16, -0.17]);
	taper(THREE, S, tail, [[0, 0.03, 0], [0.02, -0.05, -0.16], [0.1, -0.08, -0.3], [0.2, -0.05, -0.38]], (t) => 0.11 - t * 0.085, HIDE);

	return scene(S, root, options, { name: "sabelette", unit: 35, big: { span: 1.5, y: 0.46 } }, (step) => {
		feet.forEach((foot, i) => {
			const s = step * (i ? -1 : 1);
			foot.position.set((i ? 1 : -1) * 0.14, s > 0 ? 0.05 : 0, 0.04 + s * 0.09);
		});
		arms.forEach((arm, i) => { arm.rotation.x = step * (i ? 1 : -1) * 0.4; });
		body.position.y = step === 0 ? 0 : 0.035;
		head.rotation.z = -step * 0.06;
		tail.rotation.y = step * 0.2;
	});
}

export function buildSablaireau(THREE, S, options) {
	const HIDE = "#f0b428", CREAM = "#fbeab8", SPINE = "#8a4e1c", SPINE2 = "#6a3812";
	const root = new THREE.Group();
	const body = group(THREE, root);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = group(THREE, body, [side * 0.17, 0, 0.06]);
		block(S, foot, [0.2, 0.13, 0.27], HIDE, [0, 0.065, 0]);
		for (const x of [-0.055, 0.055]) spike(THREE, S, foot, 0.033, 0.11, "#fbf8ef", [x, 0.045, 0.12], [0, -0.2, 1]);
		feet.push(foot);
	}
	const torso = group(THREE, body, [0, 0.34, -0.02]);
	block(S, torso, [0.5, 0.45, 0.4], HIDE, [0, 0, 0], [0.12, 0, 0], 0.46);
	block(S, torso, [0.34, 0.33, 0.1], CREAM, [0, -0.02, 0.17], [0.12, 0, 0], 0.48);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = group(THREE, body, [side * 0.27, 0.45, 0.1]);
		block(S, arm, [0.14, 0.25, 0.15], HIDE, [side * 0.03, -0.08, 0.06], [-0.6, 0, side * 0.25]);
		// The long claws, curved down
		for (const x of [-0.05, 0.01, 0.07]) spike(THREE, S, arm, 0.033, 0.2, "#fbf8ef", [side * 0.02 + x * side, -0.17, 0.13], [x * side * 0.5, -0.55, 0.8]);
		arms.push(arm);
	}
	const head = group(THREE, body, [0, 0.72, 0.17]);
	block(S, head, [0.44, 0.34, 0.37], HIDE, [0, 0, 0], [0, 0, 0], 0.44);
	block(S, head, [0.25, 0.17, 0.2], CREAM, [0, -0.08, 0.18], [0, 0, 0], 0.46);
	paint(S, head, [0.07, 0.045, 0.025], "#3a2418", [0, -0.025, 0.282]);
	paint(S, head, [0.11, 0.018, 0.02], "#7a4a28", [0, -0.12, 0.282]);
	for (const side of [-1, 1]) {
		eye(THREE, S, head, [side * 0.135, 0.035, 0.19], { w: 0.09, h: 0.1, color: "#1c3440", yaw: side * 0.38 });
		paint(S, head, [0.07, 0.035, 0.02], "#34b0c8", [side * 0.142, 0.01, 0.214], [0, side * 0.38, 0]);
		paint(S, head, [0.13, 0.035, 0.04], SPINE2, [side * 0.135, 0.11, 0.19], [0, side * 0.38, side * 0.35]);
		spike(THREE, S, head, 0.08, 0.24, HIDE, [side * 0.18, 0.08, 0.03], [side * 1, 0.8, -0.1], 4, 0.5);
	}
	// The mane : a brown dome over the back, its spikes out and back ; the spikes of the head
	const mane = group(THREE, body, [0, 0.52, -0.14]);
	ball(S, mane, [0.36, 0.38, 0.25], SPINE, [0, 0, 0]);
	for (let row = 0; row < 5; row++) {
		const elevation = -0.55 + row * 0.43;
		const count = [6, 7, 7, 6, 4][row];
		for (let i = 0; i < count; i++) {
			const a = -1.75 + 3.5 * (i + 0.5) / count + (row % 2) * 0.08;
			const d = [Math.sin(a) * Math.cos(elevation), Math.sin(elevation), -Math.cos(a) * Math.cos(elevation)];
			spike(THREE, S, mane, 0.085, 0.26, (row + i) % 2 ? SPINE : SPINE2, [d[0] * 0.29, d[1] * 0.31, d[2] * 0.18], [d[0], d[1] + 0.12, d[2] - 0.15]);
		}
	}
	for (const [x, y, z, dx, h] of [[0, 0.15, 0.1, 0, 0.17], [-0.12, 0.14, 0.03, -0.35, 0.2], [0.12, 0.14, 0.03, 0.35, 0.2], [0, 0.15, -0.08, 0, 0.26]]) {
		spike(THREE, S, head, 0.075, h, SPINE, [x, y, z], [dx, 1, -0.55]);
	}
	const tail = group(THREE, body, [0, 0.2, -0.2]);
	taper(THREE, S, tail, [[0, 0.02, 0], [0.03, -0.09, -0.18], [0.14, -0.1, -0.33], [0.25, -0.05, -0.4]], (t) => 0.11 - t * 0.085, HIDE);

	return scene(S, root, options, { name: "sablaireau", unit: 37, big: { span: 1.8, y: 0.52 } }, (step) => {
		feet.forEach((foot, i) => {
			const s = step * (i ? -1 : 1);
			foot.position.set((i ? 1 : -1) * 0.17, s > 0 ? 0.05 : 0, 0.06 + s * 0.1);
		});
		arms.forEach((arm, i) => { arm.rotation.x = step * (i ? 1 : -1) * 0.4; });
		body.position.y = step === 0 ? 0 : 0.035;
		head.rotation.z = -step * 0.05;
		tail.rotation.y = step * 0.2;
	});
}
