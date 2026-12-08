// The line of Braisillon (2015 Braisillon, 2016 Fourneau, 2017 Fournaise) : the fire that bakes the colours. The first a
// little pot of terracotta on two feet, an ember glowing in its open top ; the second a squat kiln of brick, its short chimney
// smoking, its belly door aglow ; the third a great bottle kiln that walks, its shoulders dripping with the glazes it fired.
// They waddle. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { clay, rim, brick, mortar, glow, ember, smoke, feet }, kind: "pot" | "kiln" | "bottle", k (its size),
//   glazes: [colours] }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildKiln(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	const footR = 0.07 * k;
	for (const side of [-1, 1]) {
		const f = S.box(footR * 1.7, footR * 1.1, footR * 2.1, C.feet, 0.45);
		f.position.set(side * 0.12 * k, footR * 0.55, 0.02);
		body.add(f);
		feet.push(f);
	}
	const hull = new THREE.Group();
	body.add(hull);
	const arms = [];
	const flames = new THREE.Group();
	let faceZ, faceY, spread, eyeSize;
	// Flames : three licks of fire, the colour of the ember to its glow, ink at the tips
	const fire = (group, y, r) => {
		for (const [x, z, l] of [[0, 0, 1], [-0.5, 0.25, 0.7], [0.5, -0.2, 0.75]]) {
			stroke(THREE, S, group, { points: [[x * r, y, z * r], [x * r * 0.8, y + r * 0.8 * l, z * r * 0.8], [x * r * 0.4 + 0.02, y + r * 1.5 * l, z * r * 0.4 - 0.02]], width: r * 0.55, thick: r * 0.45, color: C.ember, tip: C.glow, taper: 0.15 });
		}
	};
	if (spec.kind === "pot") {
		// A round pot, its rim rolled, open : the ember in it
		const h = 0.34 * k;
		hull.position.y = footR + h / 2;
		hull.add(S.blob(0.2 * k, h / 2, 0.19 * k, C.clay));
		const rim = S.blob(0.16 * k, 0.04 * k, 0.15 * k, C.rim);
		rim.position.y = h / 2 - 0.02;
		hull.add(rim);
		const ember = S.blob(0.11 * k, 0.04 * k, 0.1 * k, C.ember, { flat: true });
		ember.position.y = h / 2 + 0.02;
		hull.add(ember);
		flames.position.y = h / 2 + 0.02;
		hull.add(flames);
		fire(flames, 0, 0.1 * k);
		faceZ = 0.19 * k; faceY = -0.01; spread = 0.07 * k; eyeSize = 0.85 * k;
	} else if (spec.kind === "kiln") {
		// A squat block of brick, a dome over it, a chimney behind ; its door an arch aglow
		const w = 0.46 * k, h = 0.36 * k, d = 0.4 * k;
		hull.position.y = footR + h / 2;
		hull.add(S.box(w, h, d, C.brick, 0.3));
		const dome = S.blob(w * 0.5, h * 0.38, d * 0.5, C.brick);
		dome.position.y = h / 2 - 0.01;
		hull.add(dome);
		for (const [y, x] of [[-0.1, -0.1], [-0.1, 0.12], [0.02, 0.0], [0.13, -0.13], [0.13, 0.1]]) {
			const line = S.box(w * 0.32, 0.014, 0.01, C.mortar, 0.3, { flat: true });
			line.position.set(x * k, y * k, d / 2 + 0.002);
			line.userData.noInk = true;
			hull.add(line);
		}
		const chimney = S.box(0.1 * k, 0.24 * k, 0.1 * k, C.brick, 0.3);
		chimney.position.set(0.1 * k, h / 2 + 0.14 * k, -0.1 * k);
		hull.add(chimney);
		for (const [x, y, z, r] of [[0.1, 0.3, -0.12, 0.06], [0.13, 0.39, -0.18, 0.05], [0.1, 0.46, -0.25, 0.04]]) {
			const puff = S.blob(r * k, r * 0.85 * k, r * k, C.smoke);
			puff.position.set(x * k, h / 2 + y * k, z * k);
			hull.add(puff);
		}
		const door = S.box(0.16 * k, 0.12 * k, 0.03, C.ember, 0.45, { flat: true });
		door.position.set(0, -h * 0.25, d / 2 + 0.005);
		hull.add(door);
		const arch = S.blob(0.08 * k, 0.05 * k, 0.015, C.ember, { flat: true });
		arch.position.set(0, -h * 0.25 + 0.06 * k, d / 2 + 0.005);
		hull.add(arch);
		faceZ = d / 2 + 0.005; faceY = h * 0.15; spread = 0.09 * k; eyeSize = 0.95 * k;
		for (const side of [-1, 1]) {
			const arm = S.box(0.08 * k, 0.12 * k, 0.09 * k, C.brick, 0.4);
			arm.position.set(side * (w / 2 + 0.03 * k), -0.02, 0.02);
			hull.add(arm);
			arms.push(arm);
		}
	} else {
		// A bottle kiln : a wide round base, a neck narrowing, its mouth open on the fire ; the glazes run on its shoulders
		const h = 0.66 * k;
		hull.position.y = footR + 0.03;
		const base = S.blob(0.32 * k, 0.24 * k, 0.3 * k, C.brick);
		base.position.y = 0.22 * k;
		hull.add(base);
		const shoulder = S.blob(0.24 * k, 0.16 * k, 0.23 * k, C.brick);
		shoulder.position.y = 0.42 * k;
		hull.add(shoulder);
		const neck = S.box(0.15 * k, 0.24 * k, 0.15 * k, C.brick, 0.35);
		neck.position.y = 0.6 * k;
		hull.add(neck);
		const lip = S.box(0.22 * k, 0.05 * k, 0.22 * k, C.mortar, 0.4);
		lip.position.y = 0.73 * k;
		hull.add(lip);
		const ember = S.box(0.14 * k, 0.03, 0.14 * k, C.ember, 0.4, { flat: true });
		ember.position.y = 0.755 * k;
		hull.add(ember);
		flames.position.y = 0.75 * k;
		hull.add(flames);
		fire(flames, 0, 0.09 * k);
		// The bands of iron round it
		for (const y of [0.12, 0.3]) {
			const band = S.blob(0.325 * k * (y === 0.3 ? 0.93 : 0.97), 0.022 * k, 0.305 * k * (y === 0.3 ? 0.93 : 0.97), C.mortar);
			band.position.y = y * k;
			hull.add(band);
		}
		const door = S.box(0.15 * k, 0.12 * k, 0.03, C.ember, 0.45, { flat: true });
		door.position.set(0, 0.13 * k, 0.29 * k);
		door.rotation.x = -0.15;
		hull.add(door);
		// The glazes : drips of colour from the shoulders
		spec.glazes.forEach((color, i) => {
			const a = Math.PI * (0.45 + 1.1 * i / Math.max(1, spec.glazes.length - 1));
			const x = Math.sin(a) * 0.235 * k, z = Math.cos(a) * 0.225 * k;
			stroke(THREE, S, hull, { points: [[x * 0.95, 0.5 * k, z * 0.95], [x * 1.05, 0.44 * k, z * 1.05], [x * 1.3, 0.36 * k, z * 1.3], [x * 1.33, 0.29 * k, z * 1.33]], width: 0.07 * k, thick: 0.03 * k, color, taper: 0.55 });
		});
		faceZ = 0.24 * k; faceY = 0.42 * k; spread = 0.08 * k; eyeSize = 1.0 * k;
		for (const side of [-1, 1]) {
			const arm = S.box(0.1 * k, 0.2 * k, 0.11 * k, C.brick, 0.4);
			arm.position.set(side * 0.33 * k, 0.24 * k, 0.03);
			arm.rotation.z = side * 0.2;
			hull.add(arm);
			arms.push(arm);
		}
		// (The face on the shoulder, below the neck)
		const face = new THREE.Group();
		face.position.y = 0;
		hull.add(face);
	}
	S.eyes(THREE, hull, { y: faceY, spread, face: faceZ, size: eyeSize, blush: "#f0a070" });
	S.ink(root);
	const hullY = hull.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.z = 0.02 + step * 0.04 * k;
			feet[1].position.z = 0.02 - step * 0.04 * k;
			hull.rotation.z = step * 0.06;
			hull.position.y = hullY + Math.abs(step) * 0.015;
			for (const [i, a] of arms.entries()) a.rotation.x = (i ? step : -step) * 0.35;
			flames.rotation.z = -step * 0.15;
		},
	};
}
