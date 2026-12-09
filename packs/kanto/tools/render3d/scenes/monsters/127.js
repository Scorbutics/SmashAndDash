// Scarabrute (Pinsir), cute, in the manner of Cube World : a stout brown beetle standing on two thick legs, two great
// grey horns toothed on their inner side rising from its head, a jagged white mouth, small fierce eyes, thick arms with
// white claws, the ridged shell of its back. The walk : a heavy waddle, the horns snapping. Its character sheet for the
// map (8 directions, the walk) and a big view
import { sheet, turn, step as stepOf } from "./common.js";
import { plate, chain, accent, block, spike } from "./winged_parts.js";

const BROWN = "#7e5434", DEEP = "#563822", HORN = "#d4d8e0", TOOTH = "#f6f4ec", DARK = "#3a2a22";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.18, 0.24, 0);
		block(S, leg, [0.19, 0.22, 0.2], DEEP, [side * 0.02, -0.08, 0]);
		block(S, leg, [0.21, 0.09, 0.27], BROWN, [side * 0.03, -0.195, 0.05]);
		for (const x of [-0.055, 0.055]) spike(THREE, S, leg, [side * 0.03 + x, -0.2, 0.16], [side * 0.03 + x * 1.3, -0.225, 0.28], 0.04, TOOTH, 6);
		body.add(leg);
		legs.push(leg);
	}
	const torso = new THREE.Group();
	torso.position.y = 0.52;
	body.add(torso);
	torso.add(S.box(0.62, 0.66, 0.46, BROWN, 0.48));
	// The shell of its back, rounded, its ridges
	const shell = S.blob(0.3, 0.32, 0.24, DEEP);
	shell.position.set(0, 0.01, -0.13);
	torso.add(shell);
	for (const y of [0.13, -0.03, -0.17]) {
		const points = [];
		for (let i = 0; i <= 8; i++) {
			const a = -1.25 + i * 2.5 / 8, r = Math.sqrt(1 - ((y - 0.01) / 0.32) ** 2) * 1.02;
			points.push([Math.sin(a) * 0.3 * r, y, -0.13 - Math.cos(a) * 0.24 * r]);
		}
		chain(THREE, S, torso, points, 0.025, DARK, 0.025, { flat: true });
	}
	// The mouth : a dark gash, the jagged teeth in it
	accent(S, torso, 0.36, 0.14, 0.04, DARK, 0, -0.01, 0.222);
	for (let i = 0; i < 4; i++) {
		const x = -0.12 + i * 0.08;
		spike(THREE, S, torso, [x, 0.07, 0.245], [x, -0.015, 0.265], 0.042, TOOTH, 4);
		if (i < 3) spike(THREE, S, torso, [x + 0.04, -0.09, 0.245], [x + 0.04, -0.005, 0.265], 0.042, TOOTH, 4);
	}
	for (const side of [-1, 1]) {
		accent(S, torso, 0.1, 0.085, 0.03, "#ffffff", side * 0.14, 0.17, 0.222);
		accent(S, torso, 0.045, 0.065, 0.02, S.PAL.black, side * 0.125, 0.163, 0.242);
		accent(S, torso, 0.15, 0.035, 0.03, DARK, side * 0.14, 0.222, 0.25, side * 0.42);
	}
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.29, 0.52, 0.03);
		chain(THREE, S, arm, [[0, 0, 0], [side * 0.17, -0.07, 0.05], [side * 0.23, -0.12, 0.17]], 0.12, BROWN, 0.11);
		block(S, arm, [0.14, 0.14, 0.14], DEEP, [side * 0.24, -0.13, 0.19]);
		for (const [x, y] of [[-0.05, 0.03], [0.05, 0.03], [0, -0.05]]) {
			spike(THREE, S, arm, [side * 0.25 + x, -0.13 + y, 0.23], [side * 0.27 + x * 1.5, -0.14 + y, 0.36], 0.038, TOOTH, 6);
		}
		body.add(arm);
		arms.push(arm);
	}
	// The horns : curved plates, toothed inside, from the top of the head
	const horns = [];
	for (const side of [-1, 1]) {
		const horn = new THREE.Group();
		horn.position.set(side * 0.15, 0.78, 0.04);
		horn.add(plate(THREE, S, [[-0.08, -0.02], [0.07, -0.03], [0.19, 0.12], [0.23, 0.3], [0.18, 0.45], [0.04, 0.55], [0.08, 0.42], [-0.01, 0.37],
			[0.08, 0.3], [-0.02, 0.23], [0.06, 0.17], [-0.07, 0.1]], HORN, { depth: 0.1 }));
		horn.scale.x = side;
		body.add(horn);
		horns.push(horn);
	}
	S.ink(root);

	const views = sheet(S, "scarabrute", 36, options, { span: 1.7, y: 0.62 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs.forEach((leg, i) => {
				const s = (i === 0 ? 1 : -1) * step;
				leg.position.set((i === 0 ? -1 : 1) * 0.18, 0.24 + (s > 0 ? 0.05 : 0), s * 0.08);
			});
			arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? -1 : 1) * step * 0.35; });
			horns.forEach((horn, i) => {
				const side = i === 0 ? -1 : 1;
				// (Turned a little back : seen from the side too ; they snap in the steps)
				horn.rotation.set(-0.08, side * 0.45, step === 0 ? 0 : side * 0.14);
			});
			torso.rotation.z = -step * 0.07;
		},
	};
}
