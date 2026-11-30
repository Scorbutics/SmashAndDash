// The legendary birds (144 Artikodin, 145 Électhor, 146 Sulfura), in the manner of Cube World : great birds in flight,
// broad wings of feathers that beat high and low. (Not a scene : the pipeline renders the numbered ones.)
//   Artikodin : ice blue, a crest of three dark diamonds, a white ruff, a long ribbon of a tail curling above it.
//   Électhor : yellow, wings, crest and tail of sharp zigzags, black under its wings, a long pointed beak.
//   Sulfura : golden orange, its crest, wings and tail of flames.
import { sheet, turn, step as stepOf } from "./common.js";
import { plate, chain, accent, block, spike, relight } from "./winged_parts.js";

// The wings of both sides, made by "paint" (the right one : x out), at the shoulders [x, y, z]
function pairOfWings(THREE, body, [x, y, z], paint) {
	return [-1, 1].map((side) => {
		const wing = new THREE.Group();
		paint(wing);
		wing.scale.set(side * 0.84, 1.22, 1);
		wing.position.set(side * x, y, z);
		body.add(wing);
		return wing;
	});
}

// The legs : short, three claws
function talons(THREE, S, body, x, hip, color) {
	return [-1, 1].map((side) => {
		const leg = new THREE.Group();
		leg.position.set(side * x, hip, 0.02);
		chain(THREE, S, leg, [[0, 0, 0], [side * 0.02, -0.17, 0.02]], 0.075, color);
		for (const a of [-0.6, 0, 0.6]) spike(THREE, S, leg, [side * 0.02, -0.18, 0.02], [side * 0.02 + Math.sin(a) * 0.11, -0.22, 0.02 + Math.cos(a) * 0.12], 0.035, color, 6);
		body.add(leg);
		return leg;
	});
}

function flight(THREE, S, root, body, wings, legs, extra = () => {}) {
	return (view) => {
		turn(S, root, view);
		const step = stepOf(view);
		wings.forEach((wing, i) => {
			const side = i === 0 ? -1 : 1;
			const sweep = step === 0 ? 0.55 : (step > 0 ? 0.4 : 0.7);
			const flap = step === 0 ? 0.32 : (step > 0 ? 0.65 : -0.2);
			wing.rotation.set(0, side * sweep, side * flap);
			wing.scale.x = side * (step < 0 ? 0.75 : 0.84);
		});
		body.position.y = step === 0 ? 0.03 : (step > 0 ? 0 : 0.09);
		legs.forEach((leg, i) => { leg.rotation.x = 0.2 + (i === 0 ? step : -step) * 0.2; });
		extra(step);
	};
}

export function articuno(THREE, S, options) {
	const BLUE = "#3494f4", PALE = "#a8dcfc", DEEP = "#2474c0", RIBBON = "#2894b8", WHITE = "#f4faff", BEAK = "#8c8490", LEG = "#6c7488";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	block(S, body, [0.36, 0.42, 0.36], BLUE, [0, 0.52, -0.02], [0.2, 0, 0], 0.48);
	// The ruff of its chest
	for (const [x, y, z, w] of [[0, 0.52, 0.15, 0.23], [-0.09, 0.59, 0.13, 0.16], [0.09, 0.59, 0.13, 0.16], [0, 0.42, 0.13, 0.15]]) {
		const puff = S.blob(w / 2, w / 2.2, w / 2.4, WHITE);
		puff.position.set(x, y, z);
		body.add(puff);
	}
	const legs = talons(THREE, S, body, 0.11, 0.34, LEG);
	chain(THREE, S, body, [[0, 0.68, 0.04], [0, 0.85, 0.1]], 0.19, BLUE);
	const head = new THREE.Group();
	head.position.set(0, 0.95, 0.12);
	body.add(head);
	head.add(S.box(0.34, 0.3, 0.32, BLUE, 0.46));
	// The crest : three dark diamonds
	for (const [x, y, z] of [[0, 0.46, -0.03], [-0.2, 0.37, -0.07], [0.2, 0.37, -0.07]]) {
		spike(THREE, S, head, [x * 0.55, 0.23 + (x ? -0.03 : 0.03), z * 0.7], [x, y, z], 0.07, DEEP, 4);
		spike(THREE, S, head, [x * 0.55, 0.23 + (x ? -0.03 : 0.03), z * 0.7], [x * 0.3, 0.1, 0], 0.07, DEEP, 4);
	}
	S.eyes(THREE, head, { y: 0.0, spread: 0.095, face: 0.162, size: 0.85, blush: null });
	for (const side of [-1, 1]) accent(S, head, 0.13, 0.032, 0.03, "#c82c48", side * 0.098, 0.072, 0.165, side * 0.4);
	spike(THREE, S, head, [0, -0.07, 0.13], [0, -0.14, 0.36], 0.075, BEAK);
	const wings = pairOfWings(THREE, body, [0.15, 0.62, -0.1], (wing) => {
		wing.add(plate(THREE, S, [[0, 0.08], [0.25, 0.27], [0.55, 0.37], [0.9, 0.34], [0.74, 0.22], [0.82, 0.12], [0.6, 0.06], [0.64, -0.07], [0.42, -0.07], [0.4, -0.2], [0.2, -0.15], [0, -0.13]], BLUE, { depth: 0.04 }));
		wing.add(plate(THREE, S, [[0.02, 0.07], [0.25, 0.26], [0.55, 0.35], [0.82, 0.33], [0.55, 0.2], [0.26, 0.1], [0.02, -0.02]], PALE, { depth: 0.065 }));
		for (const [x, y, r] of [[0.5, 0.03, 0.12], [0.31, -0.06, 0.4]]) accent(S, wing, 0.26, 0.022, 0.055, DEEP, x, y, 0, r);
	});
	// The ribbon of the tail : down and back, then up high, curling
	const tail = new THREE.Group();
	tail.position.set(0, 0.4, -0.14);
	chain(THREE, S, tail, [[0, 0, 0], [0.08, -0.12, -0.26], [0.26, -0.08, -0.46], [0.46, 0.14, -0.5], [0.55, 0.44, -0.46], [0.47, 0.74, -0.42],
		[0.26, 0.96, -0.4], [0.04, 1.1, -0.4], [-0.2, 1.1, -0.42], [-0.34, 0.97, -0.45]], 0.15, RIBBON, 0.08);
	chain(THREE, S, tail, [[-0.04, 0, 0], [-0.14, -0.14, -0.2], [-0.32, -0.12, -0.36], [-0.5, 0.04, -0.42], [-0.6, 0.24, -0.44]], 0.12, "#40b8d0", 0.065);
	body.add(tail);
	relight(S, root, { [BLUE]: "#58b4ff", [PALE]: "#b4e4ff" });
	S.ink(root);
	return {
		root,
		views: sheet(S, "artikodin", 35, options, { span: 2.4, y: 0.75 }),
		pose: flight(THREE, S, root, body, wings, legs, (step) => { tail.rotation.set(step * 0.08, step * 0.22, 0); }),
	};
}

export function zapdos(THREE, S, options) {
	const YELLOW = "#fccc10", GOLD = "#e09c08", BLACK = "#343038", BEAK = "#c8741c", LEG = "#a86418";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	block(S, body, [0.38, 0.4, 0.38], YELLOW, [0, 0.5, -0.02], [0.2, 0, 0], 0.46);
	for (const [x, y] of [[-0.12, 0.42], [0, 0.35], [0.12, 0.42]]) spike(THREE, S, body, [x, y + 0.09, 0.15], [x * 1.4, y - 0.08, 0.25], 0.09, YELLOW, 4);
	const legs = talons(THREE, S, body, 0.12, 0.34, LEG);
	// The tail : a fan of zigzag spikes
	const tail = new THREE.Group();
	tail.position.set(0, 0.46, -0.18);
	for (const [x, y, z] of [[-0.4, 0.1, -0.42], [-0.18, 0.27, -0.52], [0, 0.04, -0.62], [0.18, 0.27, -0.52], [0.4, 0.1, -0.42]]) {
		spike(THREE, S, tail, [x * 0.25, 0, 0.04], [x, y, z], 0.11, Math.abs(x) === 0.18 ? GOLD : YELLOW, 4);
	}
	body.add(tail);
	chain(THREE, S, body, [[0, 0.66, 0.04], [0, 0.78, 0.1]], 0.22, YELLOW);
	const head = new THREE.Group();
	head.position.set(0, 0.89, 0.12);
	body.add(head);
	head.add(S.box(0.34, 0.29, 0.31, YELLOW, 0.42));
	for (const [a, b] of [[[0, 0.1, 0], [0, 0.47, -0.04]], [[-0.1, 0.09, 0], [-0.27, 0.39, -0.06]], [[0.1, 0.09, 0], [0.27, 0.39, -0.06]],
		[[-0.13, 0.03, -0.05], [-0.4, 0.15, -0.18]], [[0.13, 0.03, -0.05], [0.4, 0.15, -0.18]], [[0, 0.07, -0.1], [0, 0.23, -0.4]]]) spike(THREE, S, head, a, b, 0.085, YELLOW, 4);
	S.eyes(THREE, head, { y: 0.01, spread: 0.095, face: 0.158, size: 0.85, blush: null });
	for (const side of [-1, 1]) accent(S, head, 0.15, 0.036, 0.03, BLACK, side * 0.095, 0.084, 0.162, side * 0.45);
	spike(THREE, S, head, [0, -0.055, 0.12], [0, -0.17, 0.52], 0.08, BEAK, 6);
	const wings = pairOfWings(THREE, body, [0.16, 0.6, -0.1], (wing) => {
		const outline = [[0, 0.09], [0.2, 0.2], [0.24, 0.4], [0.4, 0.24], [0.6, 0.48], [0.6, 0.24], [0.94, 0.36], [0.72, 0.1], [0.9, 0.0], [0.6, -0.02], [0.66, -0.22], [0.42, -0.08], [0.36, -0.27], [0.22, -0.1], [0, -0.13]];
		wing.add(plate(THREE, S, outline, YELLOW, { depth: 0.04 }));
		// (Black under the wing : a plate behind, the zigzags again, inside the outline)
		const under = plate(THREE, S, outline.map(([x, y]) => [0.02 + x * 0.78, 0.01 + (y - 0.01) * 0.72]), BLACK, { depth: 0.02, flat: true });
		under.position.z = -0.028;
		under.userData.noInk = true;
		wing.add(under);
		for (const [x, y, r] of [[0.46, 0.16, 0.4], [0.4, 0.02, 0.0]]) accent(S, wing, 0.3, 0.022, 0.03, GOLD, x, y, 0.016, r);
	});
	relight(S, root, { [YELLOW]: "#ffe048" });
	S.ink(root);
	return {
		root,
		views: sheet(S, "electhor", 35, options, { span: 2.4, y: 0.7 }),
		pose: flight(THREE, S, root, body, wings, legs, (step) => { tail.rotation.x = step * 0.15; head.rotation.z = -step * 0.05; }),
	};
}

export function moltres(THREE, S, options) {
	const GOLD = "#f8ac20", RED = "#e82c14", ORANGE = "#fc6c10", FLAME = "#ffd428", BEAK = "#c8845c", LEG = "#8c5428";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	block(S, body, [0.34, 0.4, 0.36], GOLD, [0, 0.5, -0.02], [0.2, 0, 0], 0.48);
	const legs = talons(THREE, S, body, 0.11, 0.33, LEG);
	// A flame : red outside, orange then yellow at its heart, along its points
	const flame = (group, points, width) => {
		chain(THREE, S, group, points.slice(0, 2), width, FLAME, width * 0.9);
		chain(THREE, S, group, [points[1], points[2]], width * 0.82, ORANGE);
		spike(THREE, S, group, points[2], points[3], width * 0.55, RED, 6);
	};
	const tail = new THREE.Group();
	tail.position.set(0, 0.42, -0.16);
	flame(tail, [[0, 0, 0], [0, -0.04, -0.24], [0, 0.07, -0.44], [0, 0.34, -0.66]], 0.2);
	for (const side of [-1, 1]) flame(tail, [[side * 0.05, 0, 0], [side * 0.19, -0.1, -0.2], [side * 0.32, -0.04, -0.37], [side * 0.46, 0.17, -0.53]], 0.13);
	body.add(tail);
	chain(THREE, S, body, [[0, 0.65, 0.04], [0, 0.8, 0.15], [0, 0.92, 0.14]], 0.18, GOLD, 0.15);
	const head = new THREE.Group();
	head.position.set(0, 1.0, 0.14);
	body.add(head);
	head.add(S.box(0.31, 0.28, 0.31, GOLD, 0.46));
	// The crest : tongues of fire rising and swept back
	const crest = new THREE.Group();
	crest.position.set(0, 0.08, -0.02);
	flame(crest, [[0, 0, 0.02], [0, 0.18, -0.03], [0, 0.29, -0.12], [0, 0.52, -0.27]], 0.17);
	for (const side of [-1, 1]) flame(crest, [[side * 0.07, 0, -0.02], [side * 0.14, 0.09, -0.12], [side * 0.18, 0.16, -0.22], [side * 0.25, 0.3, -0.38]], 0.11);
	spike(THREE, S, crest, [0, 0.06, 0.09], [0, 0.32, 0.12], 0.075, ORANGE, 6);
	head.add(crest);
	S.eyes(THREE, head, { y: -0.005, spread: 0.088, face: 0.157, size: 0.85, blush: null });
	for (const side of [-1, 1]) accent(S, head, 0.12, 0.03, 0.03, "#8c2810", side * 0.09, 0.068, 0.16, side * 0.4);
	chain(THREE, S, head, [[0, -0.07, 0.13], [0, -0.1, 0.25]], 0.1, BEAK, 0.075);
	spike(THREE, S, head, [0, -0.095, 0.23], [0, -0.17, 0.4], 0.055, BEAK, 6);
	const tongues = [];
	const wings = pairOfWings(THREE, body, [0.14, 0.6, -0.1], (wing) => {
		const fire = new THREE.Group();
		fire.add(plate(THREE, S, [[0, 0.1], [0.2, 0.24], [0.33, 0.47], [0.43, 0.3], [0.66, 0.55], [0.68, 0.3], [0.96, 0.44], [0.8, 0.15], [0.93, 0.0], [0.68, 0.0], [0.72, -0.22], [0.48, -0.08], [0.42, -0.32], [0.25, -0.13], [0.12, -0.25], [0, -0.12]], RED, { depth: 0.035 }));
		fire.add(plate(THREE, S, [[0, 0.08], [0.22, 0.21], [0.35, 0.35], [0.45, 0.22], [0.63, 0.39], [0.62, 0.2], [0.8, 0.28], [0.66, 0.09], [0.7, -0.02], [0.52, -0.02], [0.52, -0.13], [0.37, -0.06], [0.32, -0.18], [0.2, -0.08], [0, -0.09]], ORANGE, { depth: 0.058 }));
		fire.add(plate(THREE, S, [[0, 0.06], [0.2, 0.17], [0.36, 0.2], [0.55, 0.2], [0.46, 0.08], [0.5, 0.0], [0.32, -0.02], [0.2, -0.07], [0, -0.05]], FLAME, { depth: 0.08 }));
		wing.add(fire);
		tongues.push(fire);
	});
	relight(S, root, { [RED]: "#fc4c24", [ORANGE]: "#ff8c24", [FLAME]: "#ffec60" });
	S.ink(root);
	return {
		root,
		views: sheet(S, "sulfura", 35, options, { span: 2.4, y: 0.75 }),
		pose: flight(THREE, S, root, body, wings, legs, (step) => {
			crest.scale.set(1, 1 + step * 0.12, 1);
			crest.rotation.x = -Math.abs(step) * 0.12;
			tail.rotation.x = step * 0.14;
			for (const fire of tongues) fire.scale.y = 1 + step * 0.08;
		}),
	};
}
