// Ptéra (Aerodactyl), in the manner of Cube World : a grey lavender pterosaur, a big head with its long toothed jaws open,
// swept horns, great bat wings with purple membranes and claws, clawed feet, a long tail ending in a spade. It flies, its
// wings beating high and low. Its character sheet for the map (8 directions, the walk) and a big view
import { sheet, turn, step as stepOf } from "./common.js";
import { plate, chain, accent, block, spike, relight } from "./winged_parts.js";

const SKIN = "#8484d4", DEEP = "#5c58a4", MEMBRANE = "#8c48b0", MOUTH = "#8c2038", WHITE = "#ffffff";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	block(S, body, [0.32, 0.4, 0.3], SKIN, [0, 0.48, -0.03], [0.3, 0, 0], 0.48);
	accent(S, body, 0.2, 0.24, 0.04, "#c4b8e4", 0, 0.45, 0.14);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.14, 0.34, 0);
		chain(THREE, S, leg, [[0, 0, 0], [side * 0.08, -0.1, 0.08], [side * 0.09, -0.24, 0.05]], 0.11, SKIN, 0.08);
		for (const x of [-0.05, 0.05]) spike(THREE, S, leg, [side * 0.09, -0.25, 0.07], [side * 0.09 + x, -0.29, 0.2], 0.035, "#e8e4f0", 6);
		body.add(leg);
		legs.push(leg);
	}
	const tail = new THREE.Group();
	tail.position.set(0, 0.34, -0.14);
	chain(THREE, S, tail, [[0, 0, 0], [0, -0.08, -0.2], [0, -0.06, -0.4], [0, 0.07, -0.54]], 0.15, SKIN, 0.065);
	const spade = plate(THREE, S, [[-0.13, 0], [0, 0.2], [0.13, 0], [0, 0.05]], DEEP, { depth: 0.05 });
	spade.position.set(0, 0.06, -0.55);
	spade.rotation.x = -0.6;
	tail.add(spade);
	body.add(tail);
	chain(THREE, S, body, [[0, 0.62, 0.03], [0, 0.78, 0.1]], 0.2, SKIN);
	const head = new THREE.Group();
	head.position.set(0, 0.88, 0.12);
	body.add(head);
	block(S, head, [0.38, 0.28, 0.32], SKIN, [0, 0.02, 0]);
	block(S, head, [0.28, 0.14, 0.27], SKIN, [0, -0.01, 0.23], [0.05, 0, 0]);
	accent(S, head, 0.23, 0.13, 0.27, MOUTH, 0, -0.11, 0.17);
	const jaw = new THREE.Group();
	jaw.position.set(0, -0.12, 0.03);
	block(S, jaw, [0.27, 0.08, 0.33], SKIN, [0, -0.06, 0.13], [0.22, 0, 0]);
	for (const side of [-1, 1]) {
		for (const z of [0.18, 0.27]) spike(THREE, S, jaw, [side * 0.1, -0.05, z], [side * 0.1, 0.035, z + 0.01], 0.032, WHITE, 5);
		for (const z of [0.24, 0.33]) spike(THREE, S, head, [side * 0.1, -0.06, z], [side * 0.1, -0.15, z + 0.01], 0.034, WHITE, 5);
		// The horns, swept back and out
		spike(THREE, S, head, [side * 0.12, 0.1, -0.06], [side * 0.22, 0.36, -0.25], 0.085, SKIN, 6);
		spike(THREE, S, head, [side * 0.16, 0.0, -0.1], [side * 0.34, 0.07, -0.3], 0.065, DEEP, 6);
		accent(S, head, 0.095, 0.075, 0.03, WHITE, side * 0.115, 0.065, 0.162, side * 0.25);
		accent(S, head, 0.04, 0.06, 0.02, S.PAL.black, side * 0.105, 0.06, 0.182);
		accent(S, head, 0.15, 0.04, 0.04, DEEP, side * 0.115, 0.125, 0.17, side * 0.45);
	}
	head.add(jaw);
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		wing.add(plate(THREE, S, [[0, 0.08], [0.24, 0.28], [0.46, 0.42], [0.86, 0.24], [0.77, -0.24], [0.63, -0.03], [0.5, -0.22], [0.36, -0.04], [0.22, -0.2], [0, -0.12]], MEMBRANE, { depth: 0.035 }));
		chain(THREE, S, wing, [[0, 0.06, 0], [0.23, 0.27, 0], [0.46, 0.41, 0], [0.84, 0.24, 0], [0.77, -0.22, 0]], 0.105, SKIN, 0.05);
		for (const to of [[0.5, -0.19, 0], [0.24, -0.16, 0]]) chain(THREE, S, wing, [[0.46, 0.41, 0], to], 0.04, SKIN, 0.03);
		spike(THREE, S, wing, [0.46, 0.43, 0], [0.45, 0.57, 0.03], 0.04, "#e8e4f0", 5);
		wing.scale.set(side * 0.93, 0.95, 1);
		wing.position.set(side * 0.14, 0.58, -0.14);
		body.add(wing);
		wings.push(wing);
	}
	relight(S, root, { [SKIN]: "#a4a6ee", [MEMBRANE]: "#a662cc" });
	S.ink(root);

	const views = sheet(S, "ptera", 31.5, options, { span: 2.3, y: 0.62 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			wings.forEach((wing, i) => {
				const side = i === 0 ? -1 : 1;
				const sweep = step === 0 ? 0.4 : (step > 0 ? 0.25 : 0.6);
				const flap = step === 0 ? 0 : (step > 0 ? 0.55 : -0.32);
				wing.rotation.set(0, side * sweep, side * flap);
			});
			body.position.y = step === 0 ? 0.04 : (step > 0 ? 0.01 : 0.11);
			legs.forEach((leg, i) => { leg.rotation.x = 0.15 + (i === 0 ? step : -step) * 0.25; });
			tail.rotation.x = step * 0.2;
			jaw.rotation.x = step === 0 ? 0 : 0.12;
		},
	};
}
