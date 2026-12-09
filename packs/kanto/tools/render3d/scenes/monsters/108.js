// Excelangue (Lickitung), in the manner of Cube World : a pink biped with a heavy tail, a round head, the cream bands of
// its belly, and its huge tongue hanging out, swinging as it walks
import { sheet } from "./common.js";
import { block, flat, ball, taper, waddle } from "./mammals_kit.js";

export function build(THREE, S, options = {}) {
	const pink = "#f2868e", deep = "#d86c7c", cream = "#f8d860", tongue = "#ee5c8c";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	body.position.z = 0.08;
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		block(S, foot, [0.19, 0.12, 0.27], pink, [0, 0.06, 0.02]);
		block(S, foot, [0.17, 0.18, 0.18], pink, [0, 0.14, -0.04]);
		for (const x of [-0.05, 0.05]) flat(S, foot, [0.035, 0.045, 0.025], "#fbf4e0", [x, 0.05, 0.158]);
		foot.userData.base = [side * 0.19, 0, 0.02];
		foot.position.set(...foot.userData.base);
		body.add(foot);
		feet.push(foot);
	}
	const torso = new THREE.Group();
	body.add(torso);
	block(S, torso, [0.5, 0.44, 0.4], pink, [0, 0.39, -0.02], [0, 0, 0], 0.5);
	// The bands of the belly
	for (const [y, w] of [[0.4, 0.34], [0.31, 0.37], [0.23, 0.3]]) flat(S, torso, [w, 0.045, 0.05], cream, [0, y, 0.162]);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.26, 0.5, 0.02);
		block(S, arm, [0.12, 0.24, 0.13], pink, [side * 0.05, -0.08, 0.04], [-0.5, 0, side * 0.55]);
		block(S, arm, [0.13, 0.1, 0.13], pink, [side * 0.1, -0.17, 0.11]);
		torso.add(arm);
		arms.push(arm);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.78, 0.03);
	body.add(head);
	block(S, head, [0.52, 0.42, 0.44], pink, [0, 0, 0], [0, 0, 0], 0.46);
	const face = 0.22;
	S.eyes(THREE, head, { y: 0.065, spread: 0.13, face: face + 0.002, size: 0.9, blush: null });
	// The wide open mouth, the tongue out of it : down and forward, its end curled up
	block(S, head, [0.32, 0.15, 0.06], "#8c2840", [0, -0.1, face - 0.012], [0, 0, 0], 0.5, { flat: true });
	const lick = new THREE.Group();
	lick.position.set(0, -0.12, face - 0.02);
	head.add(lick);
	const sweep = new THREE.Group();
	lick.add(sweep);
	const points = [[0, 0, -0.04], [0, -0.04, 0.12], [0.01, -0.18, 0.2], [0.04, -0.32, 0.24], [0.1, -0.35, 0.34], [0.14, -0.26, 0.37]];
	taper(THREE, S, sweep, points, (t) => 0.06 + Math.sin(t * Math.PI) * 0.014, tongue);
	sweep.scale.x = 1.3;
	// The tail : thick, on the ground behind, its end lifted
	const tail = new THREE.Group();
	tail.position.set(0, 0.27, -0.18);
	body.add(tail);
	taper(THREE, S, tail, [[0, 0.02, 0.04], [0, -0.1, -0.15], [0.05, -0.16, -0.32], [0.16, -0.1, -0.44]], (t) => 0.15 * (1 - t * 0.65), pink);
	S.ink(root);

	return {
		root,
		views: sheet(S, "excelangue", 39, options, { span: 1.65, y: 0.5 }),
		pose(view) {
			const step = waddle(S, { root, body, feet, arms, head }, view, { stride: 0.1, lift: 0.05, swing: 0.45 });
			lick.rotation.y = step * 0.35;
			lick.rotation.x = -Math.abs(step) * 0.1;
			tail.rotation.y = -step * 0.3;
		},
	};
}
