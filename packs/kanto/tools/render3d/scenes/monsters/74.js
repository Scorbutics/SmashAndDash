// Racaillou : a floating rock with a stern face and two strong rocky arms. Its walk : it bobs, its fists swinging
import { sheet, turn, step as stepOf } from "./common.js";
import { rock, arm, face, front, ROCK, ROCK_PALE } from "./geodude_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const head = new THREE.Group();
	head.position.y = 0.33;
	body.add(head);
	head.add(rock(THREE, S, 0.34, 0.29, 0.28, ROCK, 74, { rough: 0.1 }));
	for (const [x, y, z, r, seed] of [[0.14, 0.24, -0.03, 0.12, 1], [-0.17, 0.2, -0.1, 0.11, 2], [0.05, -0.02, -0.25, 0.13, 3]]) {
		const bump = rock(THREE, S, r, r * 0.8, r, ROCK_PALE, seed);
		bump.position.set(x, y, z);
		head.add(bump);
	}
	// The face : on a smooth front a little out of the facets
	const mask = S.blob(0.27, 0.23, 0.1, "#b2a27e");
	mask.position.set(0, -0.02, 0.21);
	mask.userData.noInk = true;
	head.add(mask);
	const surface = front(THREE, 0.27, 0.23, 0.1);
	face(THREE, S, head, (p, lift) => surface({ x: p.x, y: p.y + 0.02 }, lift).add(new THREE.Vector3(0, -0.02, 0.21)), { y: 0.01, z: 0.31, spread: 0.11, k: 1.28 });
	const arms = [];
	for (const side of [-1, 1]) {
		const a = arm(THREE, S, side, 1.05, 10 + side);
		a.group.position.set(side * 0.3, -0.05, 0.02);
		head.add(a.group);
		arms.push([a, side]);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "racaillou", 41, options, { span: 1.75, y: 0.35 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			body.position.y = step === 0 ? 0 : 0.1;
			head.rotation.z = step * 0.12;
			arms.forEach(([a, side]) => {
				a.group.rotation.x = side * step * 0.55;
				a.fore.rotation.z = side * Math.abs(step) * -0.3;
			});
		},
	};
}
