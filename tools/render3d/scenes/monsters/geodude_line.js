// What the line of Racaillou shares (74 Racaillou, 75 Gravalanch, 76 Grolem) : faceted rocks, rocky arms with their
// fists, the stern eyes
import { oval, decal } from "./surface.js";

export const ROCK = "#a89878";
export const ROCK_PALE = "#bcae8c";
export const ROCK_DEEP = "#807058";
const INK = "#261c12";

// A faceted rock (an ellipsoid of radii r, its vertices moved a little, seeded)
export function rock(THREE, S, rx, ry, rz, color, seed, { detail = 1, rough = 0.12 } = {}) {
	const rand = S.random(seed);
	const geometry = new THREE.IcosahedronGeometry(1, detail);
	const position = geometry.attributes.position;
	const moved = new Map();
	for (let i = 0; i < position.count; i++) {
		const key = `${position.getX(i).toFixed(4)},${position.getY(i).toFixed(4)},${position.getZ(i).toFixed(4)}`;
		if (!moved.has(key)) moved.set(key, 1 - rough / 2 + rand() * rough);
		const k = moved.get(key);
		position.setXYZ(i, position.getX(i) * k * rx, position.getY(i) * k * ry, position.getZ(i) * k * rz);
	}
	geometry.computeVertexNormals();
	return S.part(geometry, color, { facets: true, steps: 3 });
}

// A rocky arm from the origin out to the side "side" (1 : right) : the upper arm, the forearm up to the fist and its
// fingers. "k" : its size
export function arm(THREE, S, side, k, seed) {
	const group = new THREE.Group();
	const upper = S.box(0.2 * k, 0.12 * k, 0.13 * k, ROCK, 0.3);
	upper.position.set(side * 0.08 * k, -0.01 * k, 0);
	upper.rotation.z = -side * 0.25;
	group.add(upper);
	const fore = new THREE.Group();
	fore.position.set(side * 0.18 * k, -0.04 * k, 0);
	group.add(fore);
	const lower = S.box(0.12 * k, 0.17 * k, 0.12 * k, ROCK_DEEP, 0.3);
	lower.position.set(side * 0.03 * k, 0.06 * k, 0.02 * k);
	lower.rotation.z = -side * 0.4;
	fore.add(lower);
	const fist = rock(THREE, S, 0.13 * k, 0.12 * k, 0.13 * k, ROCK_PALE, seed, { rough: 0.16 });
	fist.position.set(side * 0.08 * k, 0.17 * k, 0.03 * k);
	fore.add(fist);
	for (const t of [-1, 0, 1]) {
		const finger = S.box(0.05 * k, 0.07 * k, 0.06 * k, ROCK_PALE, 0.4);
		finger.position.set(side * 0.08 * k + t * 0.065 * k, 0.15 * k, 0.14 * k);
		fore.add(finger);
	}
	return { group, fore };
}

// The face on a front : stern eyes under heavy brows, a mouth ("grin" : teeth shown). "project" : the surface it is
// wrapped on, "z" : its front, at the height y
export function face(THREE, S, parent, project, { y = 0, z, spread = 0.11, k = 1, grin = false, iris = INK }) {
	const on = (points, color, u, v, lift) => decal(THREE, S, parent, project, points, color, [u, y + v, z], { lift, normal: [0, 0, 1] });
	for (const side of [-1, 1]) {
		const u = side * spread;
		on([[-0.065, side * -0.02 + 0.025], [0.065, side * 0.02 + 0.025], [0.052, -0.05], [-0.052, -0.05]].map(([a, b]) => [a * k, b * k]), INK, u, 0, 0.008);
		on([[-0.05, side * -0.016 + 0.01], [0.05, side * 0.016 + 0.01], [0.04, -0.038], [-0.04, -0.038]].map(([a, b]) => [a * k, b * k]), "#ffffff", u, 0, 0.014);
		on(oval(0.02 * k, 0.026 * k), iris, u - side * 0.012 * k, -0.014 * k, 0.02);
		// The brow : its inner end down
		const c = Math.cos(side * 0.3), t = Math.sin(side * 0.3);
		on([[-0.085, -0.022], [0.085, -0.022], [0.085, 0.022], [-0.085, 0.022]].map(([a, b]) => [(a * c - b * t) * k, (a * t + b * c) * k]), "#54442e", u, 0.068 * k, 0.026);
	}
	if (grin) {
		on([[-0.13, 0.035], [0.13, 0.035], [0.09, -0.045], [-0.09, -0.045]].map(([a, b]) => [a * k, b * k]), INK, 0, -0.14 * k, 0.01);
		for (const t of [-1, 1]) on([[-0.045, 0.026], [0.04, 0.026], [0.03, -0.012], [-0.032, -0.012]].map(([a, b]) => [a * k, b * k]), "#ffffff", t * 0.05 * k, -0.135 * k, 0.017);
	} else {
		on([[-0.075, -0.02], [0, 0.012], [0.075, -0.02], [0.065, 0.01], [0, 0.038], [-0.065, 0.01]].map(([a, b]) => [a * k, b * k]), INK, 0, -0.14 * k, 0.012);
	}
}

// The projection straight along z on the front of an ellipsoid of radii (rx, ry, rz)
export function front(THREE, rx, ry, rz) {
	return (p, lift) => new THREE.Vector3(p.x, p.y, rz * Math.sqrt(Math.max(0.04, 1 - (p.x / rx) ** 2 - (p.y / ry) ** 2)) + lift);
}
