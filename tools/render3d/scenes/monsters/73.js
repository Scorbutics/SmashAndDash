// Tentacruel, cute, in the manner of Cube World : a big jellyfish swimming, its tall clear blue dome, the two big red
// gems on its sides like eyes and the third one in front, the white beak with its spikes under the dome, a crown of
// many tan tentacles and its two long blue ones swaying. In the sea the game crops its bottom : the dome, the gems and
// the top of the tentacles read alone. Its character sheet and a big view
import { sheet, turn } from "./common.js";
import { tentacle, bend, gem } from "./jelly.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const blue = "#2e9cff";
	const white = "#f4f4fa";
	const tan = "#c49a6c";
	const tanTip = "#8c6444";

	// The dome : tall soft blocks
	const dome = new THREE.Group();
	dome.position.y = 0.98;
	body.add(dome);
	dome.add(S.box(0.78, 0.4, 0.68, blue, 0.48));
	const top = S.box(0.66, 0.3, 0.58, blue, 0.5);
	top.position.y = 0.26;
	dome.add(top);
	const crest = S.box(0.44, 0.14, 0.38, blue, 0.5);
	crest.position.y = 0.42;
	dome.add(crest);
	// The gems : two big ones on the sides of the front, like eyes, a third one low in the middle
	for (const side of [-1, 1]) {
		const g = gem(THREE, S, { size: 0.21 });
		g.position.set(side * 0.22, 0.12, 0.27);
		g.rotation.y = side * 0.3;
		g.rotation.x = -0.15;
		dome.add(g);
	}
	const front = gem(THREE, S, { size: 0.12 });
	front.position.set(0, -0.07, 0.34);
	dome.add(front);
	// The beak : white, under the dome, its spikes all around
	const beak = S.box(0.56, 0.12, 0.5, white, 0.45);
	beak.position.y = -0.24;
	dome.add(beak);
	for (let i = 0; i < 6; i++) {
		const a = (i / 6) * Math.PI * 2 + Math.PI / 6;
		const spike = S.box(0.07, 0.13, 0.07, white, 0.35);
		spike.position.set(Math.sin(a) * 0.24, -0.32, Math.cos(a) * 0.21);
		spike.rotation.set(Math.cos(a) * 0.4, 0, -Math.sin(a) * 0.4);
		dome.add(spike);
	}
	// The tentacles : a crown of tan ones, shorter, and the two long blue ones in front
	const tentacles = [];
	const ring = 8;
	for (let i = 0; i < ring; i++) {
		const a = (i / ring) * Math.PI * 2;
		const t = tentacle(THREE, S, { count: 4, length: 0.1, from: 0.1, to: 0.06, color: tan, tip: tanTip });
		t.group.position.set(Math.sin(a) * 0.2, -0.28, Math.cos(a) * 0.18);
		t.group.rotation.y = a;
		dome.add(t.group);
		tentacles.push({ kind: "ring", index: i, ...t });
	}
	for (const side of [-1, 1]) {
		const t = tentacle(THREE, S, { count: 8, length: 0.09, from: 0.12, to: 0.08, color: blue });
		t.group.position.set(side * 0.13, -0.27, 0.2);
		dome.add(t.group);
		tentacles.push({ kind: "long", side, ...t });
	}
	// A finer stroke on the tentacles (the brush swells too much on their small blocks)
	for (const t of tentacles) {
		S.ink(t.group, 0.7);
		t.group.traverse((child) => { if (child.isMesh) child.userData.noInk = true; });
	}
	S.ink(root);

	const views = sheet(S, "tentacruel", 40, options, { span: 2.0, y: 0.78 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// Swimming : the dome bobs, the crown of tentacles opens and closes, the long ones sway
			const phase = view.column === undefined ? 1 : view.column;
			body.position.y = [0.04, 0, -0.02][phase];
			dome.rotation.z = [0.035, 0, -0.035][phase];
			const open = [0.3, 0.22, 0.12][phase];
			const sway = [0.12, 0, -0.12][phase];
			for (const t of tentacles) {
				if (t.kind === "ring") {
					// Turned to its own direction (rotation.y) : -x opens it outward
					bend(t.joints, { x: -(open + (t.index % 2 ? sway : -sway) * 0.5), curl: 0.6 });
				} else {
					bend(t.joints, { x: 0.12 + sway * t.side * 0.5, z: t.side * (open - 0.12), curl: 0.8 });
				}
			}
		},
	};
}
