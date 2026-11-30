// Ronflex (Snorlax), in the manner of Cube World : a huge soft mass of dark blue blocks, the cream belly and face, the
// pointed ears, the eyes shut as it sleeps walking, two little fangs, thick arms with claws, the big feet and their
// brown soles. The walk : a heavy waddle, the belly swaying
import { sheet } from "./common.js";
import { block, flat, ball, spike, waddle } from "./mammals_kit.js";

export function build(THREE, S, options = {}) {
	const blue = "#185078", deep = "#103a58", cream = "#f8e2ac", sole = "#9c6844", claw = "#f4f0e4";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		block(S, foot, [0.3, 0.16, 0.28], cream, [0, 0.08, 0]);
		flat(S, foot, [0.17, 0.09, 0.03], sole, [0, 0.075, 0.136]);
		for (const x of [-0.08, 0, 0.08]) spike(THREE, S, foot, { r: 0.028, h: 0.075, color: claw, at: [x, 0.14, 0.12], rotation: [0.6, 0, -x], flatten: 1 });
		foot.userData.base = [side * 0.29, 0, 0.3];
		foot.rotation.y = side * 0.3;
		foot.position.set(...foot.userData.base);
		body.add(foot);
		feet.push(foot);
	}
	const torso = new THREE.Group();
	body.add(torso);
	block(S, torso, [0.96, 0.78, 0.74], blue, [0, 0.46, -0.02], [0, 0, 0], 0.48);
	ball(S, torso, [0.39, 0.34, 0.2], cream, [0, 0.43, 0.24]);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.43, 0.68, 0.06);
		block(S, arm, [0.42, 0.21, 0.24], blue, [side * 0.14, -0.08, 0.02], [0, -side * 0.2, -side * 0.5], 0.48);
		for (const dz of [-0.06, 0.04, 0.13]) spike(THREE, S, arm, { r: 0.028, h: 0.09, color: claw, at: [side * 0.31, -0.18, dz], rotation: [0, 0, -side * 2.1], flatten: 1 });
		torso.add(arm);
		arms.push(arm);
	}
	const head = new THREE.Group();
	head.position.set(0, 1.03, 0.07);
	body.add(head);
	block(S, head, [0.6, 0.44, 0.46], blue, [0, 0, 0], [0, 0, 0], 0.44);
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.12, h: 0.24, color: blue, at: [side * 0.2, 0.14, -0.04], rotation: [-0.08, 0, -side * 0.4] });
	}
	// The cream face : a wide block low, its peak between the brows
	const face = 0.23;
	block(S, head, [0.52, 0.3, 0.07], cream, [0, -0.07, face - 0.012], [0, 0, 0], 0.5);
	for (const side of [-1, 1]) {
		flat(S, head, [0.2, 0.17, 0.03], cream, [side * 0.125, 0.045, face - 0.002], [0, 0, side * 0.25]);
		// the shut eyes, the fangs
		flat(S, head, [0.13, 0.028, 0.02], "#2c2028", [side * 0.13, 0.01, face + 0.028], [0, 0, side * 0.12]);
		spike(THREE, S, head, { r: 0.022, h: 0.06, color: "#ffffff", at: [side * 0.07, -0.12, face + 0.035], flatten: 0.8 });
	}
	flat(S, head, [0.2, 0.022, 0.02], "#5a2c30", [0, -0.12, face + 0.028]);
	S.ink(root);

	return {
		root,
		views: sheet(S, "ronflex", 37.5, options, { span: 2.0, y: 0.66 }),
		pose(view) {
			const step = waddle(S, { root, body, feet, arms, head }, view, { stride: 0.12, lift: 0.07, swing: 0.4, bounce: 0.03, roll: 0.09 });
			torso.scale.set(step === 0 ? 1.0 : 0.98, step === 0 ? 1 : 1.025, 1);
			arms.forEach((arm, i) => { arm.rotation.z = (i === 0 ? -1 : 1) * Math.abs(step) * 0.2; });
		},
	};
}
