// The line of Nosferapti (41 Nosferapti, 42 Nosferalto), in the manner of Cube World : teal bats with purple membranes on
// their wings. (Not a scene : the pipeline renders the numbered ones.)
//   Nosferapti : eyeless, a small round body, great pointed ears purple inside, a fanged open mouth, two long thin legs.
//   Nosferalto : one great round body that is all a gaping mouth and four long fangs, small sharp eyes, short ears.
//   They fly, their wings beating high and low.
import { sheet, turn, step as stepOf } from "./common.js";
import { plate, chain, accent, block, spike, relight } from "./winged_parts.js";

const TEAL = "#28a0c0", TEAL_DEEP = "#1c6c88", PURPLE = "#8c48c0", INSIDE = "#4a1c40", TONGUE = "#c04878";

// A wing of the right side : the membrane, the teal bones along its top and to its points ; "size" : its scale
function wing(THREE, S, size) {
	const group = new THREE.Group();
	const outline = [[0, 0.07], [0.2, 0.27], [0.4, 0.36], [0.68, 0.22], [0.64, -0.28], [0.5, -0.08], [0.38, -0.22], [0.25, -0.07], [0.1, -0.18], [0, -0.08]]
		.map(([x, y]) => [x * size, y * size]);
	group.add(plate(THREE, S, outline, PURPLE, { depth: 0.03 }));
	const at = ([x, y]) => [x * size, y * size, 0];
	chain(THREE, S, group, [[0, 0.06], [0.2, 0.26], [0.4, 0.35], [0.67, 0.22], [0.64, -0.27]].map(at), 0.085, TEAL, 0.045);
	chain(THREE, S, group, [[0.4, 0.35], [0.38, -0.2]].map(at), 0.04, TEAL, 0.03);
	return group;
}

function fly(THREE, S, root, body, wings, extra) {
	return (view) => {
		turn(S, root, view);
		const step = stepOf(view);
		wings.forEach((w, i) => {
			const side = i === 0 ? -1 : 1;
			const sweep = step === 0 ? 0.35 : (step > 0 ? 0.2 : 0.55);
			const flap = step === 0 ? 0.05 : (step > 0 ? 0.65 : -0.42);
			w.rotation.set(0, side * sweep, side * flap);
		});
		body.position.y = step === 0 ? 0.04 : (step > 0 ? 0.0 : 0.12);
		extra(step);
	};
}

export function zubat(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.08, 0.32, -0.04);
		chain(THREE, S, leg, [[0, 0, 0], [side * 0.03, -0.16, -0.02], [side * 0.05, -0.31, 0.03]], 0.07, TEAL, 0.05);
		for (const x of [-0.035, 0.035]) spike(THREE, S, leg, [side * 0.05, -0.3, 0.03], [side * 0.05 + x, -0.34, 0.12], 0.025, TEAL_DEEP, 5);
		body.add(leg);
		legs.push(leg);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.56, 0);
	body.add(head);
	head.add(S.box(0.44, 0.42, 0.38, TEAL, 0.48));
	accent(S, head, 0.26, 0.19, 0.04, INSIDE, 0, -0.05, 0.178);
	accent(S, head, 0.14, 0.05, 0.03, TONGUE, 0, -0.11, 0.197);
	for (const side of [-1, 1]) {
		spike(THREE, S, head, [side * 0.075, 0.055, 0.205], [side * 0.075, -0.055, 0.23], 0.038, "#ffffff", 6);
		spike(THREE, S, head, [side * 0.06, -0.16, 0.2], [side * 0.06, -0.07, 0.225], 0.028, "#ffffff", 6);
		// The ears : tall, pointed, purple inside
		const ear = new THREE.Group();
		ear.add(plate(THREE, S, [[-0.11, 0], [-0.07, 0.19], [0.1, 0.36], [0.13, 0.16], [0.09, 0]], TEAL, { depth: 0.08 }));
		const inner = plate(THREE, S, [[-0.055, 0.04], [-0.03, 0.17], [0.068, 0.27], [0.078, 0.13], [0.05, 0.04]], PURPLE, { depth: 0.095 });
		inner.userData.noInk = true;
		ear.add(inner);
		ear.scale.x = side;
		ear.position.set(side * 0.13, 0.15, 0.0);
		ear.rotation.set(-0.1, side * 0.15, -side * 0.28);
		head.add(ear);
	}
	const wings = [-1, 1].map((side) => {
		const w = wing(THREE, S, 0.95);
		w.scale.x = side;
		w.position.set(side * 0.17, 0.52, -0.1);
		body.add(w);
		return w;
	});
	relight(S, root, { [TEAL]: "#48c4dc", [PURPLE]: "#a866d8" });
	S.ink(root);
	return {
		root,
		views: sheet(S, "nosferapti", 37, options, { span: 1.8, y: 0.55 }),
		pose: fly(THREE, S, root, body, wings, (step) => {
			legs.forEach((leg, i) => { leg.rotation.x = 0.1 + (i === 0 ? step : -step) * 0.3; });
			head.rotation.z = -step * 0.05;
		}),
	};
}

export function golbat(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.15, 0.28, -0.02);
		chain(THREE, S, leg, [[0, 0, 0], [side * 0.04, -0.14, 0.02]], 0.1, TEAL_DEEP, 0.08);
		block(S, leg, [0.14, 0.07, 0.15], TEAL, [side * 0.05, -0.18, 0.05]);
		body.add(leg);
		legs.push(leg);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.62, 0);
	body.add(head);
	head.add(S.box(0.62, 0.72, 0.46, TEAL, 0.48));
	// The gaping mouth : dark, the tongue, four long fangs
	const mouth = new THREE.Group();
	mouth.position.set(0, -0.11, 0.215);
	head.add(mouth);
	accent(S, mouth, 0.44, 0.38, 0.045, INSIDE, 0, 0, 0);
	accent(S, mouth, 0.26, 0.09, 0.03, TONGUE, 0, -0.1, 0.02);
	for (const side of [-1, 1]) {
		spike(THREE, S, mouth, [side * 0.13, 0.2, 0.04], [side * 0.12, -0.01, 0.075], 0.055, "#ffffff", 6);
		spike(THREE, S, mouth, [side * 0.1, -0.19, 0.04], [side * 0.1, -0.03, 0.075], 0.042, "#ffffff", 6);
		accent(S, head, 0.13, 0.095, 0.03, "#ffffff", side * 0.14, 0.19, 0.222, side * 0.25);
		accent(S, head, 0.05, 0.07, 0.02, S.PAL.black, side * 0.125, 0.183, 0.242, side * 0.1);
		accent(S, head, 0.17, 0.035, 0.03, TEAL_DEEP, side * 0.14, 0.255, 0.235, side * 0.45);
		spike(THREE, S, head, [side * 0.17, 0.28, 0], [side * 0.28, 0.52, -0.02], 0.11, TEAL, 6);
	}
	const wings = [-1, 1].map((side) => {
		const w = wing(THREE, S, 1.05);
		w.scale.x = side;
		w.position.set(side * 0.25, 0.6, -0.12);
		body.add(w);
		return w;
	});
	relight(S, root, { [TEAL]: "#48c4dc", [PURPLE]: "#a866d8" });
	S.ink(root);
	return {
		root,
		views: sheet(S, "nosferalto", 31.5, options, { span: 2.1, y: 0.6 }),
		pose: fly(THREE, S, root, body, wings, (step) => {
			legs.forEach((leg, i) => { leg.rotation.x = 0.1 + (i === 0 ? step : -step) * 0.35; });
			mouth.scale.y = step === 0 ? 1 : (step > 0 ? 1.06 : 0.9);
		}),
	};
}
