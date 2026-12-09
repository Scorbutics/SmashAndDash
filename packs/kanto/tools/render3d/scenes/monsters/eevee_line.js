// Évoli and its evolutions (133 Évoli, 134 Aquali, 135 Voltali, 136 Pyroli), in the manner of Cube World : soft blocks on
// four legs, a big head, big eyes, and the signature of each : the long ears, the cream collar and the bushy tail ; the
// fins, the white ruff and the fish tail of Aquali ; the spikes and the white collar of Voltali ; the cream fluff of
// Pyroli. The walk : a trot, the tail swaying. (Not a scene)
import { sheet } from "./common.js";
import { block, flat, ball, taper, spike, irisEyes, quadruped } from "./mammals_kit.js";

// The body they share : "o" : { fur, paw, legs }
function base(THREE, S, o) {
	const legs = o.legs ?? 0.16;
	const q = quadruped(THREE, S, {
		leg: [0.1, legs, 0.11], legColor: o.fur, paw: o.paw, hips: [0.12, 0.13, -0.18], center: 0.08, stride: 0.08,
		torso: { size: [0.34, 0.28, 0.46], color: o.fur, y: legs + 0.14, z: -0.04 },
		head: { size: [0.5, 0.4, 0.38], color: o.fur, y: legs + 0.44, z: 0.2 },
	});
	return { ...q, legs: q.legs, y: legs };
}

// The face : the muzzle, the nose, the mouth, the eyes (seen from the sides too)
function face(THREE, S, head, { iris, muzzle, nose = "#3a2420", size = 1.15, white = null }) {
	block(S, head, [0.18, 0.1, 0.08], muzzle, [0, -0.11, 0.18]);
	flat(S, head, [0.05, 0.032, 0.025], nose, [0, -0.085, 0.222]);
	flat(S, head, [0.06, 0.016, 0.02], "#7a3830", [0, -0.133, 0.22]);
	irisEyes(THREE, S, head, { y: 0.01, spread: 0.135, face: 0.192, size, iris, white, tilt: 0.05 });
	for (const side of [-1, 1]) {
		flat(S, head, [0.018, 0.11, 0.07], iris, [side * 0.249, 0.01, 0.1]);
		flat(S, head, [0.012, 0.032, 0.026], "#ffffff", [side * 0.259, 0.04, 0.115]);
	}
}

// A collar of soft clumps around the neck
function ruff(S, parent, [y, z], r, s, color, facets = true) {
	for (let i = 0; i < 11; i++) {
		const a = i / 11 * Math.PI * 2 + Math.PI / 2;
		const front = Math.max(0, -Math.sin(a));
		ball(S, parent, [s * (1 + front * 0.35), s * (1 + front * 0.35), s], color,
			[Math.cos(a) * r, y + Math.sin(a) * r * 0.62, z + front * 0.09], [a, a * 2, 0], { facets });
	}
}

function finish(THREE, S, options, q, tail, o) {
	S.ink(q.root);
	return {
		root: q.root,
		views: sheet(S, o.name, o.unit, options, o.big),
		pose(view) { q.pose(view, (step) => { tail.rotation.y = step * 0.3; tail.rotation.z = step * 0.08; }); },
	};
}

export function build133(THREE, S, options) {
	const fur = "#b87434", deep = "#6c3c24", cream = "#f6e0ac";
	const q = base(THREE, S, { fur, paw: deep });
	const { head, body } = q;
	face(THREE, S, head, { iris: "#4a2418", muzzle: fur, size: 1.2 });
	ruff(S, body, [0.43, 0.15], 0.19, 0.095, cream);
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.13, h: 0.46, color: fur, tip: deep, cut: 0.72, inner: deep, at: [side * 0.17, 0.12, -0.05], rotation: [-0.16, 0, -side * 0.78], flatten: 0.5 });
	}
	// The tuft of its forehead
	for (const [x, a] of [[-0.05, 0.5], [0.04, -0.3]]) spike(THREE, S, head, { r: 0.065, h: 0.13, color: fur, at: [x, 0.17, 0.12], rotation: [0.5, 0, a] });
	const tail = new THREE.Group();
	tail.position.set(0, 0.34, -0.25);
	body.add(tail);
	const points = [[0, -0.02, 0.03], [0, 0.06, -0.14], [0, 0.22, -0.26], [0, 0.46, -0.3]];
	const radius = (t) => t < 0.65 ? 0.05 + t * 0.2 : 0.18 * Math.pow((1 - t) / 0.35, 0.6) + 0.006;
	taper(THREE, S, tail, points, radius, fur, { range: [0, 0.68] });
	taper(THREE, S, tail, points, radius, cream, { range: [0.67, 1] });
	return finish(THREE, S, options, q, tail, { name: "evoli", unit: 33, big: { span: 1.5, y: 0.45 } });
}

export function build134(THREE, S, options) {
	const blue = "#2880f0", deep = "#2c78b0", white = "#f4f8f4", cream = "#f4e49c", fin = "#2cac8c";
	const q = base(THREE, S, { fur: blue, paw: blue, legs: 0.2 });
	const { head, body, torso } = q;
	face(THREE, S, head, { iris: "#1c2c54", muzzle: blue, nose: "#1c2c54", size: 1.05, white: "#ffffff" });
	// The ruff : a white collar of three-pointed petals
	for (let i = 0; i < 9; i++) {
		const a = i / 9 * Math.PI * 2 - Math.PI / 2;
		spike(THREE, S, body, { r: 0.12, h: 0.22, color: white, at: [Math.cos(a) * 0.13, 0.5 + Math.sin(a) * 0.09, 0.15 - Math.sin(a) * 0.02], rotation: [Math.sin(a) > 0 ? -0.35 : 0.35, 0, a - Math.PI / 2], flatten: 0.4 });
	}
	// The ears : fins, cream with their green edge ; the fin of the head
	for (const side of [-1, 1]) {
		const ear = new THREE.Group();
		ear.position.set(side * 0.2, 0.07, -0.02);
		ear.rotation.set(-0.15, side * 0.2, -side * 1.05);
		head.add(ear);
		spike(THREE, S, ear, { r: 0.15, h: 0.36, color: cream, tip: fin, cut: 0.66, at: [0, 0, 0], flatten: 0.22 });
		spike(THREE, S, ear, { r: 0.05, h: 0.26, color: fin, at: [-side * 0.06, 0.02, -0.025], rotation: [0, 0, side * 0.32], flatten: 0.4 });
	}
	spike(THREE, S, head, { r: 0.12, h: 0.28, color: fin, at: [0, 0.17, 0.02], rotation: [-0.45, Math.PI / 2, 0], flatten: 0.2 });
	// The crest along the back
	for (const [z, h] of [[0.06, 0.13], [-0.07, 0.12], [-0.19, 0.1]]) spike(THREE, S, torso, { r: 0.08, h, color: deep, at: [0, 0.12, z], rotation: [-0.6, Math.PI / 2, 0], flatten: 0.25 });
	// The long tail, its fish fin
	const tail = new THREE.Group();
	tail.position.set(0, 0.33, -0.25);
	body.add(tail);
	const pivot = new THREE.Group();
	pivot.rotation.y = 0.45;
	tail.add(pivot);
	const points = [[0, 0, 0.04], [0, -0.05, -0.18], [0, 0.03, -0.35], [0, 0.22, -0.43], [0, 0.38, -0.4]];
	taper(THREE, S, pivot, points, (t) => 0.11 * (1 - t * 0.72), blue);
	for (const side of [-1, 1]) {
		const blade = new THREE.Group();
		blade.position.set(0, 0.36, -0.4);
		blade.rotation.set(0.15, 0.6, -side * 0.75);
		pivot.add(blade);
		spike(THREE, S, blade, { r: 0.12, h: 0.27, color: blue, tip: deep, cut: 0.68, at: [0, 0, 0], flatten: 0.28 });
	}
	return finish(THREE, S, options, q, tail, { name: "aquali", unit: 39, big: { span: 1.7, y: 0.5 } });
}

export function build135(THREE, S, options) {
	const yellow = "#fcd820", deep = "#e8a414", white = "#f4f4f8", black = "#342c30";
	const q = base(THREE, S, { fur: yellow, paw: deep, legs: 0.22 });
	const { head, body, torso } = q;
	face(THREE, S, head, { iris: "#2c1c24", muzzle: yellow, size: 1.0, white: "#ffffff" });
	// The collar of white needles
	for (let i = 0; i < 12; i++) {
		const a = i / 12 * Math.PI * 2;
		spike(THREE, S, body, { r: 0.085, h: 0.25, color: white, at: [Math.cos(a) * 0.12, 0.52 + Math.sin(a) * 0.09, 0.14 - Math.sin(a) * 0.02], rotation: [-0.55, 0, a - Math.PI / 2], flatten: 0.6 });
	}
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.11, h: 0.46, color: yellow, tip: black, cut: 0.76, inner: black, at: [side * 0.16, 0.12, -0.05], rotation: [-0.2, 0, -side * 0.55], flatten: 0.5 });
		// (the spikes of the cheeks)
		spike(THREE, S, head, { r: 0.07, h: 0.17, color: yellow, at: [side * 0.22, -0.06, -0.06], rotation: [-0.3, 0, -side * 1.7] });
	}
	for (const [x, a] of [[-0.07, 0.35], [0.01, -0.05], [0.09, -0.45]]) spike(THREE, S, head, { r: 0.065, h: 0.16, color: yellow, at: [x, 0.17, 0.04], rotation: [-0.5, 0, a] });
	// The spiky fur of the back and of the rump
	for (const [x, y, z, h, rx, rz] of [
		[-0.13, 0.08, -0.04, 0.2, -0.9, 0.5], [0.13, 0.08, -0.04, 0.2, -0.9, -0.5], [0, 0.12, -0.08, 0.22, -0.85, 0],
		[-0.15, 0.03, -0.17, 0.24, -1.2, 0.8], [0.15, 0.03, -0.17, 0.24, -1.2, -0.8], [0, 0.1, -0.2, 0.26, -1.05, 0],
		[-0.1, -0.05, -0.2, 0.2, -1.65, 0.6], [0.1, -0.05, -0.2, 0.2, -1.65, -0.6],
	]) spike(THREE, S, torso, { r: 0.09, h, color: yellow, at: [x, y, z], rotation: [rx, 0, rz] });
	const tail = new THREE.Group();
	tail.position.set(0, 0.42, -0.26);
	body.add(tail);
	for (const [rx, rz, h] of [[-0.6, 0, 0.34], [-0.9, 0.6, 0.26], [-0.9, -0.6, 0.26]]) spike(THREE, S, tail, { r: 0.1, h, color: yellow, tip: "#fff08c", cut: 0.65, at: [0, 0, 0], rotation: [rx, 0, rz] });
	return finish(THREE, S, options, q, tail, { name: "voltali", unit: 39, big: { span: 1.7, y: 0.52 } });
}

export function build136(THREE, S, options) {
	const red = "#ee5a1c", deep = "#b83818", cream = "#fbdc8c";
	const q = base(THREE, S, { fur: red, paw: deep, legs: 0.2 });
	const { head, body } = q;
	face(THREE, S, head, { iris: "#2c1418", muzzle: red, size: 1.05, white: "#fff6e4" });
	ruff(S, body, [0.47, 0.14], 0.2, 0.12, cream);
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.12, h: 0.42, color: red, inner: "#5c201c", at: [side * 0.18, 0.11, -0.05], rotation: [-0.16, 0, -side * 0.75], flatten: 0.5 });
	}
	// The tuft on the head, cream
	for (const [x, y, z, s] of [[0, 0.22, 0.06, 0.12], [0.02, 0.3, 0.01, 0.095], [-0.01, 0.36, 0.06, 0.06]]) ball(S, head, [s, s, s], cream, [x, y, z], [0, 0, 0], { facets: true });
	const tail = new THREE.Group();
	tail.position.set(0, 0.36, -0.26);
	body.add(tail);
	for (const [x, y, z, s] of [[0, 0.03, -0.05, 0.11], [0, 0.13, -0.15, 0.17], [0, 0.28, -0.19, 0.19], [0.01, 0.44, -0.16, 0.13], [0, 0.55, -0.11, 0.07]]) ball(S, tail, [s, s, s], cream, [x, y, z], [y, x, z], { facets: true });
	return finish(THREE, S, options, q, tail, { name: "pyroli", unit: 38, big: { span: 1.75, y: 0.52 } });
}
