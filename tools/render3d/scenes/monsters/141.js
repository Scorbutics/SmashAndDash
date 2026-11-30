// Kabutops, in the manner of Cube World : upright, brown, thin and sharp : the crescent shield of its head, the dark
// face and its pale eyes, the two great pale scythes of its arms, the ribbed chest, the spines of its back, the legs
// bent, the pointed tail. Its walk : a stride, the scythes swinging
import { block, decal, spike, plate, tube, scene } from "./water_parts.js";

const BROWN = "#b0743c";
const DEEP = "#6c3c20";
const DARK = "#34241c";
const BLADE = "#e4e8f8";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.14, 0, 0);
		const thigh = block(S, leg, 0.14, 0.23, 0.17, BROWN, side * 0.01, 0.31, -0.02);
		thigh.rotation.x = -0.35;
		const shin = block(S, leg, 0.09, 0.24, 0.1, DEEP, side * 0.02, 0.16, -0.01);
		shin.rotation.x = 0.3;
		block(S, leg, 0.13, 0.07, 0.19, BROWN, side * 0.025, 0.035, 0.05);
		for (const dx of [-0.04, 0.04]) spike(THREE, S, leg, 0.027, 0.09, "#f0e4d0", [side * 0.025 + dx, 0.035, 0.13], [dx, -0.1, 1]);
		body.add(leg);
		legs.push(leg);
	}
	// The body : narrow at the waist, the ribbed chest
	block(S, body, 0.24, 0.18, 0.2, DEEP, 0, 0.42, -0.02);
	block(S, body, 0.38, 0.28, 0.25, BROWN, 0, 0.58, 0);
	for (const y of [0.64, 0.56, 0.48]) decal(S, body, 0.22 - (0.64 - y) * 0.4, 0.025, 0.03, DARK, 0, y, y > 0.5 ? 0.126 : 0.088);
	for (const [y, len] of [[0.67, 0.2], [0.53, 0.18], [0.4, 0.14]]) spike(THREE, S, body, 0.06, len, DEEP, [0, y, -0.1], [0, 0.4, -1], { sides: 5, flat: 0.6 });
	const tail = new THREE.Group();
	tail.position.set(0, 0.38, -0.08);
	body.add(tail);
	tube(THREE, S, tail, [[0, 0, 0], [0, -0.1, -0.16], [0, -0.18, -0.34], [0, -0.17, -0.48]], (t) => 0.085 - t * 0.072, BROWN, { rings: 16, sides: 10 });
	// The arms : a shoulder, and the scythe hanging forward
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.22, 0.66, 0);
		const upper = block(S, arm, 0.2, 0.09, 0.1, DEEP, side * 0.07, -0.04, 0.01);
		upper.rotation.z = -side * 0.5;
		block(S, arm, 0.11, 0.13, 0.12, BROWN, side * 0.17, -0.11, 0.03);
		const scythe = new THREE.Group();
		scythe.position.set(side * 0.18, -0.12, 0.06);
		scythe.rotation.y = -side * 0.75;
		arm.add(scythe);
		// (its plane ahead and down : x of the shape forward)
		const blade = plate(THREE, S, scythe, [[-0.04, 0.06], [0.1, 0.07], [0.22, -0.04], [0.26, -0.22], [0.2, -0.46], [0.15, -0.25], [0.07, -0.13], [-0.04, -0.08]], 0.045, BLADE);
		blade.rotation.y = -Math.PI / 2;
		body.add(arm);
		arms.push(arm);
	}
	// The head : the shield, a wide crescent, its points back and out ; the face low in front
	const head = new THREE.Group();
	head.position.set(0, 0.88, 0.04);
	body.add(head);
	// (two halves swept back : its face seen from the sides too)
	for (const side of [-1, 1]) {
		const half = plate(THREE, S, head, [[0, 0.27], [0.18, 0.23], [0.35, 0.12], [0.47, -0.1], [0.27, -0.01], [0.17, -0.12], [0, -0.17]].map(([x, y]) => [side * x, y]), 0.13, BROWN);
		half.rotation.set(-0.15, side * 0.5, 0, "YXZ");
	}
	block(S, head, 0.1, 0.38, 0.07, DEEP, 0, 0.07, 0.09, 0.4);
	// (seen from a side : the shield sweeps back to a point)
	const crest = plate(THREE, S, head, [[-0.05, 0.25], [0.15, 0.22], [0.38, 0.06], [0.22, 0.04], [0.1, -0.08], [-0.05, -0.1]], 0.1, BROWN);
	crest.rotation.y = Math.PI / 2;
	block(S, head, 0.3, 0.16, 0.15, DARK, 0, -0.07, 0.08, 0.45);
	for (const side of [-1, 1]) {
		const eye = decal(S, head, 0.1, 0.065, 0.04, "#ffffff", side * 0.095, -0.05, 0.16, 0.5);
		eye.rotation.z = side * 0.35;
		decal(S, head, 0.035, 0.045, 0.03, "#c82028", side * 0.085, -0.055, 0.18);
	}
	spike(THREE, S, head, 0.06, 0.13, DEEP, [0, -0.13, 0.12], [0, -1, 0.35]);
	return scene(S, root, options, { name: "kabutops", unit: 39, big: { span: 1.75, y: 0.57 } }, (step) => {
		legs[0].position.z = step * 0.13;
		legs[1].position.z = -step * 0.13;
		legs[0].position.y = step < 0 ? 0.03 : (step > 0 ? -0.035 : 0);
		legs[1].position.y = step > 0 ? 0.03 : (step < 0 ? -0.035 : 0);
		body.position.y = step === 0 ? 0 : 0.035;
		arms[0].rotation.x = step * 0.5;
		arms[1].rotation.x = -step * 0.5;
		head.rotation.z = -step * 0.06;
		tail.rotation.y = step * 0.35;
	});
}
