// The cats of the line of Miaouss (52 Miaouss, 53 Persian), in the manner of Cube World : cream soft blocks, the big
// pointed ears black outside, the long whiskers, the curled tail. Miaouss walks upright, its gold coin on the forehead ;
// Persian on four long legs, the red jewel. (Not a scene)
import { sheet } from "./common.js";
import { block, flat, ball, taper, spike, irisEyes, curl, quadruped, waddle } from "./mammals_kit.js";

function whiskers(S, head, face, color, length, y, x) {
	for (const side of [-1, 1]) {
		for (const [dy, angle] of [[0.045, 0.35], [-0.025, -0.1]]) {
			const pivot = new head.constructor();
			pivot.position.set(side * x, y + dy, face);
			pivot.rotation.set(0, -side * 0.3, side * angle);
			head.add(pivot);
			flat(S, pivot, [length, 0.022, 0.022], color, [side * length / 2, 0, 0]);
		}
	}
}

export function build52(THREE, S, options) {
	const fur = "#f8e8ae", brown = "#8c5a34", black = "#34282a";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		block(S, foot, [0.09, 0.14, 0.1], fur, [0, 0.11, -0.01]);
		block(S, foot, [0.13, 0.08, 0.19], brown, [0, 0.04, 0.03]);
		foot.userData.base = [side * 0.1, 0, 0.02];
		foot.position.set(...foot.userData.base);
		body.add(foot);
		feet.push(foot);
	}
	block(S, body, [0.3, 0.3, 0.24], fur, [0, 0.29, 0]);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.17, 0.37, 0.02);
		block(S, arm, [0.085, 0.2, 0.09], fur, [side * 0.03, -0.07, 0.03], [-0.5, 0, side * 0.45]);
		block(S, arm, [0.1, 0.08, 0.09], fur, [side * 0.075, -0.15, 0.09]);
		body.add(arm);
		arms.push(arm);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.65, 0.02);
	body.add(head);
	block(S, head, [0.6, 0.46, 0.42], fur, [0, 0, 0], [0, 0, 0], 0.42);
	const face = 0.21;
	// The coin : gold, standing on the forehead
	block(S, head, [0.15, 0.24, 0.07], "#e8a418", [0, 0.17, face - 0.005], [-0.12, 0, 0], 0.5);
	flat(S, head, [0.075, 0.15, 0.025], "#ffd840", [0, 0.17, face + 0.034], [-0.12, 0, 0]);
	irisEyes(THREE, S, head, { y: -0.02, spread: 0.16, face: face + 0.002, size: 1.15, iris: "#3a2420", white: "#fffdf4", pupil: "#140c0c", tilt: 0.12 });
	// The mouth open in a grin, its little fang
	flat(S, head, [0.1, 0.06, 0.02], "#a8303c", [0, -0.15, face + 0.004]);
	flat(S, head, [0.025, 0.03, 0.02], "#ffffff", [-0.027, -0.13, face + 0.016]);
	flat(S, head, [0.025, 0.03, 0.02], "#ffffff", [0.027, -0.13, face + 0.016]);
	flat(S, head, [0.04, 0.025, 0.02], "#c86870", [0, -0.09, face + 0.008]);
	whiskers(S, head, face - 0.03, "#fff8e0", 0.2, -0.09, 0.24);
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.14, h: 0.3, color: black, inner: "#b84c62", at: [side * 0.22, 0.14, -0.04], rotation: [-0.08, 0, -side * 0.52] });
	}
	// The tail : up behind, curled, its end brown
	const tail = new THREE.Group();
	tail.position.set(0, 0.22, -0.1);
	body.add(tail);
	const pivot = new THREE.Group();
	pivot.rotation.y = 0.5;
	tail.add(pivot);
	const points = [[0, 0, 0], [0, 0.02, -0.2], [0, 0.18, -0.34], ...curl([0, 0.42, -0.3], 0.12, 0.95, Math.PI * 1.15, -1)];
	taper(THREE, S, pivot, points, () => 0.036, fur, { range: [0, 0.62] });
	taper(THREE, S, pivot, points, (t) => 0.052 - (t - 0.62) * 0.04, brown, { range: [0.61, 1] });
	S.ink(root);
	return {
		root,
		views: sheet(S, "miaouss", 37, options, { span: 1.45, y: 0.5 }),
		pose(view) {
			const step = waddle(S, { root, body, feet, arms, head }, view, { stride: 0.09, swing: 0.55 });
			tail.rotation.y = step * 0.3;
		},
	};
}

export function build53(THREE, S, options) {
	const fur = "#f6e2a6", pale = "#fcf0c8", brown = "#6a4430";
	const q = quadruped(THREE, S, {
		leg: [0.1, 0.25, 0.11], legColor: fur, paw: pale, hips: [0.12, 0.17, -0.27], center: 0.1, stride: 0.1,
		torso: { size: [0.31, 0.27, 0.62], color: fur, y: 0.39, z: -0.05, round: 0.48 },
		head: { size: [0.48, 0.36, 0.36], color: fur, y: 0.66, z: 0.28, round: 0.45 },
	});
	const { head, body } = q;
	block(S, body, [0.2, 0.24, 0.18], fur, [0, 0.5, 0.22], [0.4, 0, 0]);
	const face = 0.18;
	block(S, head, [0.2, 0.11, 0.1], pale, [0, -0.11, face - 0.01]);
	flat(S, head, [0.05, 0.03, 0.025], "#c85c68", [0, -0.085, face + 0.048]);
	flat(S, head, [0.07, 0.016, 0.02], "#8a4438", [0, -0.135, face + 0.045]);
	irisEyes(THREE, S, head, { y: 0.01, spread: 0.13, face: face + 0.002, size: 0.98, iris: "#e0343c", pupil: "#4c0c14", tilt: 0.38 });
	// The red jewel on the forehead, set in gold
	block(S, head, [0.12, 0.12, 0.06], "#f0c040", [0, 0.14, face - 0.01], [0, 0, Math.PI / 4]);
	flat(S, head, [0.075, 0.075, 0.025], "#e0243c", [0, 0.14, face + 0.028], [0, 0, Math.PI / 4]);
	flat(S, head, [0.025, 0.025, 0.02], "#ffb8c0", [-0.015, 0.155, face + 0.04]);
	whiskers(S, head, face - 0.02, "#fffaec", 0.18, -0.09, 0.18);
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.105, h: 0.24, color: "#5c3c38", inner: "#c85c6c", at: [side * 0.18, 0.11, -0.08], rotation: [-0.22, 0, -side * 0.55] });
		// (the eyes seen from the side)
		flat(S, head, [0.018, 0.09, 0.075], "#d02c38", [side * 0.238, 0.01, 0.09]);
		flat(S, head, [0.012, 0.03, 0.025], "#ffffff", [side * 0.248, 0.032, 0.108]);
	}
	// The tail : long and thin, up and curled
	const tail = new THREE.Group();
	tail.position.set(0, 0.45, -0.34);
	body.add(tail);
	const pivot = new THREE.Group();
	pivot.rotation.y = 0.35;
	tail.add(pivot);
	taper(THREE, S, pivot, [[0, -0.02, 0.02], [0, 0.04, -0.17], [0, 0.22, -0.27], ...curl([0, 0.5, -0.22], 0.13, 0.95, Math.PI * 1.1, -1)], (t) => 0.043 - t * 0.012 + (t > 0.85 ? (t - 0.85) * 0.1 : 0), fur);
	S.ink(q.root);
	return {
		root: q.root,
		views: sheet(S, "persian", 40, options, { span: 1.75, y: 0.52 }),
		pose(view) {
			q.pose(view, (step) => { tail.rotation.y = step * 0.3; });
		},
	};
}
