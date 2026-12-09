// The line of Mimitoss (48 Mimitoss, 49 Aéromite), in the manner of Cube World. (Not a scene : the pipeline renders the
// numbered ones.)
//   Mimitoss : a ball of purple fur, big red compound eyes, two pale antennae, small fangs, tan hands and feet ; it hops.
//   Aéromite : a pale purple moth, big pale eyes, its pointed antennae, a tan abdomen, four broad lavender wings with
//   darker spots ; it flutters.
import { sheet, turn, step as stepOf } from "./common.js";
import { plate, chain, accent, block, spike, relight } from "./winged_parts.js";

const PURPLE = "#7428e0", DEEP = "#52209c", RED = "#e8384c", PALE = "#e8e4f4", TAN = "#d8b478";

export function venonat(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const fur = new THREE.Group();
	fur.position.y = 0.42;
	body.add(fur);
	const ball = S.blob(0.34, 0.34, 0.32, PURPLE);
	fur.add(ball);
	// The tufts around it
	for (const [x, y, z] of [[-1, 0.1, 0], [1, 0.1, 0], [-0.8, -0.55, 0.1], [0.8, -0.55, 0.1], [0, 0.2, -1], [-0.6, -0.4, -0.7], [0.6, -0.4, -0.7], [-0.7, 0.65, -0.3], [0.7, 0.65, -0.3], [0, 0.9, -0.5]]) {
		const v = new THREE.Vector3(x, y, z).normalize();
		spike(THREE, S, fur, v.clone().multiplyScalar(0.25).toArray(), v.clone().multiplyScalar(0.45).toArray(), 0.12, PURPLE, 6);
	}
	for (const side of [-1, 1]) {
		const eye = S.blob(0.12, 0.135, 0.1, RED, { facets: true });
		eye.position.set(side * 0.15, 0.0, 0.31);
		eye.rotation.y = side * 0.35;
		fur.add(eye);
		accent(S, fur, 0.04, 0.05, 0.02, "#ffffff", side * 0.15 - 0.04, 0.05, 0.415, 0, side * 0.25);
		spike(THREE, S, fur, [side * 0.055, -0.17, 0.32], [side * 0.05, -0.25, 0.36], 0.032, "#ffffff", 6);
		// The antennae : pale stalks out and up
		const antenna = new THREE.Group();
		antenna.position.set(side * 0.1, 0.28, 0.12);
		chain(THREE, S, antenna, [[0, 0, 0], [side * 0.08, 0.17, 0.03]], 0.055, PALE);
		chain(THREE, S, antenna, [[side * 0.08, 0.17, 0.03], [side * 0.25, 0.24, 0.05]], 0.075, PALE);
		fur.add(antenna);
	}
	accent(S, fur, 0.13, 0.035, 0.03, "#401848", 0, -0.17, 0.345);
	const feet = [], hands = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		block(S, foot, [0.07, 0.12, 0.07], TAN, [0, 0.08, 0]);
		block(S, foot, [0.14, 0.07, 0.19], TAN, [0, 0.035, 0.04]);
		foot.position.set(side * 0.14, 0, 0.05);
		body.add(foot);
		feet.push(foot);
		const hand = new THREE.Group();
		hand.position.set(side * 0.24, 0.24, 0.24);
		chain(THREE, S, hand, [[0, 0, 0], [side * 0.08, -0.03, 0.12]], 0.075, TAN);
		body.add(hand);
		hands.push(hand);
	}
	relight(S, root, { [PURPLE]: "#9448f4" });
	S.ink(root);
	return {
		root,
		views: sheet(S, "mimitoss", 38, options, { span: 1.35, y: 0.45 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.z = 0.05 + step * 0.08;
			feet[1].position.z = 0.05 - step * 0.08;
			hands[0].position.y = 0.24 + step * 0.05;
			hands[1].position.y = 0.24 - step * 0.05;
			fur.position.y = 0.42 + (step === 0 ? 0 : 0.06);
			fur.rotation.z = -step * 0.09;
			fur.scale.set(step === 0 ? 1.03 : 0.98, step === 0 ? 0.97 : 1.03, 1);
		},
	};
}

export function venomoth(THREE, S, options) {
	const WING = "#c488ff", SPOT = "#8a4cd0", BODY = "#8844d0";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	block(S, body, [0.23, 0.3, 0.2], BODY, [0, 0.5, 0]);
	// The abdomen : tan segments, curled down and back
	const abdomen = new THREE.Group();
	abdomen.position.set(0, 0.4, -0.04);
	for (const [y, z, w, color] of [[-0.04, -0.02, 0.22, TAN], [-0.13, -0.07, 0.2, DEEP], [-0.2, -0.13, 0.17, TAN], [-0.25, -0.2, 0.12, TAN]]) {
		block(S, abdomen, [w, 0.11, w * 0.9], color, [0, y, z], [0.7, 0, 0]);
	}
	body.add(abdomen);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.09, 0.47, 0.07);
		chain(THREE, S, leg, [[0, 0, 0], [side * 0.14, -0.1, 0.1], [side * 0.14, -0.24, 0.13]], 0.055, DEEP);
		body.add(leg);
		legs.push(leg);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.83, 0.08);
	body.add(head);
	head.add(S.box(0.44, 0.36, 0.34, BODY, 0.46));
	for (const side of [-1, 1]) {
		const eye = S.blob(0.105, 0.12, 0.07, "#eef6ff", { flat: true });
		eye.position.set(side * 0.12, -0.01, 0.16);
		eye.rotation.set(0, side * 0.35, side * 0.25);
		head.add(eye);
		accent(S, head, 0.055, 0.09, 0.03, S.PAL.black, side * 0.105, -0.015, 0.23, side * 0.2, side * 0.25);
		accent(S, head, 0.025, 0.03, 0.02, "#ffffff", side * 0.105 - 0.012, 0.012, 0.25);
		spike(THREE, S, head, [side * 0.12, 0.12, 0.0], [side * 0.27, 0.45, -0.02], 0.085, BODY);
		spike(THREE, S, head, [side * 0.05, -0.15, 0.13], [side * 0.03, -0.23, 0.18], 0.035, PALE, 6);
	}
	spike(THREE, S, head, [0, 0.13, 0.08], [0, 0.32, 0.1], 0.055, DEEP);
	const wings = [];
	for (const side of [-1, 1]) {
		const pair = new THREE.Group();
		const upper = new THREE.Group();
		upper.add(plate(THREE, S, [[0, -0.02], [0.1, 0.22], [0.32, 0.46], [0.57, 0.58], [0.72, 0.48], [0.7, 0.24], [0.5, 0.02], [0.22, -0.07]], WING, { smooth: true, depth: 0.028 }));
		for (const [x, y, w, h] of [[0.48, 0.34, 0.15, 0.18], [0.25, 0.16, 0.09, 0.11], [0.55, 0.13, 0.08, 0.08]]) accent(S, upper, w, h, 0.045, SPOT, x, y, 0, -0.6);
		pair.add(upper);
		const lower = new THREE.Group();
		lower.add(plate(THREE, S, [[0, 0], [0.24, -0.03], [0.48, -0.12], [0.5, -0.3], [0.34, -0.38], [0.14, -0.26]], WING, { smooth: true, depth: 0.028 }));
		accent(S, lower, 0.13, 0.11, 0.045, SPOT, 0.31, -0.2, 0, -0.4);
		lower.position.z = -0.04;
		pair.add(lower);
		pair.scale.x = side;
		pair.position.set(side * 0.06, 0.6, -0.13);
		body.add(pair);
		wings.push(pair);
	}
	relight(S, root, { [WING]: "#dcb0ff", [BODY]: "#a866ec", [SPOT]: "#a466e4" });
	S.ink(root);
	return {
		root,
		views: sheet(S, "aeromite", 35, options, { span: 1.8, y: 0.65 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			for (const [i, pair] of wings.entries()) {
				const side = i === 0 ? -1 : 1;
				const sweep = step === 0 ? 0.45 : (step > 0 ? 0.2 : 0.9);
				const flap = step === 0 ? 0.05 : (step > 0 ? 0.28 : -0.22);
				pair.rotation.set(0, side * sweep, side * flap);
			}
			body.position.y = step === 0 ? 0.05 : 0.1;
			legs.forEach((leg, i) => { leg.rotation.x = (i === 0 ? 1 : -1) * step * 0.2; });
			abdomen.rotation.x = -step * 0.12;
		},
	};
}
