// The line of Herbelin (2057 Herbelin, 2058 Herbier, 2059 Florilège) : the pressed flowers of a herbarium. The first a sheet
// of paper folded in two, standing on its fold, a leaf pressed in it showing at its edge ; the second a book of pressed
// flowers standing half open, its pages its face ; the third a big album wide open, its flowers springing back to life out of
// its pages. They waddle. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { paper, cover, leaf, stem, flowers: [colours], heart, feet }, kind: "sheet" | "book" | "album", k }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildHerbarium(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const f = S.blob(0.05 * k, 0.035 * k, 0.065 * k, C.feet);
		f.position.set(side * 0.1 * k, 0.035 * k, 0.02);
		body.add(f);
		feet.push(f);
	}
	const hull = new THREE.Group();
	hull.position.y = 0.06 * k;
	body.add(hull);
	// A pressed flower, flat on a page (in the plane of the group, facing +z)
	const pressed = (group, x, y, color, size) => {
		stroke(THREE, S, group, { points: [[x, y - size * 1.6, 0.006], [x + size * 0.2, y - size * 0.8, 0.006], [x, y, 0.006]], width: 0.012 * k, thick: 0.004, color: C.stem, taper: 0.8 });
		for (let i = 0; i < 5; i++) {
			const a = i * Math.PI * 2 / 5;
			const petal = S.blob(size * 0.45, size * 0.28, 0.004, color, { flat: true });
			petal.position.set(x + Math.cos(a) * size * 0.45, y + Math.sin(a) * size * 0.45, 0.008);
			petal.rotation.z = a;
			petal.userData.noInk = true;
			group.add(petal);
		}
		const heart = S.blob(size * 0.2, size * 0.2, 0.004, C.heart, { flat: true });
		heart.position.set(x, y, 0.01);
		heart.userData.noInk = true;
		group.add(heart);
	};
	let face;
	if (spec.kind === "sheet") {
		// Two leaves of paper in a V, the fold at the bottom ; the pressed leaf between them
		const w = 0.3 * k, h = 0.34 * k;
		for (const side of [-1, 1]) {
			const sheet = S.box(w, h, 0.012, C.paper, 0.2);
			const g = new THREE.Group();
			g.rotation.x = side * 0.18;
			sheet.position.y = h / 2;
			g.add(sheet);
			hull.add(g);
		}
		const leaf = S.blob(0.08 * k, 0.15 * k, 0.01, C.leaf);
		leaf.position.set(0.12 * k, h * 0.75, 0);
		leaf.rotation.z = -0.5;
		hull.add(leaf);
		stroke(THREE, S, hull, { points: [[0.06 * k, h * 0.55, 0], [0.12 * k, h * 0.75, 0], [0.18 * k, h * 0.95, 0]], width: 0.012 * k, thick: 0.012, color: C.stem, taper: 0.8 });
		face = { y: h * 0.45, z: Math.sin(0.18) * h * 0.45 + 0.012, spread: 0.06 * k, size: 0.8 * k };
	} else {
		// A book standing half open : its two covers spread back, the pages facing forward
		const album = spec.kind === "album";
		const w = (album ? 0.26 : 0.21) * k, h = (album ? 0.34 : 0.3) * k;
		for (const side of [-1, 1]) {
			const half = new THREE.Group();
			half.rotation.y = side * (album ? 0.25 : 0.55);
			hull.add(half);
			const cover = S.box(w, h, 0.02, C.cover, 0.25);
			cover.position.set(side * w / 2, h / 2, -0.012);
			half.add(cover);
			const pages = S.box(w * 0.94, h * 0.94, 0.03, C.paper, 0.2);
			pages.position.set(side * w * 0.48, h / 2, 0.012);
			half.add(pages);
			const front = new THREE.Group();
			front.position.set(0, 0, 0.028);
			half.add(front);
			spec.colors.flowers.forEach((color, i) => {
				if (i % 2 === (side < 0 ? 0 : 1)) pressed(front, side * w * (0.3 + 0.25 * (i % 3) / 2), h * (0.35 + 0.18 * (i % 3)), color, 0.035 * k);
			});
		}
		const spine = S.box(0.04 * k, h, 0.04 * k, C.cover, 0.3);
		spine.position.set(0, h / 2, -0.03);
		hull.add(spine);
		face = { y: h * 0.8, z: 0.05 * k, spread: 0.05 * k, size: 0.75 * k };
		if (album) {
			// Its flowers come back to life : stems out of the pages, blossoms open in the air
			[[-0.12, 0.3, 0.12, 0], [0.1, 0.36, 0.1, 1], [0.0, 0.44, 0.06, 2], [-0.2, 0.2, 0.14, 3], [0.2, 0.22, 0.14, 4]].forEach(([x, y, z, i]) => {
				const color = C.flowers[i % C.flowers.length];
				stroke(THREE, S, hull, { points: [[x * k * 0.6, h * 0.5, 0.03], [x * k * 0.85, (y - 0.06) * k, z * k * 0.6], [x * k, y * k, z * k]], width: 0.018 * k, thick: 0.018 * k, color: C.stem, taper: 0.7 });
				for (let p = 0; p < 5; p++) {
					const a = p * Math.PI * 2 / 5;
					const petal = S.blob(0.035 * k, 0.015 * k, 0.025 * k, color);
					petal.position.set(x * k + Math.cos(a) * 0.03 * k, y * k + 0.01, z * k + Math.sin(a) * 0.03 * k);
					petal.rotation.y = -a;
					hull.add(petal);
				}
				const heart = S.blob(0.018 * k, 0.018 * k, 0.018 * k, C.heart);
				heart.position.set(x * k, y * k + 0.02, z * k);
				hull.add(heart);
			});
		}
	}
	S.eyes(THREE, hull, { y: face.y, spread: face.spread, face: face.z, size: face.size, blush: "#f0a0a8" });
	S.ink(root);
	const hullY = hull.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.z = 0.02 + step * 0.03 * k;
			feet[1].position.z = 0.02 - step * 0.03 * k;
			hull.rotation.z = step * 0.06;
			hull.position.y = hullY + Math.abs(step) * 0.015;
		},
	};
}
