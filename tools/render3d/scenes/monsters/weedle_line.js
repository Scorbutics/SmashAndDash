// The line of Aspicot (13 Aspicot, 14 Coconfort, 15 Dardargnan), in the manner of Cube World. (Not a scene : the pipeline
// renders the numbered ones.)
//   Aspicot : a crawling larva of soft ochre segments, a big yellow head, its round pink nose, dot eyes, the pale stinger
//   on its head and at its tail, little pink feet. Coconfort : a yellow faceted cocoon, swelling at its top, slanted black
//   eyes, the folds of its plates ; it wobbles. Dardargnan : a wasp, red eyes, black antennae, a striped abdomen ending in
//   a stinger, two big drill stingers for arms, four white wings ; it hovers.
import { sheet, turn, step as stepOf } from "./common.js";
import { plate, chain, accent, block, spike } from "./winged_parts.js";

const YELLOW = "#f8cc38", OCHRE = "#d48a28", BROWN = "#8a5a20", PINK = "#f0607c", HORN = "#e4e6ec", BLACK = "#2c2a26";

export function weedle(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const segments = [];
	const layout = [[0.21, 0.31, YELLOW], [0.0, 0.29, OCHRE], [-0.19, 0.27, YELLOW], [-0.36, 0.23, OCHRE], [-0.5, 0.2, YELLOW]];
	layout.forEach(([z, size, color], i) => {
		const segment = new THREE.Group();
		segment.add(S.box(size * 1.05, size, size * 0.9, color, 0.46));
		for (const side of [-1, 1]) block(S, segment, [0.08, 0.07, 0.09], PINK, [side * size * 0.36, -size * 0.5 + 0.02, 0.02]);
		if (i === layout.length - 1) {
			spike(THREE, S, segment, [0, 0.03, -size * 0.35], [0, 0.3, -size * 0.95], 0.065, HORN);
		}
		segment.position.set(0, size / 2 + 0.02, z);
		segment.userData.base = [size / 2 + 0.02, z];
		body.add(segment);
		segments.push(segment);
	});
	const head = new THREE.Group();
	head.position.set(0, 0.45, 0.28);
	body.add(head);
	head.add(S.box(0.52, 0.44, 0.44, YELLOW, 0.44));
	S.eyes(THREE, head, { y: 0.04, spread: 0.15, face: 0.225, size: 0.95, blush: null });
	const nose = S.blob(0.12, 0.1, 0.1, PINK);
	nose.position.set(0, -0.1, 0.24);
	head.add(nose);
	accent(S, nose, 0.28, 0.3, 0.1, "#ffb0c0", -0.35, 0.4, 0.9);
	spike(THREE, S, head, [0, 0.19, 0.05], [0, 0.5, 0.1], 0.085, HORN);
	S.ink(root);
	return {
		root,
		views: sheet(S, "aspicot", 38, options, { span: 1.45, y: 0.4 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			const phase = step * 2.1;
			segments.forEach((segment, i) => {
				const [y, z] = segment.userData.base;
				const lift = i === 0 ? 0 : Math.max(0, Math.sin(phase - i * 1.4)) * 0.08;
				segment.position.set(0, y + lift, z + (i === 0 ? 0 : Math.sin(phase - i * 1.4) * 0.025));
				segment.scale.y = 1 + lift * 0.8;
			});
			head.position.y = 0.45 + (step === 0 ? 0 : 0.035);
			head.rotation.z = -step * 0.08;
		},
	};
}

// The cocoon : a point of the unit sphere moved onto it (t : 0 at its foot, 1 at its top)
const HEIGHT = 0.98, WIDTH = 0.36, DEPTH = 0.29;
function shape(x, y, z) {
	const t = (y + 1) / 2;
	const narrow = t < 0.62 ? 1 - (0.62 - t) * 0.85 : 1 - (t - 0.62) * 0.25;
	return [x * WIDTH * narrow, t * HEIGHT, z * DEPTH * narrow];
}

export function kakuna(THREE, S, options) {
	const root = new THREE.Group();
	const shell = new THREE.Group();
	root.add(shell);
	const geometry = new THREE.SphereGeometry(1, 12, 10);
	const position = geometry.attributes.position;
	for (let i = 0; i < position.count; i++) position.setXYZ(i, ...shape(position.getX(i), position.getY(i), position.getZ(i)));
	geometry.computeVertexNormals();
	shell.add(S.part(geometry, YELLOW, { facets: true }));
	const surface = (t, a) => {
		const r = Math.sqrt(Math.max(0, 1 - (t * 2 - 1) ** 2));
		return shape(Math.sin(a) * r, t * 2 - 1, Math.cos(a) * r);
	};
	// The folds : rings of the plates around its lower half, the arms folded on its front
	for (const t of [0.36, 0.22]) {
		const points = [];
		for (let i = 0; i <= 16; i++) points.push(surface(t, i / 16 * Math.PI * 2).map((v, k) => k === 1 ? v : v * 1.03));
		chain(THREE, S, shell, points, 0.028, BROWN, 0.028, { flat: true });
	}
	for (const side of [-1, 1]) {
		const arm = [[0.9, 0.55], [0.45, 0.45], [0.05, 0.37]].map(([a, t]) => surface(t, side * a).map((v, k) => k === 2 ? v + 0.025 : v));
		chain(THREE, S, shell, arm, 0.075, OCHRE, 0.06);
		// The eyes : black slanted wedges, a white glint
		const eye = plate(THREE, S, [[-0.09, 0.075], [0.08, -0.01], [0.055, -0.07], [-0.05, -0.045]], BLACK, { depth: 0.05, flat: true });
		const [x, y, z] = surface(0.66, side * 0.5);
		eye.position.set(x, y, z + 0.005);
		eye.rotation.y = side * 0.45;
		eye.scale.x = -side;
		eye.userData.noInk = true;
		shell.add(eye);
		accent(S, shell, 0.028, 0.032, 0.02, "#ffffff", x - side * 0.015, y - 0.005, z + 0.035, 0, side * 0.45);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "coconfort", 40, options, { span: 1.4, y: 0.5 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			shell.rotation.z = step * 0.15;
			shell.rotation.x = step === 0 ? 0 : 0.06;
			shell.position.y = step === 0 ? 0 : 0.04;
		},
	};
}

export function beedrill(THREE, S, options) {
	const WING = "#eef6fa", VEIN = "#9aa8b8", RED = "#e8342c", DRILL = "#eceef2";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// The thorax, the abdomen curved back and down : its stripes, its stinger
	block(S, body, [0.24, 0.26, 0.22], BLACK, [0, 0.57, 0]);
	const abdomen = new THREE.Group();
	abdomen.position.set(0, 0.46, -0.06);
	body.add(abdomen);
	for (const [y, z, w, color] of [[-0.03, -0.04, 0.26, YELLOW], [-0.11, -0.09, 0.31, BLACK], [-0.19, -0.14, 0.31, YELLOW], [-0.27, -0.2, 0.26, BLACK], [-0.32, -0.26, 0.2, YELLOW]]) {
		block(S, abdomen, [w, 0.11, w * 0.95], color, [0, y, z], [0.6, 0, 0]);
	}
	spike(THREE, S, abdomen, [0, -0.35, -0.3], [0, -0.45, -0.58], 0.075, DRILL);
	// The thin legs
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.1, 0.5, 0.02);
		chain(THREE, S, leg, [[0, 0, 0], [side * 0.13, -0.16, 0.08], [side * 0.12, -0.36, 0.1]], 0.05, BLACK);
		body.add(leg);
		legs.push(leg);
	}
	// The arms : yellow joints, big drill stingers pointing forward and out
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.12, 0.6, 0.04);
		chain(THREE, S, arm, [[0, 0, 0], [side * 0.15, -0.05, 0.08]], 0.06, BLACK);
		block(S, arm, [0.13, 0.13, 0.13], YELLOW, [side * 0.18, -0.06, 0.11]);
		spike(THREE, S, arm, [side * 0.2, -0.05, 0.14], [side * 0.36, -0.2, 0.5], 0.095, DRILL);
		body.add(arm);
		arms.push(arm);
	}
	// The head : big, yellow, the red eyes, the antennae, the mandibles
	const head = new THREE.Group();
	head.position.set(0, 0.9, 0.08);
	body.add(head);
	head.add(S.box(0.48, 0.4, 0.38, YELLOW, 0.44));
	for (const side of [-1, 1]) {
		const eye = S.blob(0.1, 0.13, 0.08, RED, { facets: true });
		eye.position.set(side * 0.155, -0.005, 0.165);
		eye.rotation.set(0, side * 0.45, side * 0.35);
		head.add(eye);
		accent(S, head, 0.035, 0.045, 0.02, "#ffffff", side * 0.155 - 0.035, 0.045, 0.255, 0, side * 0.3);
		chain(THREE, S, head, [[side * 0.09, 0.17, 0.08], [side * 0.14, 0.34, 0.1], [side * 0.24, 0.39, 0.16]], 0.04, BLACK);
		spike(THREE, S, head, [side * 0.05, -0.18, 0.15], [side * 0.02, -0.27, 0.22], 0.04, BROWN);
	}
	// The wings : two on each side, long and white, veined
	const wings = [];
	for (const side of [-1, 1]) {
		const pair = new THREE.Group();
		const upper = new THREE.Group();
		upper.add(plate(THREE, S, [[0, 0], [0.12, 0.2], [0.34, 0.38], [0.56, 0.45], [0.64, 0.35], [0.52, 0.18], [0.26, 0.03]], WING, { smooth: true, depth: 0.025 }));
		accent(S, upper, 0.42, 0.018, 0.035, VEIN, 0.27, 0.19, 0, 0.62);
		pair.add(upper);
		const lower = new THREE.Group();
		lower.add(plate(THREE, S, [[0, 0], [0.24, 0.06], [0.48, 0.0], [0.52, -0.12], [0.36, -0.17], [0.14, -0.1]], WING, { smooth: true, depth: 0.025 }));
		accent(S, lower, 0.34, 0.016, 0.035, VEIN, 0.24, -0.04, 0, -0.14);
		lower.position.z = -0.04;
		pair.add(lower);
		pair.scale.x = side;
		pair.position.set(side * 0.06, 0.66, -0.13);
		body.add(pair);
		wings.push(pair);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "dardargnan", 33, options, { span: 1.7, y: 0.65 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			for (const [i, pair] of wings.entries()) {
				const side = i === 0 ? -1 : 1;
				const sweep = step === 0 ? 0.5 : (step > 0 ? 0.3 : 0.8);
				const flap = step === 0 ? 0.05 : (step > 0 ? 0.38 : -0.35);
				pair.rotation.set(0, side * sweep, side * flap);
			}
			body.position.y = step === 0 ? 0.05 : 0.1;
			arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.25; });
			abdomen.rotation.x = -step * 0.1;
		},
	};
}
