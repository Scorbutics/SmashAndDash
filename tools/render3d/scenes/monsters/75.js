// Gravalanch : a bigger boulder, jagged, with a toothy grin, four arms and two stubby legs. Its walk : it stomps, the
// arms swinging in turn
import { sheet, turn, step as stepOf } from "./common.js";
import { rock, arm, face, front, ROCK, ROCK_PALE, ROCK_DEEP } from "./geodude_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = rock(THREE, S, 0.15, 0.13, 0.19, ROCK_DEEP, 40 + side);
		foot.position.set(side * 0.2, 0.11, 0.06);
		root.add(foot);
		feet.push(foot);
	}
	const head = new THREE.Group();
	head.position.y = 0.55;
	body.add(head);
	head.add(rock(THREE, S, 0.43, 0.42, 0.37, ROCK, 75, { rough: 0.14 }));
	for (const [x, y, z, r, seed] of [[0.22, 0.34, 0.0, 0.17, 1], [-0.2, 0.36, -0.05, 0.15, 2], [0.0, 0.3, -0.24, 0.18, 3], [0.25, -0.05, -0.3, 0.17, 4], [-0.27, 0.05, -0.27, 0.16, 5], [-0.05, -0.2, -0.3, 0.15, 6], [0.02, 0.43, 0.06, 0.1, 7]]) {
		const bump = rock(THREE, S, r, r * 0.85, r, seed % 2 ? ROCK_PALE : ROCK_DEEP, seed, { rough: 0.2 });
		bump.position.set(x, y, z);
		head.add(bump);
	}
	const mask = S.blob(0.34, 0.31, 0.12, "#b2a27e");
	mask.position.set(0, -0.01, 0.29);
	mask.userData.noInk = true;
	head.add(mask);
	const surface = front(THREE, 0.34, 0.31, 0.12);
	face(THREE, S, head, (p, lift) => surface({ x: p.x, y: p.y + 0.01 }, lift).add(new THREE.Vector3(0, -0.01, 0.29)), { y: 0.06, z: 0.41, spread: 0.14, k: 1.4, grin: true });
	const arms = [];
	// The upper pair raised, the lower pair down by the sides
	for (const [side, upper] of [[-1, true], [1, true], [-1, false], [1, false]]) {
		const a = arm(THREE, S, side, upper ? 1.15 : 0.95, 20 + side + (upper ? 4 : 0));
		const holder = new THREE.Group();
		holder.position.set(side * (upper ? 0.36 : 0.33), upper ? 0.1 : -0.18, upper ? -0.02 : 0.12);
		if (!upper) { holder.rotation.z = -side * 0.85; holder.rotation.y = -side * 0.35; }
		holder.add(a.group);
		head.add(holder);
		arms.push([a, side, upper]);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "gravalanch", 36, options, { span: 2.2, y: 0.55 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.set(-0.2, 0.11 + Math.max(0, step) * 0.09, 0.06 + step * 0.14);
			feet[1].position.set(0.2, 0.11 + Math.max(0, -step) * 0.09, 0.06 - step * 0.14);
			body.position.y = step === 0 ? 0 : 0.06;
			head.rotation.z = step * 0.08;
			arms.forEach(([a, side, upper]) => { a.group.rotation.x = side * step * (upper ? 0.45 : -0.45); });
		},
	};
}
