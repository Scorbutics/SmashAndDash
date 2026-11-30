// Insécateur (Scyther), cute, in the manner of Cube World : a green mantis standing upright, its head with three blades of
// a crest, sharp eyes, the cream bands of its belly, two great pale scythes for arms, small pale yellow wings on its back,
// strong legs with white claws, a short tail. The walk : strides, the scythes swinging, the wings fluttering. Its
// character sheet for the map (8 directions, the walk) and a big view
import { sheet, turn, step as stepOf } from "./common.js";
import { plate, chain, accent, block, spike } from "./winged_parts.js";

const GREEN = "#62c030", DEEP = "#3c8a1c", CREAM = "#f4e48c", BLADE = "#eef2f4", WING = "#f6e468";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.13, 0.36, -0.02);
		block(S, leg, [0.15, 0.19, 0.17], GREEN, [side * 0.04, -0.06, 0], [-0.4, 0, side * 0.2]);
		chain(THREE, S, leg, [[side * 0.07, -0.11, 0.05], [side * 0.11, -0.2, -0.08], [side * 0.12, -0.31, 0.02]], 0.09, GREEN, 0.075);
		block(S, leg, [0.13, 0.07, 0.17], GREEN, [side * 0.12, -0.325, 0.06]);
		for (const x of [-0.035, 0.035]) spike(THREE, S, leg, [side * 0.12 + x, -0.33, 0.13], [side * 0.12 + x * 1.5, -0.355, 0.23], 0.03, BLADE, 6);
		body.add(leg);
		legs.push(leg);
	}
	const torso = new THREE.Group();
	torso.position.y = 0.5;
	body.add(torso);
	block(S, torso, [0.28, 0.36, 0.23], GREEN, [0, 0, 0], [0.15, 0, 0]);
	for (const [y, z] of [[0.04, 0.135], [-0.06, 0.12], [-0.15, 0.1]]) accent(S, torso, 0.2, 0.055, 0.03, CREAM, 0, y, z);
	// The tail : segments down and back
	chain(THREE, S, torso, [[0, -0.13, -0.07], [0, -0.22, -0.23], [0, -0.2, -0.4], [0, -0.12, -0.5]], 0.17, GREEN, 0.07);
	// The scythes : a thin arm out to the elbow, a long pale blade curving forward and down
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.15, 0.61, 0.03);
		chain(THREE, S, arm, [[0, 0, 0], [side * 0.17, -0.06, 0.02], [side * 0.22, -0.02, 0.16]], 0.085, GREEN);
		block(S, arm, [0.12, 0.13, 0.13], GREEN, [side * 0.23, -0.02, 0.18]);
		const blade = plate(THREE, S, [[-0.05, 0.07], [0.1, 0.1], [0.27, 0.02], [0.36, -0.13], [0.39, -0.32], [0.27, -0.16], [0.14, -0.08], [-0.03, -0.07]], BLADE, { depth: 0.05 });
		blade.position.set(side * 0.24, -0.02, 0.2);
		// (Its flat turned half to the front : seen from every side)
		blade.rotation.set(0, -Math.PI / 2 + side * 0.75, 0);
		blade.rotateZ(0.2);
		arm.add(blade);
		body.add(arm);
		arms.push(arm);
	}
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		wing.add(plate(THREE, S, [[0, 0], [0.14, 0.17], [0.38, 0.31], [0.44, 0.24], [0.34, 0.08], [0.4, 0.02], [0.24, -0.1], [0.07, -0.08]], WING, { depth: 0.026 }));
		accent(S, wing, 0.3, 0.018, 0.038, "#c8a830", 0.19, 0.08, 0, 0.62);
		wing.scale.x = side;
		wing.position.set(side * 0.07, 0.58, -0.15);
		body.add(wing);
		wings.push(wing);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.88, 0.09);
	body.add(head);
	block(S, head, [0.38, 0.31, 0.33], GREEN, [0, 0, 0]);
	block(S, head, [0.26, 0.15, 0.17], GREEN, [0, -0.07, 0.16], [0.15, 0, 0]);
	// The crest : three blades swept back
	spike(THREE, S, head, [0, 0.1, 0], [0, 0.4, -0.12], 0.12, GREEN, 6);
	for (const side of [-1, 1]) {
		spike(THREE, S, head, [side * 0.11, 0.08, -0.03], [side * 0.32, 0.27, -0.2], 0.095, GREEN, 6);
		// The eyes : sharp, white under a dark slanted brow
		const eye = plate(THREE, S, [[-0.065, -0.01], [0.075, 0.07], [0.065, -0.04], [-0.03, -0.055]], "#ffffff", { depth: 0.03, flat: true });
		eye.position.set(side * 0.11, 0.025, 0.178);
		eye.scale.x = side;
		eye.rotation.y = side * 0.3;
		eye.userData.noInk = true;
		head.add(eye);
		accent(S, head, 0.04, 0.07, 0.02, S.PAL.black, side * 0.1, 0.005, 0.2, 0, side * 0.3);
		accent(S, head, 0.19, 0.035, 0.03, DEEP, side * 0.115, 0.08, 0.19, side * 0.45, side * 0.3);
	}
	accent(S, head, 0.13, 0.022, 0.02, DEEP, 0, -0.11, 0.25);
	S.ink(root);

	const views = sheet(S, "insecateur", 38, options, { span: 2.05, y: 0.6 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs.forEach((leg, i) => {
				const s = (i === 0 ? 1 : -1) * step;
				leg.rotation.x = -s * 0.35;
				leg.position.y = 0.36 + (s > 0 ? 0.04 : 0);
			});
			arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? -1 : 1) * step * 0.35; });
			wings.forEach((wing, i) => {
				const side = i === 0 ? -1 : 1;
				wing.rotation.set(0, side * (step === 0 ? 0.75 : 0.35), side * (step === 0 ? 0 : step * 0.25));
			});
			torso.rotation.y = step * 0.08;
			head.position.y = 0.88 + (step === 0 ? 0 : 0.025);
		},
	};
}
