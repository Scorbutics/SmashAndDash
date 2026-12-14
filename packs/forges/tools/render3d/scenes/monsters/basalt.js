// The line of Basaltin (3310 Basaltin, 3311 Basaltard) : the basalt of the volcano of the Forges, the lava cooled into columns of
// six sides. The first a single short column, black, its top a paler face, a seam of fire still glowing across it ; two stubby
// legs, two little prisms for hands. The second a cluster of columns fused together, of every height like the steps of a stair, the
// tallest in the middle its face ; the fire glows in the seams between them ; it walks on two short columns.
// Kept apart from the kilns of the base (Braisillon, Fourneau, Fournaise : round, of terracotta and brick, a fire in a mouth or a door)
// and from any slug or heap of coal : prisms of stone, sharp and black, the fire only in their cracks.
// (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { stone, top, dark, seam, glow }, kind: "column" | "cluster", k (its size) }
import { turn, step as stepOf } from "/scenes/chromis/parts.js";

export function buildBasalt(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const big = spec.kind === "cluster";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// A column : a prism of six sides, a flat side to the front, its top face paler
	const prism = (group, r, h, x, z, y0) => {
		const p = S.part(new THREE.CylinderGeometry(r, r * 1.03, h, 6, 1), C.stone);
		p.rotation.y = Math.PI / 6;
		p.position.set(x, y0 + h / 2, z);
		group.add(p);
		const cap = S.part(new THREE.CylinderGeometry(r * 0.97, r * 0.97, 0.014, 6, 1), C.top);
		cap.rotation.y = Math.PI / 6;
		cap.position.set(x, y0 + h + 0.004, z);
		group.add(cap);
		return p;
	};
	// A seam of fire across the front of a column, a short crack of light
	const seam = (group, x, y, z, w, tilt) => {
		const s = S.box(w, 0.026 * k, 0.012, C.seam, 0.2, { flat: true });
		s.position.set(x, y, z);
		s.rotation.z = tilt;
		s.userData.noInk = true;
		group.add(s);
		const g = S.box(w * 0.45, 0.027 * k, 0.013, C.glow, 0.2, { flat: true });
		g.position.set(x, y, z + 0.001);
		g.rotation.z = tilt;
		g.userData.noInk = true;
		group.add(g);
	};
	const legs = [];
	const legH = (big ? 0.1 : 0.06) * k;
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * (big ? 0.1 : 0.055) * k, legH, 0);
		body.add(leg);
		const r = (big ? 0.065 : 0.045) * k;
		const p = S.part(new THREE.CylinderGeometry(r, r, legH, 6, 1), C.dark);
		p.rotation.y = Math.PI / 6;
		p.position.y = -legH / 2;
		leg.add(p);
		legs.push(leg);
	}
	const hull = new THREE.Group();
	hull.position.y = legH - 0.005 * k;
	body.add(hull);
	const hands = [];
	let face, faceR, faceH;
	if (!big) {
		faceR = 0.13 * k; faceH = 0.25 * k;
		face = prism(hull, faceR, faceH, 0, 0, 0);
		seam(hull, 0.02 * k, faceH * 0.22, faceR * 0.87 + 0.004, 0.1 * k, 0.25);
		seam(hull, -0.03 * k, faceH * 0.12, faceR * 0.87 + 0.004, 0.06 * k, -0.4);
		seam(hull, 0.0, faceH * 0.9, faceR * 0.87 + 0.004, 0.08 * k, -0.15);
		for (const side of [-1, 1]) {
			const hand = new THREE.Group();
			hand.position.set(side * (faceR + 0.01 * k), faceH * 0.35, 0);
			hull.add(hand);
			const p = S.part(new THREE.CylinderGeometry(0.03 * k, 0.03 * k, 0.07 * k, 6, 1), C.dark);
			p.rotation.z = side * 0.5;
			p.position.y = -0.02 * k;
			hand.add(p);
			hands.push(hand);
		}
	} else {
		// The cluster : the tallest in the middle, its face ; the others round it, each its height
		faceR = 0.13 * k; faceH = 0.46 * k;
		face = prism(hull, faceR, faceH, 0, 0.02 * k, 0);
		const around = [[-0.2, -0.02, 0.1, 0.34], [0.2, -0.02, 0.1, 0.3], [-0.12, -0.15, 0.1, 0.42], [0.12, -0.15, 0.1, 0.38], [0, -0.2, 0.1, 0.5], [-0.27, 0.02, 0.07, 0.2], [0.27, 0.02, 0.07, 0.24]];
		for (const [x, z, r, h] of around) {
			const g = new THREE.Group();
			hull.add(g);
			prism(g, r * k, h * k, x * k, z * k, 0);
			// (The fire in the seam at its foot)
			seam(g, x * k, h * k * 0.25, z * k + r * k * 0.87 + 0.004, r * k * 0.9, (x > 0 ? 0.3 : -0.3));
			seam(g, x * k, h * k * 0.62, z * k + r * k * 0.87 + 0.004, r * k * 0.6, (x > 0 ? -0.25 : 0.25));
			if (Math.abs(x) > 0.15) hands.push(g);
		}
		seam(hull, 0.03 * k, faceH * 0.16, 0.02 * k + faceR * 0.87 + 0.004, 0.12 * k, 0.2);
		seam(hull, -0.04 * k, faceH * 0.08, 0.02 * k + faceR * 0.87 + 0.004, 0.08 * k, -0.35);
	}
	const faceGroup = new THREE.Group();
	faceGroup.position.set(0, faceH * (big ? 0.68 : 0.6), (big ? 0.02 * k : 0));
	hull.add(faceGroup);
	S.eyes(THREE, faceGroup, { y: 0, spread: (big ? 0.055 : 0.05) * k, face: faceR * 0.866 + 0.003, size: (big ? 0.85 : 0.8) * k, blush: null });
	S.ink(root);
	const hullY = hull.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			// (A heavy tread : the legs, the stone rocking, its hands or its outer columns swinging a little)
			legs[0].rotation.x = step * 0.35;
			legs[1].rotation.x = -step * 0.35;
			hull.position.y = hullY + Math.abs(step) * 0.01 * k;
			hull.rotation.z = step * 0.04;
			for (const [i, hd] of hands.entries()) hd.rotation.x = (i % 2 ? step : -step) * (big ? 0.04 : 0.4);
		},
	};
}
