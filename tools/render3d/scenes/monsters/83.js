// Canarticho (Farfetch'd), cute, in the manner of Cube World : a plump brown duck, a cream face and belly, a broad yellow
// beak, fierce V brows, a forked tuft on its head, its leek (a white stalk, green leaves) held in its wing, yellow webbed
// feet. The walk : a waddle, the leek swinging. Its character sheet for the map (8 directions, the walk) and a big view
import { sheet, turn, step as stepOf } from "./common.js";
import { plate, chain, accent, block, spike } from "./winged_parts.js";

const BROWN = "#a86c2c", DEEP = "#74461c", CREAM = "#f8dc9c", BEAK = "#fac020", LEEK = "#4ca428", STALK = "#eef4d8";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		block(S, foot, [0.06, 0.11, 0.06], BEAK, [0, 0.07, 0]);
		const web = plate(THREE, S, [[-0.035, -0.02], [-0.11, 0.15], [-0.04, 0.12], [0, 0.18], [0.04, 0.12], [0.11, 0.15], [0.035, -0.02]], BEAK, { depth: 0.04 });
		web.rotation.x = Math.PI / 2;
		web.position.y = 0.022;
		foot.add(web);
		foot.position.set(side * 0.12, 0, 0.02);
		body.add(foot);
		feet.push(foot);
	}
	const torso = new THREE.Group();
	torso.position.y = 0.3;
	body.add(torso);
	torso.add(S.box(0.46, 0.36, 0.45, BROWN, 0.48));
	accent(S, torso, 0.3, 0.24, 0.05, CREAM, 0, -0.04, 0.212);
	const tail = new THREE.Group();
	tail.position.set(0, 0, -0.21);
	for (const [x, y, z] of [[-0.13, 0.08, -0.17], [0, 0.17, -0.19], [0.13, 0.08, -0.17]]) spike(THREE, S, tail, [x * 0.3, -0.02, 0.02], [x, y, z], 0.09, DEEP, 6);
	torso.add(tail);
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		block(S, wing, [0.09, 0.25, 0.28], DEEP, [side * 0.02, -0.09, -0.02], [0.3, 0, 0]);
		wing.position.set(side * 0.23, 0.38, 0);
		body.add(wing);
		wings.push(wing);
	}
	// The leek : across the right wing's hand, the white stalk down, the leaves up and out
	const leek = new THREE.Group();
	leek.position.set(0.3, 0.3, 0.2);
	chain(THREE, S, leek, [[-0.06, -0.2, 0.04], [0.05, 0.14, 0]], 0.08, STALK);
	chain(THREE, S, leek, [[0.05, 0.14, 0], [0.09, 0.32, -0.02]], 0.085, LEEK);
	for (const [x, y, z] of [[0.04, 0.62, -0.06], [0.24, 0.52, -0.02], [0.15, 0.6, 0.04]]) spike(THREE, S, leek, [0.08, 0.27, -0.015], [x, y, z], 0.06, LEEK, 5);
	block(S, leek, [0.12, 0.1, 0.12], DEEP, [-0.03, -0.04, -0.01]);
	body.add(leek);
	const head = new THREE.Group();
	head.position.set(0, 0.68, 0.04);
	body.add(head);
	head.add(S.box(0.46, 0.4, 0.4, BROWN, 0.46));
	accent(S, head, 0.38, 0.18, 0.05, CREAM, 0, -0.08, 0.186);
	// The tuft : two long feathers forked
	for (const [x, y, z, w] of [[-0.2, 0.4, -0.08, 0.085], [0.07, 0.45, -0.05, 0.095], [-0.04, 0.3, 0.1, 0.06]]) spike(THREE, S, head, [x * 0.2, 0.15, 0], [x, y, z], w, BROWN, 6);
	S.eyes(THREE, head, { y: 0.015, spread: 0.115, face: 0.215, size: 0.95, blush: null });
	for (const side of [-1, 1]) accent(S, head, 0.17, 0.04, 0.03, S.PAL.black, side * 0.115, 0.1, 0.215, side * 0.42);
	// The beak : broad and flat, the lower one under it
	block(S, head, [0.22, 0.07, 0.19], BEAK, [0, -0.085, 0.26], [0.12, 0, 0]);
	block(S, head, [0.15, 0.05, 0.12], "#e08c14", [0, -0.135, 0.23], [0.2, 0, 0]);
	S.ink(root);

	const views = sheet(S, "canarticho", 37, options, { span: 1.5, y: 0.52 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			const hop = step === 0 ? 0 : 1;
			feet.forEach((foot, i) => {
				const s = (i === 0 ? 1 : -1) * step;
				foot.position.z = 0.02 + s * 0.09;
				foot.position.y = s > 0 ? 0.045 : 0;
			});
			body.rotation.z = -step * 0.09;
			body.position.y = hop * 0.025;
			wings[0].rotation.z = -hop * (step > 0 ? 0.7 : 0.35);
			leek.rotation.x = step * 0.3;
			head.rotation.z = step * 0.06;
		},
	};
}
