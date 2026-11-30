// Mew, in the manner of Cube World : a small pale pink creature floating, a big head with big blue eyes and small
// pointed ears, a tiny body, short paws, its big hind feet, and the long thin tail curling around it, swelling at its
// tip. The walk : it bobs in the air, the tail waving
import { sheet, turn, step as stepOf } from "./common.js";
import { block, flat, ball, taper, spike, irisEyes } from "./mammals_kit.js";

export function build(THREE, S, options = {}) {
	const pink = "#f8a8d4", deep = "#e478b0";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	body.position.z = 0.06;
	// (It floats : the feet above the ground ; the sheet puts the lowest point of the standing frame on its row, the tail)
	const torso = new THREE.Group();
	torso.position.y = 0.34;
	body.add(torso);
	block(S, torso, [0.25, 0.29, 0.22], pink, [0, 0, 0], [0.12, 0, 0], 0.5);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.1, -0.1, 0);
		block(S, leg, [0.1, 0.17, 0.11], pink, [side * 0.02, -0.04, 0.03], [-0.5, 0, side * 0.2]);
		block(S, leg, [0.11, 0.09, 0.23], pink, [side * 0.035, -0.13, 0.12], [0.3, side * 0.15, 0]);
		torso.add(leg);
		legs.push(leg);
	}
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.12, 0.06, 0.07);
		block(S, arm, [0.07, 0.16, 0.07], pink, [side * 0.035, -0.04, 0.05], [-0.9, 0, side * 0.5]);
		torso.add(arm);
		arms.push(arm);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.71, 0.04);
	body.add(head);
	block(S, head, [0.5, 0.39, 0.39], pink, [0, 0, 0], [0, 0, 0], 0.46);
	block(S, head, [0.19, 0.12, 0.1], pink, [0, -0.09, 0.17], [0, 0, 0], 0.5);
	const face = 0.195;
	irisEyes(THREE, S, head, { y: 0.015, spread: 0.14, face: face + 0.002, size: 1.12, iris: "#2c94d8", pupil: "#14406c", white: "#ffffff", tilt: 0.15 });
	for (const side of [-1, 1]) {
		flat(S, head, [0.018, 0.1, 0.07], "#2c94d8", [side * 0.249, 0.015, 0.09]);
		flat(S, head, [0.012, 0.03, 0.025], "#ffffff", [side * 0.259, 0.04, 0.105]);
		spike(THREE, S, head, { r: 0.09, h: 0.2, color: pink, inner: deep, at: [side * 0.17, 0.13, -0.03], rotation: [-0.08, 0, -side * 0.45] });
	}
	flat(S, head, [0.055, 0.016, 0.02], "#a8486c", [0, -0.115, 0.223]);
	// The tail : long and thin, out behind and around, up, its end swollen ; one per step (it waves)
	const tails = [1, 0, -1].map((wave) => {
		const g = new THREE.Group();
		torso.add(g);
		const points = [[0, -0.1, -0.08], [0.06, -0.25, -0.24], [0.3 + wave * 0.05, -0.22, -0.34], [0.46, 0.02 + wave * 0.05, -0.3], [0.4 - wave * 0.06, 0.28 + wave * 0.05, -0.26], [0.26 - wave * 0.1, 0.46 + wave * 0.07, -0.28], [0.34 - wave * 0.08, 0.62 + wave * 0.06, -0.26]];
		taper(THREE, S, g, points, (t) => t < 0.8 ? 0.032 : 0.032 + Math.sin((t - 0.8) / 0.2 * Math.PI * 0.75) * 0.055, pink);
		return g;
	});
	S.ink(root);

	return {
		root,
		views: sheet(S, "mew", 39, options, { span: 1.55, y: 0.54 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			// (the standing frame is the low one : the others rise above it)
			body.position.y = step === 0 ? 0 : (step > 0 ? 0.08 : 0.05);
			tails.forEach((g, i) => { g.visible = i === 1 - step; });
			legs.forEach((leg, i) => { leg.rotation.x = (i === 0 ? 1 : -1) * step * 0.3; });
			arms.forEach((arm, i) => { arm.rotation.x = -(i === 0 ? 1 : -1) * step * 0.25; });
			head.rotation.z = -step * 0.07;
		},
	};
}
