// Chenipan (Caterpie), cute, in the manner of Cube World : a big green head raised on its first segment, big eyes ringed
// with yellow, a yellow chin, the red forked antenna on its forehead, its body of soft green segments crawling behind, a
// yellow ring on each side of them, the yellow tip of the tail. Its character sheet for the map and a big view
import { sheet, turn, step as stepOf } from "./common.js";

const GREEN = "#86c83a", GREEN_DEEP = "#5f9a26", YELLOW = "#f6dc4c", RED = "#e8503a";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);

	// The segments, from the one under the head to the tail : [z, size] ; each a soft block, a yellow ring on its sides
	const segments = [];
	const layout = [[0.24, 0.36], [0.02, 0.32], [-0.17, 0.29], [-0.34, 0.25], [-0.48, 0.21]];
	layout.forEach(([z, size], i) => {
		const segment = new THREE.Group();
		segment.add(S.box(size * 1.05, size, size * 0.9, GREEN, 0.45));
		for (const side of [-1, 1]) {
			const ring = S.part(new THREE.CylinderGeometry(size * 0.22, size * 0.22, 0.02, 16), YELLOW, { flat: true });
			ring.rotation.z = Math.PI / 2;
			ring.position.set(side * size * 0.53, size * 0.04, 0);
			ring.userData.noInk = true;
			segment.add(ring);
			const hole = S.part(new THREE.CylinderGeometry(size * 0.1, size * 0.1, 0.02, 12), GREEN_DEEP, { flat: true });
			hole.rotation.z = Math.PI / 2;
			hole.position.set(side * (size * 0.53 + 0.006), size * 0.04, 0);
			hole.userData.noInk = true;
			segment.add(hole);
			// Its little yellow feet
			const foot = S.box(0.06, 0.05, 0.07, YELLOW, 0.45);
			foot.position.set(side * size * 0.3, -size * 0.5 + 0.02, 0.02);
			segment.add(foot);
		}
		if (i === layout.length - 1) {
			// The tail : its yellow tip
			const tip = S.box(size * 0.7, size * 0.6, 0.08, YELLOW, 0.4);
			tip.position.set(0, 0, -size * 0.45);
			segment.add(tip);
		}
		segment.position.set(0, size / 2 + 0.01, z);
		segment.userData.base = [size / 2 + 0.01, z];
		body.add(segment);
		segments.push(segment);
	});
	// The belly of the raised part : yellow, under the head
	const belly = S.box(0.24, 0.2, 0.04, YELLOW, 0.4, { flat: true });
	belly.userData.noInk = true;
	segments[0].add(belly);
	belly.position.set(0, 0.02, 0.165);

	// The head : big, its eyes ringed with yellow, the yellow chin, the red antenna
	const head = new THREE.Group();
	head.position.set(0, 0.5, 0.3);
	body.add(head);
	head.add(S.box(0.52, 0.44, 0.44, GREEN, 0.38));
	const chin = S.box(0.34, 0.12, 0.1, YELLOW, 0.45);
	chin.position.set(0, -0.17, 0.18);
	head.add(chin);
	for (const side of [-1, 1]) {
		const ring = S.box(0.16, 0.21, 0.02, YELLOW, 0.45, { flat: true });
		ring.position.set(side * 0.13, -0.01, 0.222);
		ring.userData.noInk = true;
		head.add(ring);
	}
	S.eyes(THREE, head, { y: -0.01, spread: 0.13, face: 0.235, size: 1.3, blush: null });
	const mouth = S.box(0.08, 0.02, 0.02, GREEN_DEEP, 0.4, { flat: true });
	mouth.position.set(0, -0.135, 0.235);
	mouth.userData.noInk = true;
	head.add(mouth);
	const antenna = new THREE.Group();
	const stem = S.box(0.07, 0.14, 0.07, RED, 0.4);
	stem.position.y = 0.07;
	antenna.add(stem);
	for (const side of [-1, 1]) {
		const branch = S.box(0.065, 0.16, 0.065, RED, 0.4);
		branch.position.set(side * 0.05, 0.19, 0);
		branch.rotation.z = -side * 0.6;
		antenna.add(branch);
	}
	antenna.position.set(0, 0.2, 0.06);
	antenna.rotation.x = 0.2;
	head.add(antenna);
	S.ink(root);

	const views = sheet(S, "chenipan", 38, options, { span: 1.45, y: 0.4 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// The crawl : a wave runs along the segments, the head bobs and sways
			const step = stepOf(view);
			const phase = step * 2.1;
			segments.forEach((segment, i) => {
				const [y, z] = segment.userData.base;
				const lift = i === 0 ? 0 : Math.max(0, Math.sin(phase - i * 1.4)) * 0.07;
				segment.position.set(0, y + lift, z + (i === 0 ? 0 : Math.sin(phase - i * 1.4) * 0.02));
				segment.scale.y = 1 + lift * 0.8;
			});
			head.position.y = 0.5 + (step === 0 ? 0 : 0.02);
			head.rotation.z = -step * 0.06;
			head.rotation.x = step === 0 ? 0 : -0.04;
		},
	};
}
