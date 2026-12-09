// The line of Molettin (2043 Molettin, 2044 Mortaro, 2045 Meulastre) : the stones that grind the colours. The first a little
// muller, the bell of stone painters grind their pigments with on a slab, on two feet, a ring of blue powder at its base ; the
// second a mortar walking, its pestle held as a club, a puff of pigment over its bowl ; the third a mill of two millstones on
// stout legs, its crank an arm, colour pouring from between the stones. They stomp. (Not a scene : the pipeline renders the
// numbered ones.)
//   spec : { colors: { stone, dark, powder, puff, feet, wood }, kind: "muller" | "mortar" | "mill", k }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildGrind(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	const fr = 0.06 * k;
	for (const side of [-1, 1]) {
		const f = S.box(fr * 1.7, fr, fr * 2, C.feet, 0.4);
		f.position.set(side * 0.12 * k, fr / 2, 0.02);
		body.add(f);
		feet.push(f);
	}
	const hull = new THREE.Group();
	hull.position.y = fr;
	body.add(hull);
	const arms = [];
	let face;
	if (spec.kind === "muller") {
		const base = S.blob(0.19 * k, 0.12 * k, 0.19 * k, C.stone);
		base.position.y = 0.12 * k;
		hull.add(base);
		const ring = S.blob(0.2 * k, 0.025 * k, 0.2 * k, C.powder);
		ring.position.y = 0.02 * k;
		hull.add(ring);
		stroke(THREE, S, hull, { points: [[0, 0.18 * k, 0], [0, 0.3 * k, 0], [0, 0.4 * k, 0]], width: 0.22 * k, thick: 0.22 * k, color: C.stone, taper: 0.45 });
		const knob = S.blob(0.07 * k, 0.06 * k, 0.07 * k, C.stone);
		knob.position.y = 0.42 * k;
		hull.add(knob);
		face = { y: 0.15 * k, z: 0.185 * k, spread: 0.065 * k, size: 0.85 * k };
	} else if (spec.kind === "mortar") {
		const bowl = S.blob(0.24 * k, 0.2 * k, 0.24 * k, C.stone);
		bowl.position.y = 0.2 * k;
		hull.add(bowl);
		const rim = S.box(0.42 * k, 0.06 * k, 0.42 * k, C.stone, 0.45);
		rim.position.y = 0.36 * k;
		hull.add(rim);
		const powder = S.box(0.34 * k, 0.02, 0.34 * k, C.powder, 0.4, { flat: true });
		powder.position.y = 0.39 * k;
		powder.userData.noInk = true;
		hull.add(powder);
		for (const [x, y, z, r] of [[-0.06, 0.46, 0.02, 0.05], [0.04, 0.52, -0.04, 0.04], [0.0, 0.58, 0.0, 0.03]]) {
			const p = S.blob(r * k, r * 0.85 * k, r * k, C.puff);
			p.position.set(x * k, y * k, z * k);
			hull.add(p);
		}
		// The pestle, held as a club
		const club = new THREE.Group();
		club.position.set(0.25 * k, 0.24 * k, 0.04 * k);
		hull.add(club);
		const hand = S.blob(0.06 * k, 0.06 * k, 0.06 * k, C.stone);
		club.add(hand);
		stroke(THREE, S, club, { points: [[0, -0.02 * k, 0], [0.02 * k, 0.12 * k, 0.03 * k], [0.04 * k, 0.28 * k, 0.06 * k]], width: 0.06 * k, thick: 0.06 * k, color: C.dark, tip: C.dark, taper: 2.0 });
		arms.push(club);
		const other = S.blob(0.06 * k, 0.07 * k, 0.06 * k, C.stone);
		other.position.set(-0.25 * k, 0.2 * k, 0.03 * k);
		hull.add(other);
		arms.push(other);
		face = { y: 0.2 * k, z: 0.235 * k, spread: 0.08 * k, size: 0.95 * k };
	} else {
		// Two millstones stacked : flat cylinders, their eye in the middle, a crank on the top one
		const millstone = (y, r, h, color) => {
			const m = S.part(new THREE.CylinderGeometry(r, r, h, 20), color);
			m.position.y = y;
			hull.add(m);
			return m;
		};
		hull.position.y = 0.16 * k;
		const legs = [];
		for (const side of [-1, 1]) {
			const leg = S.box(0.1 * k, 0.18 * k, 0.12 * k, C.dark, 0.4);
			leg.position.set(side * 0.12 * k, -0.06 * k, 0.02);
			hull.add(leg);
			legs.push(leg);
		}
		millstone(0.1 * k, 0.28 * k, 0.12 * k, C.dark);
		millstone(0.23 * k, 0.28 * k, 0.12 * k, C.stone);
		const eye = S.part(new THREE.CylinderGeometry(0.05 * k, 0.05 * k, 0.02, 12), C.feet);
		eye.position.y = 0.295 * k;
		hull.add(eye);
		for (let i = 0; i < 6; i++) {
			const groove = S.box(0.22 * k, 0.008, 0.012, C.dark, 0.3, { flat: true });
			const g = new THREE.Group();
			g.rotation.y = i * Math.PI / 3;
			groove.position.set(0.16 * k, 0.291 * k, 0);
			groove.userData.noInk = true;
			g.add(groove);
			hull.add(g);
		}
		// The crank : up from the top stone, a handle across
		const crank = new THREE.Group();
		crank.position.set(0.18 * k, 0.29 * k, -0.04 * k);
		hull.add(crank);
		stroke(THREE, S, crank, { points: [[0, 0, 0], [0, 0.12 * k, 0], [0.08 * k, 0.14 * k, 0]], width: 0.04 * k, thick: 0.04 * k, color: C.wood, taper: 0.9 });
		const handle = S.box(0.04 * k, 0.1 * k, 0.04 * k, C.wood, 0.4);
		handle.position.set(0.1 * k, 0.17 * k, 0);
		crank.add(handle);
		arms.push(crank);
		// The colour pouring out from between the stones
		stroke(THREE, S, hull, { points: [[-0.24 * k, 0.16 * k, 0.12 * k], [-0.3 * k, 0.1 * k, 0.15 * k], [-0.32 * k, -0.02 * k, 0.16 * k], [-0.32 * k, -0.12 * k, 0.16 * k]], width: 0.06 * k, thick: 0.04 * k, color: C.powder, taper: 0.8 });
		const pile = S.blob(0.08 * k, 0.03 * k, 0.08 * k, C.powder);
		pile.position.set(-0.33 * k, -0.14 * k, 0.16 * k);
		hull.add(pile);
		face = { y: 0.23 * k, z: 0.28 * k + 0.004, spread: 0.08 * k, size: 0.95 * k };
		body.remove(feet[0]); body.remove(feet[1]);
		feet.length = 0;
		feet.push(legs[0], legs[1]);
	}
	S.eyes(THREE, hull, { y: face.y, spread: face.spread, face: face.z, size: face.size, blush: "#e8a090" });
	S.ink(root);
	const hullY = hull.position.y;
	const feetZ = feet.map((f) => f.position.z);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.z = feetZ[0] + step * 0.04 * k;
			feet[1].position.z = feetZ[1] - step * 0.04 * k;
			hull.rotation.z = step * 0.05;
			hull.position.y = hullY + Math.abs(step) * 0.012;
			for (const [i, a] of arms.entries()) a.rotation.x = (i ? step : -step) * 0.3;
		},
	};
}
