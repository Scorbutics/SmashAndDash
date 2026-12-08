// The line of Pousseau (2011 Pousseau, 2012 Bourgeau, 2013 Aquarose) : a toad that carries a bud on its back, closed like the
// tip of a brush, then half open, its colour bleeding out, then a flower in full bloom whose petals run like watercolour. A
// stubby quadruped, its wide head, darker spots. It waddles. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { skin, spot, belly, feet }, k (its size), bloom: 0 closed .. 2 open, petals: [colours], bud }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildToad(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = S.box(0.12 * k, 0.12 * k, 0.14 * k, C.feet, 0.4);
		leg.position.set(x * 0.17 * k, 0.06 * k, z * 0.15 * k);
		body.add(leg);
		legs.push(leg);
	}
	const torso = new THREE.Group();
	torso.position.y = 0.2 * k;
	body.add(torso);
	torso.add(S.box(0.44 * k, 0.24 * k, 0.46 * k, C.skin, 0.4));
	const belly = S.box(0.34 * k, 0.04 * k, 0.36 * k, C.belly, 0.4);
	belly.position.y = -0.11 * k;
	torso.add(belly);
	for (const [x, z, s] of [[-0.12, -0.1, 0.06], [0.14, 0.02, 0.05], [0.02, -0.17, 0.045], [-0.15, 0.1, 0.04]]) {
		const spot = S.box(s * k, 0.02, s * k, C.spot, 0.45, { flat: true });
		spot.position.set(x * k, 0.121 * k, z * k);
		spot.userData.noInk = true;
		torso.add(spot);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.32 * k, 0.24 * k);
	body.add(head);
	head.add(S.box(0.5 * k, 0.3 * k, 0.32 * k, C.skin, 0.42));
	// Its wide mouth : a line of ink
	const mouth = S.box(0.2 * k, 0.015, 0.02, "#2a2420", 0.4, { flat: true });
	mouth.position.set(0, -0.08 * k, 0.161 * k);
	mouth.userData.noInk = true;
	head.add(mouth);
	S.eyes(THREE, head, { y: 0.01 * k, spread: 0.13 * k, face: 0.162 * k, size: 0.95 * k, blush: C.blush ?? null });
	// The bud on its back
	const plant = new THREE.Group();
	plant.position.set(0, 0.32 * k, -0.06 * k);
	body.add(plant);
	const B = spec.bud;
	if (spec.bloom === 0) {
		// Closed : a brush tip, green at its base, its colour at the tip
		const base = S.blob(0.13 * k, 0.1 * k, 0.13 * k, B.base);
		base.position.y = 0.04 * k;
		plant.add(base);
		stroke(THREE, S, plant, { points: [[0, 0.06 * k, 0], [0, 0.2 * k, -0.01 * k], [0, 0.32 * k, -0.04 * k], [0, 0.4 * k, -0.09 * k]], width: 0.2 * k, thick: 0.2 * k, color: B.base, tip: B.tip, taper: 0.15 });
	} else if (spec.bloom === 1) {
		// Half open : the sepals parting, the colour of the petals bulging between them
		const heart = S.blob(0.13 * k, 0.17 * k, 0.13 * k, B.tip);
		heart.position.y = 0.18 * k;
		plant.add(heart);
		for (let a = 0; a < 5; a++) {
			const g = new THREE.Group();
			g.rotation.y = a * Math.PI * 2 / 5;
			plant.add(g);
			stroke(THREE, S, g, { points: [[0, 0.02 * k, 0.06 * k], [0, 0.14 * k, 0.15 * k], [0, 0.28 * k, 0.14 * k], [0, 0.36 * k, 0.07 * k]], width: 0.1 * k, thick: 0.04 * k, color: B.base, tip: B.base, taper: 0.3 });
		}
		const leaf = S.box(0.3 * k, 0.03 * k, 0.12 * k, B.base, 0.4);
		leaf.position.set(0, 0.02 * k, 0);
		plant.add(leaf);
	} else {
		// In bloom : a ring of big petals, each running from its colour at the heart to a paler wash at its rim, a ring of
		// smaller ones over them, a heart of gold ; leaves under them
		for (let a = 0; a < 4; a++) {
			const leaf = S.blob(0.08 * k, 0.02 * k, 0.16 * k, B.base);
			const g = new THREE.Group();
			g.rotation.y = a * Math.PI / 2 + Math.PI / 4;
			leaf.position.set(0, -0.02 * k, 0.17 * k);
			leaf.rotation.x = 0.45;
			g.add(leaf);
			plant.add(g);
		}
		for (const [n, r, tilt, y, colors] of [[7, 0.3, 0.35, 0.1, B.petals], [5, 0.2, 0.85, 0.17, B.inner]]) {
			for (let a = 0; a < n; a++) {
				const g = new THREE.Group();
				g.rotation.y = a * Math.PI * 2 / n + (n === 5 ? 0.3 : 0);
				g.position.y = y * k;
				plant.add(g);
				const petal = S.blob(0.12 * k, 0.035 * k, r * 0.6 * k, colors[0]);
				petal.position.set(0, 0, r * 0.55 * k);
				petal.rotation.x = -tilt;
				g.add(petal);
				// (The wash at its rim : a paler drop)
				const rim = S.blob(0.08 * k, 0.025 * k, 0.06 * k, colors[1]);
				rim.position.set(0, Math.sin(tilt) * r * 0.85 * k + 0.01, Math.cos(tilt) * r * 0.95 * k);
				rim.rotation.x = -tilt;
				g.add(rim);
			}
		}
		const heart = S.blob(0.08 * k, 0.06 * k, 0.08 * k, B.heart);
		heart.position.y = 0.24 * k;
		plant.add(heart);
		// The watercolour that runs off a petal, down its side
		for (const [x, z] of [[0.2, 0.05], [-0.16, -0.14]]) {
			stroke(THREE, S, torso, { points: [[x * k, 0.12 * k, z * k], [x * 1.15 * k, 0.04 * k, z * k], [x * 1.18 * k, -0.06 * k, z * k]], width: 0.05 * k, thick: 0.02 * k, color: B.petals[0], tip: B.petals[1], taper: 0.6 });
		}
	}
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs[0].position.z = 0.15 * k + step * 0.04 * k;
			legs[3].position.z = -0.15 * k + step * 0.04 * k;
			legs[1].position.z = 0.15 * k - step * 0.04 * k;
			legs[2].position.z = -0.15 * k - step * 0.04 * k;
			body.rotation.z = step * 0.05;
			torso.position.y = 0.2 * k + Math.abs(step) * 0.012;
		},
	};
}
