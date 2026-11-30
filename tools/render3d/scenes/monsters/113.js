// Leveinard (Chansey), in the manner of Cube World : a plump pink egg of a body, the three loops of hair at each side of
// its head, little arms, feet, a stubby tail, and its pouch with the white egg. The walk : a rocking waddle, the egg
// bobbing
import { sheet } from "./common.js";
import { block, flat, ball, taper, waddle } from "./mammals_kit.js";

export function build(THREE, S, options = {}) {
	const pink = "#f8acc8", deep = "#d8648c", feetPink = "#ee7c94";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		block(S, foot, [0.18, 0.1, 0.24], feetPink, [0, 0.05, 0]);
		foot.userData.base = [side * 0.18, 0, 0.17];
		foot.position.set(...foot.userData.base);
		body.add(foot);
		feet.push(foot);
	}
	// The egg : a wide rounded base, narrower above
	const torso = new THREE.Group();
	body.add(torso);
	ball(S, torso, [0.41, 0.33, 0.36], pink, [0, 0.37, 0]);
	ball(S, torso, [0.32, 0.32, 0.29], pink, [0, 0.55, 0]);
	// The face
	S.eyes(THREE, torso, { y: 0.66, spread: 0.12, face: 0.268, size: 0.85, blush: null });
	for (const side of [-1, 1]) flat(S, torso, [0.07, 0.035, 0.03], "#ee5478", [side * 0.2, 0.575, 0.235], [0, side * 0.6, 0]);
	flat(S, torso, [0.09, 0.025, 0.02], "#8a2848", [0, 0.575, 0.3]);
	// The pouch and its egg
	const egg = ball(S, torso, [0.115, 0.145, 0.1], "#fdfcf4", [0, 0.36, 0.345]);
	const pouch = block(S, torso, [0.34, 0.12, 0.12], feetPink, [0, 0.22, 0.32], [0.25, 0, 0], 0.5);
	// The loops of hair : three thick locks on each side, drooping, their tips dark
	const hair = [];
	for (const side of [-1, 1]) {
		const g = new THREE.Group();
		g.position.set(side * 0.2, 0.74, -0.01);
		torso.add(g);
		for (const [i, [up, out]] of [[0.1, 0.24], [0.0, 0.28], [-0.11, 0.25]].entries()) {
			const points = [[0, up * 0.4, 0], [side * out * 0.6, up + 0.06, 0.01 - i * 0.02], [side * out, up - 0.05, 0.02 - i * 0.03]];
			taper(THREE, S, g, points, (t) => 0.05 + Math.sin(t * Math.PI) * 0.012 - t * 0.014, pink, { range: [0, 0.72] });
			taper(THREE, S, g, points, (t) => 0.05 + Math.sin(t * Math.PI) * 0.012 - t * 0.014, deep, { range: [0.71, 1] });
		}
		hair.push(g);
	}
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.33, 0.47, 0.13);
		block(S, arm, [0.11, 0.2, 0.12], pink, [side * 0.04, -0.05, 0.06], [-0.7, 0, side * 0.5]);
		torso.add(arm);
		arms.push(arm);
	}
	block(S, torso, [0.16, 0.12, 0.18], pink, [0, 0.2, -0.36], [-0.4, 0, 0], 0.5);
	S.ink(root);

	return {
		root,
		views: sheet(S, "leveinard", 40, options, { span: 1.45, y: 0.46 }),
		pose(view) {
			const step = waddle(S, { root, body, feet, arms }, view, { stride: 0.1, lift: 0.05, swing: 0.35, bounce: 0.035, roll: 0.11 });
			egg.position.y = 0.36 + Math.abs(step) * 0.03;
			hair.forEach((g, i) => { g.rotation.z = (i === 0 ? 1 : -1) * Math.abs(step) * 0.16; });
		},
	};
}
