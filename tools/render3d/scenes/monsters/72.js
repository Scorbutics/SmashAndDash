// Tentacool, cute, in the manner of Cube World : a small jellyfish swimming, its clear blue dome of soft blocks, the two
// big red gems on its top like eyes, the little gem in front, the white beak under it, its two long blue tentacles swaying.
// In the sea the game crops its bottom : the dome and the gems read alone. Its character sheet and a big view
import { sheet, turn } from "./common.js";
import { tentacle, bend, gem } from "./jelly.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const blue = "#2e9cff";
	const white = "#f4f4fa";

	// The dome : a soft block, a smaller one on top for its round shape
	const dome = new THREE.Group();
	dome.position.y = 0.68;
	body.add(dome);
	dome.add(S.box(0.58, 0.32, 0.52, blue, 0.48));
	const top = S.box(0.42, 0.2, 0.38, blue, 0.5);
	top.position.y = 0.2;
	dome.add(top);
	// The gems : two big ones on the top front, like eyes, the small one in the middle of the front
	for (const side of [-1, 1]) {
		const g = gem(THREE, S, { size: 0.18 });
		g.position.set(side * 0.15, 0.13, 0.2);
		g.rotation.x = -0.3;
		g.rotation.y = side * 0.2;
		dome.add(g);
	}
	const small = gem(THREE, S, { size: 0.07, glint: false });
	small.position.set(0, -0.05, 0.27);
	dome.add(small);
	// The beak : white, under the dome, two little fangs in front
	const beak = S.box(0.34, 0.1, 0.3, white, 0.45);
	beak.position.y = -0.18;
	dome.add(beak);
	for (const side of [-1, 1]) {
		const fang = S.box(0.06, 0.1, 0.06, white, 0.4);
		fang.position.set(side * 0.08, -0.25, 0.1);
		fang.rotation.z = side * 0.25;
		dome.add(fang);
	}
	// The tentacles : two long blue ones, from under the beak to the ground
	const tentacles = [];
	for (const side of [-1, 1]) {
		const t = tentacle(THREE, S, { count: 6, length: 0.075, from: 0.11, to: 0.07, color: blue });
		t.group.position.set(side * 0.1, -0.2, 0.0);
		dome.add(t.group);
		tentacles.push({ side, ...t });
	}
	S.ink(root);

	const views = sheet(S, "tentacool", 36, options, { span: 1.4, y: 0.5 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// Swimming : the dome bobs, the tentacles open and close, swaying
			const phase = view.column === undefined ? 1 : view.column;
			const bob = [0.04, 0, -0.02][phase];
			body.position.y = bob;
			const open = [0.12, 0.06, -0.02][phase];
			const sway = [0.12, 0, -0.12][phase];
			for (const { side, joints } of tentacles) bend(joints, { x: 0.08 + sway * side * 0.5, z: side * open, curl: 0.8 });
			dome.rotation.z = [0.04, 0, -0.04][phase];
		},
	};
}
