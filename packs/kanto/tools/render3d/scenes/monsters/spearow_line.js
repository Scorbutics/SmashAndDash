// The line of Piafabec (21 Piafabec, 22 Rapasdepic), in the manner of Cube World. (Not a scene : the pipeline renders the
// numbered ones.)
//   Piafabec : a small round brown bird, a ruffled head, a cream face, a short hooked pink beak, red wings, pink feet ;
//   it hops, its wings opening. Rapasdepic : a big tan bird, a long neck, a red comb, a very long pink beak, broad wings
//   edged with cream ; it flaps them high and low.
import { sheet, turn, step as stepOf } from "./common.js";
import { plate, chain, accent, block, spike } from "./winged_parts.js";

const CREAM = "#f6dca0", PINK = "#f08484", FEET = "#e88c80";

function foot(THREE, S, x, leg) {
	const group = new THREE.Group();
	block(S, group, [0.06, leg, 0.06], FEET, [0, leg / 2, 0]);
	for (const angle of [-0.5, 0, 0.5]) block(S, group, [0.045, 0.04, 0.14], FEET, [Math.sin(angle) * 0.05, 0.02, 0.05], [0, angle, 0]);
	group.position.set(x, 0, 0.02);
	return group;
}

export function spearow(THREE, S, options) {
	const BROWN = "#a8661c", DEEP = "#6c3c14", RED = "#e4502c";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [-1, 1].map((side) => foot(THREE, S, side * 0.11, 0.09));
	body.add(...feet);
	const torso = new THREE.Group();
	torso.position.y = 0.26;
	body.add(torso);
	torso.add(S.box(0.44, 0.34, 0.4, BROWN, 0.48));
	accent(S, torso, 0.28, 0.2, 0.04, CREAM, 0, -0.05, 0.19);
	block(S, torso, [0.28, 0.1, 0.24], S.PAL.black, [0, 0.14, -0.1]);
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		block(S, wing, [0.09, 0.24, 0.32], RED, [side * 0.03, -0.08, -0.03], [0.3, 0, 0]);
		block(S, wing, [0.075, 0.1, 0.2], DEEP, [side * 0.035, -0.17, -0.17], [0.6, 0, 0]);
		wing.position.set(side * 0.22, 0.34, 0);
		body.add(wing);
		wings.push(wing);
	}
	const tail = new THREE.Group();
	tail.position.set(0, 0.25, -0.2);
	for (const [x, a] of [[-0.08, -0.4], [0, 0], [0.08, 0.4]]) block(S, tail, [0.09, 0.05, 0.22], x ? DEEP : RED, [x, 0.02, -0.09], [0.5, -a, 0]);
	body.add(tail);
	const head = new THREE.Group();
	head.position.set(0, 0.59, 0.04);
	body.add(head);
	head.add(S.box(0.5, 0.4, 0.42, BROWN, 0.44));
	// The ruffled feathers of its crown and cheeks
	for (const [x, y, z, tx, ty, tz] of [[0, 0.14, 0.08, 0, 0.34, 0.06], [-0.13, 0.13, 0, -0.25, 0.3, -0.06], [0.13, 0.13, 0, 0.25, 0.3, -0.06], [0, 0.1, -0.1, 0, 0.27, -0.28],
		[-0.2, 0.03, -0.1, -0.37, 0.08, -0.22], [0.2, 0.03, -0.1, 0.37, 0.08, -0.22]]) spike(THREE, S, head, [x, y, z], [tx, ty, tz], 0.09, BROWN, 5);
	accent(S, head, 0.38, 0.2, 0.05, CREAM, 0, -0.08, 0.195);
	S.eyes(THREE, head, { y: -0.02, spread: 0.125, face: 0.23, size: 1.05, blush: null });
	for (const side of [-1, 1]) accent(S, head, 0.13, 0.032, 0.03, DEEP, side * 0.13, 0.065, 0.225, side * 0.4);
	block(S, head, [0.11, 0.075, 0.13], PINK, [0, -0.1, 0.25]);
	spike(THREE, S, head, [0, -0.1, 0.29], [0, -0.17, 0.35], 0.045, PINK);
	S.ink(root);
	return {
		root,
		views: sheet(S, "piafabec", 35, options, { span: 1.3, y: 0.42 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			const hop = step === 0 ? 0 : 1;
			feet[0].position.z = 0.02 + step * 0.06;
			feet[1].position.z = 0.02 - step * 0.06;
			torso.scale.set(1 + hop * 0.04, 1 - hop * 0.05, 1);
			wings.forEach((wing, i) => {
				const side = i === 0 ? -1 : 1;
				wing.rotation.set(-hop * 0.15, 0, side * hop * (step > 0 ? 1.4 : 0.8));
			});
			tail.rotation.x = -hop * 0.25;
			head.position.y = 0.59 - hop * 0.02;
			head.rotation.set(hop * 0.07, 0, -step * 0.07);
		},
	};
}

export function fearow(THREE, S, options) {
	const TAN = "#d88c20", DEEP = "#a05c14", RED = "#d8381c", BEAK = "#f47c88";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [-1, 1].map((side) => foot(THREE, S, side * 0.12, 0.2));
	body.add(...feet);
	block(S, body, [0.36, 0.34, 0.46], TAN, [0, 0.38, -0.04], [-0.2, 0, 0], 0.48);
	accent(S, body, 0.22, 0.18, 0.05, CREAM, 0, 0.36, 0.19);
	// The neck : a curve up to the head, the cream ruff at its foot
	chain(THREE, S, body, [[0, 0.46, 0.1], [0, 0.6, 0.23], [0, 0.76, 0.2], [0, 0.88, 0.18]], 0.17, TAN, 0.14);
	for (let i = 0; i < 8; i++) {
		const a = i / 8 * Math.PI * 2;
		block(S, body, [0.11, 0.1, 0.11], CREAM, [Math.sin(a) * 0.14, 0.51 + Math.cos(a) * 0.015, 0.1 + Math.cos(a) * 0.11]);
	}
	const tail = new THREE.Group();
	tail.position.set(0, 0.38, -0.26);
	for (const [x, a, color] of [[-0.09, -0.35, DEEP], [0, 0, TAN], [0.09, 0.35, DEEP]]) block(S, tail, [0.11, 0.05, 0.34], color, [x * 1.3, 0.02, -0.13], [0.35, -a, 0]);
	body.add(tail);
	const head = new THREE.Group();
	head.position.set(0, 0.94, 0.2);
	body.add(head);
	head.add(S.box(0.3, 0.27, 0.3, TAN, 0.46));
	// The comb : red feathers from the forehead back
	for (const [z, y, tz, ty] of [[0.08, 0.1, 0.03, 0.34], [-0.01, 0.1, -0.14, 0.32], [-0.08, 0.07, -0.28, 0.22]]) spike(THREE, S, head, [0, y, z], [0, ty, tz], 0.085, RED, 6);
	S.eyes(THREE, head, { y: 0.02, spread: 0.09, face: 0.152, size: 0.8, blush: null });
	for (const side of [-1, 1]) {
		accent(S, head, 0.11, 0.028, 0.03, S.PAL.black, side * 0.09, 0.09, 0.155, side * 0.4);
		accent(S, head, 0.02, 0.04, 0.12, S.PAL.black, side * 0.147, 0.02, 0.06);
	}
	chain(THREE, S, head, [[0, -0.07, 0.14], [0, -0.14, 0.32], [0, -0.21, 0.46]], 0.095, BEAK, 0.065);
	spike(THREE, S, head, [0, -0.2, 0.44], [0, -0.3, 0.53], 0.04, BEAK);
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		wing.add(plate(THREE, S, [[0, 0.07], [0.24, 0.17], [0.52, 0.2], [0.76, 0.13], [0.65, 0.05], [0.72, -0.05], [0.55, -0.07], [0.57, -0.17], [0.39, -0.15], [0.36, -0.24], [0.18, -0.18], [0, -0.1]], TAN, { depth: 0.045 }));
		const edge = plate(THREE, S, [[0.02, 0.07], [0.24, 0.17], [0.52, 0.2], [0.7, 0.14], [0.5, 0.11], [0.24, 0.08], [0.02, 0.0]], CREAM, { depth: 0.065 });
		wing.add(edge);
		for (const [x, y, r] of [[0.46, -0.04, 0.2], [0.28, -0.09, 0.45]]) accent(S, wing, 0.28, 0.025, 0.06, DEEP, x, y, 0, -r);
		wing.scale.x = side;
		wing.position.set(side * 0.15, 0.47, -0.05);
		body.add(wing);
		wings.push(wing);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "rapasdepic", 38, options, { span: 1.9, y: 0.62 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			wings.forEach((wing, i) => {
				const side = i === 0 ? -1 : 1;
				const sweep = step === 0 ? 0.75 : (step > 0 ? 0.35 : 0.55);
				const flap = step === 0 ? -0.55 : (step > 0 ? 0.62 : 0.05);
				wing.rotation.set(0, side * sweep, side * flap);
			});
			body.position.y = step === 0 ? 0 : 0.07;
			feet.forEach((f, i) => { f.rotation.x = step === 0 ? 0 : 0.25 + (i === 0 ? step : -step) * 0.15; });
			head.rotation.x = step * 0.06;
		},
	};
}
