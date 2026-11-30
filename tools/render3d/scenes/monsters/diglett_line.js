// The moles of the line of Taupiqueur (50 Taupiqueur, 51 Triopikeur) : a soft brown pillar of a head out of the ground,
// small black eyes, the big pink nose, a ring of broken rocks around it. Triopikeur : three of them, the tall one behind.
// They walk by burrowing : the heads sink and rise in turn, the rocks thrown around
import { v, group, block, paint, ball, oval, scene } from "./kit_kanto.js";

const BROWN = "#98500c", NOSE = "#f0487c";

function mole(THREE, S, parent, radius, height) {
	const g = group(THREE, parent);
	// (a pillar from the ground, its top round)
	const profile = [new THREE.Vector2(0.001, 0), new THREE.Vector2(radius, 0)];
	for (let i = 0; i <= 10; i++) {
		const a = i / 10 * Math.PI / 2;
		profile.push(new THREE.Vector2(Math.max(0.001, Math.cos(a) * radius), height - radius + Math.sin(a) * radius));
	}
	g.add(S.part(new THREE.LatheGeometry(profile, 32), BROWN));
	const face = group(THREE, g, [0, height - radius * 0.9, 0]);
	for (const side of [-1, 1]) {
		const a = side * 0.42;
		const eye = group(THREE, face, [Math.sin(a) * radius, radius * 0.2, Math.cos(a) * radius], [0, a, 0]);
		oval(S, eye, [radius * 0.12, radius * 0.22, radius * 0.07], S.PAL.black, [0, 0, 0]);
		oval(S, eye, [radius * 0.05, radius * 0.065, radius * 0.03], "#ffffff", [-radius * 0.035, radius * 0.09, radius * 0.07]);
	}
	ball(S, face, [radius * 0.52, radius * 0.31, radius * 0.34], NOSE, [0, -radius * 0.28, radius * 0.97]);
	oval(S, face, [radius * 0.14, radius * 0.06, radius * 0.04], "#ffc0d4", [-radius * 0.17, -radius * 0.16, radius * 1.29]);
	return g;
}

// The rocks : a ring of faceted stones, moved around for each step
function rocks(THREE, S, parent, rx, rz, count, size) {
	const ring = group(THREE, parent);
	const rand = S.random(7);
	const stones = [];
	for (let i = 0; i < count; i++) {
		const a = i / count * Math.PI * 2;
		const s = size * (0.75 + rand() * 0.5);
		const stone = S.clump(s, i % 2 ? "#78809c" : "#555a7a", rand, 0);
		stone.userData.home = [Math.sin(a) * rx, s * 0.5, Math.cos(a) * rz];
		stone.position.set(...stone.userData.home);
		ring.add(stone);
		stones.push(stone);
	}
	return stones;
}

function jolt(stones, step) {
	stones.forEach((stone, i) => {
		const [x, y, z] = stone.userData.home;
		const up = step !== 0 && (i % 2 === 0) === (step > 0);
		stone.position.set(x * (up ? 1.08 : 1), y + (up ? 0.045 : 0), z * (up ? 1.08 : 1));
		stone.rotation.y = step * 0.5;
	});
}

export function buildTaupiqueur(THREE, S, options) {
	const root = new THREE.Group();
	const head = mole(THREE, S, root, 0.27, 0.58);
	const stones = rocks(THREE, S, root, 0.37, 0.34, 11, 0.1);
	return scene(S, root, options, { name: "taupiqueur", unit: 32, big: { span: 1.3, y: 0.3 } }, (step) => {
		head.scale.y = 1 + step * 0.13;
		head.rotation.z = -step * 0.1;
		jolt(stones, step);
	});
}

export function buildTriopikeur(THREE, S, options) {
	const root = new THREE.Group();
	const heads = [[0.02, -0.2, 0.25, 0.9], [-0.27, 0.14, 0.23, 0.57], [0.27, 0.2, 0.22, 0.42]].map(([x, z, r, h]) => {
		const head = mole(THREE, S, root, r, h);
		head.position.set(x, 0, z);
		head.rotation.y = x * 0.5;
		return head;
	});
	const stones = rocks(THREE, S, root, 0.6, 0.47, 16, 0.11);
	return scene(S, root, options, { name: "triopikeur", unit: 38, big: { span: 1.9, y: 0.42 } }, (step) => {
		heads.forEach((head, i) => {
			const s = step * [1, -1, 1][i];
			head.scale.y = 1 + s * 0.11;
			head.rotation.z = -s * 0.07;
		});
		jolt(stones, step);
	});
}
