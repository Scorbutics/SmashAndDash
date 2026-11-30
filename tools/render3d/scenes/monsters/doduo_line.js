// The line of Doduo (84 Doduo, 85 Dodrio), in the manner of Cube World : a round brown body on two long legs, long dark
// necks, a head at the end of each with its long beak : two for Doduo, three for Dodrio (its black crests, its pink tail
// feathers). They run, the necks bobbing in turn. (Not a scene : the pipeline renders the numbered ones.)
import { sheet, turn, step as stepOf } from "./common.js";
import { chain, accent, block, spike, relight } from "./winged_parts.js";

const BROWN = "#a8641c", DEEP = "#6c3c12", NECK = "#3c342c", BEAK = "#f4b43c", LEG = "#d89a3c", PINK = "#ec4c6c";

// The legs : the thigh, the thin shank, three toes
function legs(THREE, S, body, x, hip, size) {
	return [-1, 1].map((side) => {
		const leg = new THREE.Group();
		leg.position.set(side * x, hip, 0);
		chain(THREE, S, leg, [[0, 0.04, 0], [side * 0.02, -hip * 0.5, -0.07], [side * 0.03, -hip + 0.04, 0.01]], 0.085 * size, LEG, 0.06 * size);
		for (const a of [-0.55, 0, 0.55]) block(S, leg, [0.05 * size, 0.045, 0.17 * size], LEG, [side * 0.03 + Math.sin(a) * 0.07, -hip + 0.025, 0.06 + Math.cos(a) * 0.02], [0, a, 0]);
		block(S, leg, [0.045, 0.04, 0.1], LEG, [side * 0.03, -hip + 0.025, -0.06]);
		body.add(leg);
		return leg;
	});
}

// A neck from the body to its head : "at" the head, "yaw" the way it looks ; "crest" : the black feathers
function neck(THREE, S, body, from, at, yaw, size, crest) {
	const group = new THREE.Group();
	group.position.set(...from);
	const to = at.map((v, i) => v - from[i]);
	chain(THREE, S, group, [[0, -0.04, 0], [to[0] * 0.65, to[1] * 0.4, to[2] * 0.45], to], 0.085, NECK);
	const head = new THREE.Group();
	head.position.set(...to);
	head.rotation.y = yaw;
	head.scale.setScalar(size);
	head.add(S.box(0.31, 0.28, 0.29, BROWN, 0.5));
	S.eyes(THREE, head, { y: 0.025, spread: 0.082, face: 0.147, size: 0.82, blush: null });
	chain(THREE, S, head, [[0, -0.06, 0.13], [0, -0.095, 0.27], [0, -0.14, 0.37]], 0.1, BEAK, 0.055);
	if (crest) {
		for (const side of [-1, 0, 1]) spike(THREE, S, head, [side * 0.05, 0.1, -0.02], [side * 0.16, 0.36 - Math.abs(side) * 0.05, -0.09], 0.055, NECK, 5);
		for (const side of [-1, 1]) accent(S, head, 0.1, 0.028, 0.03, S.PAL.black, side * 0.082, 0.095, 0.148, side * 0.38);
	} else {
		spike(THREE, S, head, [0, 0.11, -0.02], [0, 0.22, -0.13], 0.07, DEEP, 5);
	}
	group.add(head);
	body.add(group);
	return { group, head };
}

function run(THREE, S, root, body, walkers, necks) {
	return (view) => {
		turn(S, root, view);
		const step = stepOf(view);
		walkers.forEach((leg, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			leg.rotation.x = -s * 0.45;
			leg.scale.y = s < 0 ? 0.95 : 1;
		});
		body.position.y = step === 0 ? 0 : 0.035;
		necks.forEach(({ group, head }, i) => {
			const phase = (i % 2 === 0 ? 1 : -1) * step;
			group.rotation.x = phase * 0.16;
			group.scale.y = 1 + phase * 0.05;
			head.rotation.x = -phase * 0.1;
		});
	};
}

export function doduo(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const torso = S.blob(0.25, 0.23, 0.27, BROWN);
	torso.position.set(0, 0.46, -0.03);
	body.add(torso);
	for (const [x, y] of [[-0.1, 0.02], [0, 0.05], [0.1, 0.02]]) spike(THREE, S, body, [x, 0.47, -0.22], [x * 1.7, 0.5 + y, -0.42], 0.08, DEEP, 5);
	const walkers = legs(THREE, S, body, 0.12, 0.32, 1);
	const necks = [
		neck(THREE, S, body, [-0.08, 0.62, 0.02], [-0.29, 0.93, 0.13], -0.5, 1, false),
		neck(THREE, S, body, [0.08, 0.62, -0.02], [0.29, 0.98, -0.03], 0.5, 1, false),
	];
	relight(S, root, { [NECK]: "#4a4038" });
	S.ink(root);
	return { root, views: sheet(S, "doduo", 37, options, { span: 1.55, y: 0.57 }), pose: run(THREE, S, root, body, walkers, necks) };
}

export function dodrio(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const torso = S.blob(0.3, 0.28, 0.31, BROWN);
	torso.position.set(0, 0.57, -0.03);
	body.add(torso);
	// The tail : pink plumes behind
	for (const [x, y, z] of [[-0.27, 0.62, -0.55], [-0.1, 0.8, -0.58], [0.1, 0.8, -0.58], [0.27, 0.62, -0.55], [0, 0.62, -0.65]]) {
		chain(THREE, S, body, [[x * 0.25, 0.6, -0.26], [x * 0.7, (y + 0.6) / 2 + 0.02, z * 0.8], [x, y, z]], 0.13, PINK, 0.08);
	}
	const walkers = legs(THREE, S, body, 0.15, 0.39, 1.2);
	const necks = [
		neck(THREE, S, body, [-0.14, 0.76, 0.02], [-0.43, 0.99, 0.15], -0.55, 0.98, true),
		neck(THREE, S, body, [0, 0.8, 0], [0, 1.28, 0.05], 0, 1.0, true),
		neck(THREE, S, body, [0.14, 0.76, -0.02], [0.43, 1.05, -0.04], 0.55, 0.98, true),
	];
	relight(S, root, { [NECK]: "#4a4038" });
	S.ink(root);
	return { root, views: sheet(S, "dodrio", 35, options, { span: 1.95, y: 0.77 }), pose: run(THREE, S, root, body, walkers, necks) };
}
