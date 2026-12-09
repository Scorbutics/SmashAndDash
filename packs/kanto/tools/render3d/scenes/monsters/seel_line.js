// The line of Otaria (86 Otaria, 87 Lamantine), in the manner of Cube World : white sea lions, the chest raised on their
// front flippers, the horn on the forehead, the tail up with its fin. Otaria : a pup, big headed, its tongue out.
// Lamantine : longer, the neck high, the long horn, the closed happy eyes, its tail rising in a large fin
import { block, decal, spike, tube, plate, scene } from "./water_parts.js";

const WHITE = "#cdd8ff";
const PALE = "#9aa6f0";
const CREAM = "#f6e4b4";

function flippers(THREE, S, body, x, y, z, size) {
	const list = [];
	for (const side of [-1, 1]) {
		const flipper = new THREE.Group();
		flipper.position.set(side * x, y, z);
		const arm = block(S, flipper, 0.11 * size, 0.2 * size, 0.12 * size, PALE, side * 0.04 * size, -y + 0.13 * size, 0);
		arm.rotation.z = side * 0.55;
		const foot = block(S, flipper, 0.25 * size, 0.065 * size, 0.17 * size, PALE, side * 0.13 * size, -y + 0.035, 0.04 * size);
		foot.rotation.y = -side * 0.35;
		body.add(flipper);
		list.push(flipper);
	}
	return list;
}

function tailFin(THREE, S, parent, size, color) {
	for (const side of [-1, 1]) {
		const fin = plate(THREE, S, parent, [[0, 0], [side * 0.09, 0.11], [side * 0.23, 0.17], [side * 0.22, 0.05], [side * 0.11, -0.04]].map(([x, y]) => [x * size, y * size]), 0.04 * size, color);
		fin.rotation.x = -0.35;
	}
}

export function seel(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// The body : the chest, then lower and thinner to the tail that rises
	block(S, body, 0.42, 0.34, 0.36, WHITE, 0, 0.23, 0.04, 0.5);
	const rear = new THREE.Group();
	rear.position.set(0, 0.18, -0.1);
	body.add(rear);
	const tip = tube(THREE, S, rear, [[0, 0.02, 0], [0.01, -0.05, -0.22], [0.07, 0.04, -0.38], [0.15, 0.22, -0.43]], (t) => 0.16 - t * 0.11, WHITE);
	const fin = new THREE.Group();
	fin.position.copy(tip.curve.getPointAt(1));
	rear.add(fin);
	tailFin(THREE, S, fin, 1, PALE);
	const arms = flippers(THREE, S, body, 0.2, 0.2, 0.1, 1);
	const head = new THREE.Group();
	head.position.set(0, 0.52, 0.14);
	body.add(head);
	block(S, head, 0.46, 0.4, 0.38, WHITE, 0, 0, 0, 0.5);
	block(S, head, 0.3, 0.13, 0.16, CREAM, 0, -0.1, 0.19, 0.48);
	decal(S, head, 0.07, 0.04, 0.03, "#2c2a26", 0, -0.045, 0.27);
	const tongue = block(S, head, 0.11, 0.1, 0.06, "#ec6c86", 0, -0.18, 0.24, 0.4);
	tongue.rotation.x = -0.25;
	for (const side of [-1, 1]) decal(S, head, 0.025, 0.05, 0.025, "#ffffff", side * 0.075, -0.17, 0.272, 0.2);
	S.eyes(THREE, head, { y: 0.03, spread: 0.13, face: 0.196, size: 0.95, blush: "#f08ca0" });
	spike(THREE, S, head, 0.065, 0.2, "#fbfaf2", [0, 0.17, 0.08], [0, 1, 0.45]);
	return scene(S, root, options, { name: "otaria", unit: 36, big: { span: 1.5, y: 0.38 } }, (step) => {
		// The shuffle : a flipper after the other, the chest up, the tail swaying
		arms[0].position.z = 0.1 + step * 0.09;
		arms[1].position.z = 0.1 - step * 0.09;
		body.position.y = step === 0 ? 0 : 0.025;
		rear.rotation.y = step * 0.38;
		fin.rotation.z = step * 0.25;
		head.rotation.z = step * 0.12;
	});
}

export function dewgong(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const spine = new THREE.Group();
	body.add(spine);
	// The neck, high, from the chest
	tube(THREE, S, body, [[0, 0.2, 0.02], [0, 0.34, 0.15], [0, 0.6, 0.18], [0, 0.84, 0.18]], (t) => 0.24 - t * 0.08, WHITE);
	block(S, body, 0.48, 0.34, 0.4, WHITE, 0, 0.23, 0.02, 0.5);
	const rear = new THREE.Group();
	rear.position.set(0, 0.2, -0.1);
	spine.add(rear);
	const tip = tube(THREE, S, rear, [[0, 0.02, 0], [0.02, -0.06, -0.24], [0.1, 0.0, -0.45], [0.2, 0.2, -0.5], [0.28, 0.4, -0.42]], (t) => 0.19 - t * 0.14, WHITE);
	const fin = new THREE.Group();
	fin.position.copy(tip.curve.getPointAt(1));
	rear.add(fin);
	tailFin(THREE, S, fin, 1.5, WHITE);
	const arms = flippers(THREE, S, body, 0.23, 0.24, 0.1, 1.3);
	const head = new THREE.Group();
	head.position.set(0, 0.92, 0.2);
	head.scale.setScalar(1.12);
	body.add(head);
	block(S, head, 0.4, 0.34, 0.36, WHITE, 0, 0, 0, 0.5);
	block(S, head, 0.27, 0.14, 0.2, WHITE, 0, -0.08, 0.17, 0.48);
	decal(S, head, 0.08, 0.045, 0.03, "#2c2a26", 0, -0.035, 0.275);
	decal(S, head, 0.14, 0.025, 0.03, "#a84c62", 0, -0.115, 0.272);
	for (const side of [-1, 1]) {
		// The happy closed eyes : two strokes
		for (const [dx, turn] of [[-0.028, 0.55], [0.028, -0.55]]) {
			const stroke = decal(S, head, 0.075, 0.032, 0.03, "#2c2a26", side * 0.125 + dx, 0.045, 0.19);
			stroke.rotation.z = turn;
		}
		decal(S, head, 0.07, 0.03, 0.02, "#f08ca0", side * 0.15, -0.025, 0.182);
		spike(THREE, S, head, 0.03, 0.11, "#fbfaf2", [side * 0.06, -0.13, 0.24], [0, -1, 0.15]);
		spike(THREE, S, head, 0.06, 0.17, PALE, [side * 0.18, 0.04, -0.05], [side, 0.35, -0.5], { flat: 0.5 });
	}
	spike(THREE, S, head, 0.065, 0.3, "#fbfaf2", [0, 0.14, 0.07], [0, 1, 0.5]);
	return scene(S, root, options, { name: "lamantine", unit: 35, big: { span: 1.85, y: 0.6 } }, (step) => {
		arms[0].position.z = 0.1 + step * 0.1;
		arms[1].position.z = 0.1 - step * 0.1;
		body.position.y = step === 0 ? 0 : 0.03;
		rear.rotation.y = step * 0.35;
		fin.rotation.z = step * 0.3;
		head.rotation.z = step * 0.1;
	});
}
