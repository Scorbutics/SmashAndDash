// Lokhlass (Lapras), in the manner of Cube World : a great blue sea beast, gentle : the long neck, the head with its horn
// and curled ears, the cream belly and throat, the grey shell and its knobs on its back, four wide flippers, a short
// tail. Its walk : it rows with its flippers, the neck swaying
import { block, decal, spike, tube, scene } from "./water_parts.js";

const BLUE = "#1c8cec";
const DEEP = "#1464b0";
const CREAM = "#f8dc8c";
const SHELL = "#8c8ca8";
const SHELL_DEEP = "#5c5878";
const KNOB = "#b4b4cc";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// The trunk, the belly
	block(S, body, 0.66, 0.38, 0.74, BLUE, 0, 0.27, -0.06, 0.5);
	block(S, body, 0.46, 0.24, 0.2, CREAM, 0, 0.22, 0.27, 0.5);
	// The shell : a dome, its rim, the knobs
	block(S, body, 0.7, 0.09, 0.66, KNOB, 0, 0.42, -0.14, 0.45);
	const dome = S.part(new THREE.SphereGeometry(1, 10, 5, 0, Math.PI * 2, 0, Math.PI / 2), SHELL, { facets: true });
	dome.scale.set(0.34, 0.25, 0.32);
	dome.position.set(0, 0.45, -0.15);
	body.add(dome);
	for (const [x, y, z] of [[0, 0.7, -0.15], [-0.19, 0.62, -0.02], [0.19, 0.62, -0.02], [-0.19, 0.62, -0.29], [0.19, 0.62, -0.29], [0, 0.6, -0.39]]) {
		spike(THREE, S, body, 0.085, 0.14, SHELL_DEEP, [x, y - 0.06, z], [x * 1.4, 1, (z + 0.15) * 1.4], { sides: 6 });
	}
	const tail = new THREE.Group();
	tail.position.set(0, 0.2, -0.4);
	body.add(tail);
	tube(THREE, S, tail, [[0, 0, 0], [0, -0.02, -0.14], [0, 0.08, -0.25]], (t) => 0.13 - t * 0.09, BLUE, { rings: 12 });
	// The flippers : four, wide, on the ground
	const flippers = [];
	for (const [side, z, size] of [[-1, 0.19, 1.15], [1, 0.19, 1.15], [-1, -0.29, 0.9], [1, -0.29, 0.9]]) {
		const flipper = new THREE.Group();
		flipper.position.set(side * 0.27, 0.17, z);
		const arm = block(S, flipper, 0.2 * size, 0.1, 0.17 * size, BLUE, side * 0.09, -0.04, 0.01);
		arm.rotation.z = -side * 0.45;
		const paddle = block(S, flipper, 0.28 * size, 0.075, 0.2 * size, BLUE, side * 0.2 * size, -0.125, 0.04);
		paddle.rotation.y = -side * 0.45;
		flipper.userData = { side, z, phase: z > 0 ? side : -side };
		body.add(flipper);
		flippers.push(flipper);
	}
	// The neck, rising from the front, the cream throat along it
	const neck = new THREE.Group();
	neck.position.set(0, 0.34, 0.18);
	body.add(neck);
	tube(THREE, S, neck, [[0, 0, 0], [0, 0.2, 0.1], [0, 0.45, 0.08], [0, 0.68, 0.05]], (t) => 0.17 - t * 0.055, BLUE);
	tube(THREE, S, neck, [[0, -0.07, 0.11], [0, 0.18, 0.19], [0, 0.44, 0.145], [0, 0.62, 0.11]], (t) => 0.1 - t * 0.04, CREAM, { sides: 14 });
	const head = new THREE.Group();
	head.position.set(0, 0.8, 0.09);
	neck.add(head);
	block(S, head, 0.42, 0.34, 0.36, BLUE, 0, 0, 0, 0.48);
	block(S, head, 0.3, 0.14, 0.18, BLUE, 0, -0.075, 0.18, 0.48);
	decal(S, head, 0.16, 0.022, 0.03, "#143c68", 0, -0.115, 0.272);
	for (const side of [-1, 1]) {
		decal(S, head, 0.025, 0.018, 0.02, "#143c68", side * 0.05, -0.045, 0.272);
		// The curled ears : two rolled blocks
		const ear = new THREE.Group();
		ear.position.set(side * 0.22, 0.1, -0.05);
		ear.rotation.z = -side * 0.7;
		block(S, ear, 0.1, 0.2, 0.11, BLUE, 0, 0.07, 0, 0.5);
		block(S, ear, 0.13, 0.11, 0.12, DEEP, side * 0.035, 0.17, 0, 0.5);
		head.add(ear);
	}
	S.eyes(THREE, head, { y: 0.02, spread: 0.12, face: 0.186, size: 0.95, blush: "#f0788c" });
	spike(THREE, S, head, 0.07, 0.22, "#c4c4dc", [0, 0.13, 0.07], [0, 1, 0.35]);
	for (const side of [-1, 1]) {
		const bump = S.blob(0.045, 0.035, 0.045, DEEP);
		bump.position.set(side * 0.08, 0.165, 0.0);
		head.add(bump);
	}
	return scene(S, root, options, { name: "lokhlass", unit: 37.5, big: { span: 2.0, y: 0.65 } }, (step) => {
		for (const flipper of flippers) {
			const { side, z, phase } = flipper.userData;
			flipper.position.z = z + phase * step * 0.08;
			flipper.position.y = 0.17 + (phase * step > 0 ? 0.045 : 0);
			flipper.rotation.y = side * phase * step * 0.2;
		}
		body.position.y = step === 0 ? 0 : 0.025;
		neck.rotation.z = step * 0.07;
		head.rotation.z = -step * 0.1;
		tail.rotation.y = step * 0.35;
	});
}
