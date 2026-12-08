// The line of Godetin (2018 Godetin, 2019 Carafon, 2020 Fontaine) : the water the painter rinses in. The first a glass jar of
// rinse water on little feet, a brush leaning in it, the water clouded with the colours rinsed ; the second a big glass jug,
// its handle an arm, its spout a nose ; the third a fountain of stone, three basins stacked, the water spilling from one to
// the next, calm, its eyes half closed. They waddle. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { glass, rim, water, swirl, wood, bristle, stone, moss, feet }, kind: "jar" | "jug" | "fountain", k }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildJar(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	const footR = 0.06 * k;
	for (const side of [-1, 1]) {
		const f = S.blob(footR * 1.1, footR * 0.75, footR * 1.4, C.feet);
		f.position.set(side * 0.11 * k, footR * 0.7, 0.03);
		body.add(f);
		feet.push(f);
	}
	const hull = new THREE.Group();
	body.add(hull);
	const arms = [];
	let face;
	const swirls = (y, r) => {
		// The colours rinsed, curling in the water at its top
		C.swirl.forEach((color, i) => {
			const a = i * 2.1;
			stroke(THREE, S, hull, { points: [[Math.sin(a) * r * 0.5, y, Math.cos(a) * r * 0.5], [Math.sin(a + 0.8) * r * 0.75, y + 0.004, Math.cos(a + 0.8) * r * 0.75], [Math.sin(a + 1.6) * r * 0.55, y + 0.008, Math.cos(a + 1.6) * r * 0.55]], width: 0.04 * k, thick: 0.012, color, taper: 0.5 });
		});
	};
	if (spec.kind === "jar") {
		const h = 0.36 * k, r = 0.17 * k;
		hull.position.y = footR + h / 2;
		hull.add(S.box(r * 2, h, r * 2, C.glass, 0.22));
		// The water seen through the glass : a darker block inside, up to below the rim
		const water = S.box(r * 2.02, h * 0.62, r * 2.02, C.water, 0.22);
		water.position.y = -h * 0.17;
		hull.add(water);
		const rim = S.box(r * 2.04, 0.045 * k, r * 2.04, C.rim, 0.3);
		rim.position.y = h / 2 - 0.01;
		hull.add(rim);
		const top = S.box(r * 1.8, 0.01, r * 1.8, C.water, 0.4, { flat: true });
		top.position.y = h / 2 - 0.012;
		top.userData.noInk = true;
		hull.add(top);
		swirls(h / 2 - 0.004, r);
		// The brush leaning in it, its tuft up
		stroke(THREE, S, hull, { points: [[-0.04 * k, h * 0.1, 0.0], [0.02 * k, h * 0.55, -0.02 * k], [0.08 * k, h * 1.0, -0.05 * k]], width: 0.035 * k, thick: 0.035 * k, color: C.wood, taper: 0.9 });
		stroke(THREE, S, hull, { points: [[0.08 * k, h * 1.0, -0.05 * k], [0.1 * k, h * 1.15, -0.06 * k], [0.12 * k, h * 1.28, -0.08 * k]], width: 0.05 * k, thick: 0.045 * k, color: C.bristle, tip: "#2a2622", taper: 0.25 });
		face = { y: -h * 0.12, z: r + 0.012, spread: 0.065 * k, size: 0.85 * k };
	} else if (spec.kind === "jug") {
		const r = 0.22 * k;
		hull.position.y = footR + 0.04;
		const belly = S.blob(r, r * 1.05, r * 0.95, C.glass);
		belly.position.y = r;
		hull.add(belly);
		const water = S.blob(r * 1.01, r * 0.7, r * 0.96, C.water);
		water.position.y = r * 0.75;
		hull.add(water);
		const neck = S.box(0.17 * k, 0.16 * k, 0.17 * k, C.glass, 0.4);
		neck.position.y = r * 2 + 0.03 * k;
		hull.add(neck);
		const rim = S.box(0.18 * k, 0.045 * k, 0.18 * k, C.rim, 0.45);
		rim.position.y = r * 2 + 0.11 * k;
		hull.add(rim);
		swirls(r * 2 + 0.115 * k, 0.09 * k);
		// The spout : a nose, forward
		const spout = S.box(0.08 * k, 0.06 * k, 0.16 * k, C.rim, 0.45);
		spout.position.set(0, r * 2 + 0.1 * k, 0.12 * k);
		spout.rotation.x = -0.45;
		hull.add(spout);
		// The handle : a loop on its side, an arm ; the other a small hand
		const handle = new THREE.Group();
		handle.position.set(r * 0.9, r * 1.2, 0);
		hull.add(handle);
		stroke(THREE, S, handle, { points: [[0, 0.12 * k, 0], [0.09 * k, 0.1 * k, 0], [0.13 * k, 0.0, 0], [0.1 * k, -0.1 * k, 0], [0.02 * k, -0.14 * k, 0]], width: 0.045 * k, thick: 0.05 * k, color: C.rim, taper: 0.8 });
		arms.push(handle);
		const hand = S.blob(0.05 * k, 0.06 * k, 0.05 * k, C.glass);
		hand.position.set(-r * 1.02, r * 0.9, 0.04);
		hull.add(hand);
		arms.push(hand);
		face = { y: r * 1.25, z: r * 0.95 + 0.004, spread: 0.08 * k, size: 0.95 * k };
	} else {
		// Three basins of stone stacked, smaller up ; the column between them its body, its face on it ; the water spills
		hull.position.y = footR + 0.02;
		const basin = (y, r, h) => {
			const b = S.blob(r, h, r, C.stone);
			b.position.y = y;
			hull.add(b);
			const w = S.blob(r * 0.84, h * 0.3, r * 0.84, C.water, { flat: true });
			w.position.y = y + h * 0.75;
			hull.add(w);
			return b;
		};
		const column = S.box(0.24 * k, 0.5 * k, 0.22 * k, C.stone, 0.4);
		column.position.y = 0.32 * k;
		hull.add(column);
		basin(0.12 * k, 0.32 * k, 0.09 * k);
		basin(0.42 * k, 0.24 * k, 0.07 * k);
		basin(0.64 * k, 0.15 * k, 0.055 * k);
		const jet = S.blob(0.04 * k, 0.07 * k, 0.04 * k, C.water);
		jet.position.y = 0.72 * k;
		hull.add(jet);
		// The water spilling over the rims
		for (const [y, r, a] of [[0.66, 0.15, 0.3], [0.66, 0.15, 2.4], [0.44, 0.24, 1.2], [0.44, 0.24, 4.0], [0.44, 0.24, 5.3]]) {
			const x = Math.sin(a) * r * k, z = Math.cos(a) * r * k;
			stroke(THREE, S, hull, { points: [[x * 0.95, y * k + 0.02, z * 0.95], [x * 1.08, y * k - 0.02, z * 1.08], [x * 1.12, (y - 0.12) * k, z * 1.12]], width: 0.05 * k, thick: 0.02 * k, color: C.water, tip: C.swirl[0], taper: 0.5 });
		}
		// Moss on the lowest basin
		for (const a of [0.8, 2.9, 4.6]) {
			const m = S.blob(0.06 * k, 0.025 * k, 0.05 * k, C.moss);
			m.position.set(Math.sin(a) * 0.3 * k, 0.17 * k, Math.cos(a) * 0.28 * k);
			hull.add(m);
		}
		face = { y: 0.28 * k, z: 0.11 * k + 0.004, spread: 0.055 * k, size: 0.8 * k, calm: true };
	}
	if (face.calm) {
		for (const side of [-1, 1]) {
			const lid = S.box(0.07 * face.size, 0.022, 0.02, "#2a2420", 0.45, { flat: true });
			lid.position.set(side * face.spread, face.y, face.z);
			lid.rotation.z = side * -0.12;
			lid.userData.noInk = true;
			hull.add(lid);
		}
	} else {
		S.eyes(THREE, hull, { y: face.y, spread: face.spread, face: face.z, size: face.size, blush: "#f0a0a8" });
	}
	S.ink(root);
	const hullY = hull.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.z = 0.03 + step * 0.035 * k;
			feet[1].position.z = 0.03 - step * 0.035 * k;
			hull.rotation.z = step * 0.05;
			hull.position.y = hullY + Math.abs(step) * 0.012;
			for (const [i, a] of arms.entries()) a.rotation.x = (i ? step : -step) * 0.2;
		},
	};
}
