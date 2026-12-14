// The line of Cadenet (3308 Cadenet, 3309 Verrouillard) : the locks the smiths of the Forges make, that keep what is hidden. The
// first a padlock of brass on two stubby legs : its shackle of steel a hoop on its head, its keyhole its mouth, its eyes above it.
// The second the lock of a strongroom : a broad case of dark iron, riveted at its corners, a heavier shackle on top, the plate of
// brass round its keyhole its mouth ; its two bolts slide out of its sides, its arms, a knob at their ends. It keeps its secrets.
// Kept apart from the base (no lock, no key there ; Obscurine a box of wood with a lens, a camera) and from any ring of keys : a lock
// alone, its keyhole its mouth.
// (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { body, edge, shackle, plate, hole, legs }, kind: "padlock" | "strongroom", k (its size) }
import { turn, step as stepOf, stroke } from "/scenes/chromis/parts.js";

export function buildLock(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const big = spec.kind === "strongroom";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	const legH = (big ? 0.1 : 0.07) * k;
	for (const side of [-1, 1]) {
		const leg = S.box((big ? 0.1 : 0.07) * k, legH, (big ? 0.1 : 0.07) * k, C.legs, 0.4);
		leg.position.set(side * (big ? 0.11 : 0.06) * k, legH / 2, 0);
		body.add(leg);
		legs.push(leg);
	}
	const w = (big ? 0.42 : 0.24) * k, h = (big ? 0.32 : 0.21) * k, d = (big ? 0.18 : 0.13) * k;
	const hull = new THREE.Group();
	hull.position.y = legH + h / 2 - 0.01 * k;
	body.add(hull);
	hull.add(S.box(w, h, d, C.body, big ? 0.3 : 0.5));
	// The shackle : a hoop of steel out of its top, one leg longer (the side that opens)
	const shackle = new THREE.Group();
	shackle.position.y = h / 2 - 0.01 * k;
	hull.add(shackle);
	const sw = (big ? 0.12 : 0.075) * k, sh = (big ? 0.15 : 0.12) * k;
	const arc = [[-sw, 0, 0], [-sw, sh * 0.55, 0], [-sw * 0.75, sh * 0.9, 0], [0, sh * 1.05, 0], [sw * 0.75, sh * 0.9, 0], [sw, sh * 0.55, 0], [sw, 0.01 * k, 0]];
	stroke(THREE, S, shackle, { points: arc, width: (big ? 0.06 : 0.045) * k, thick: (big ? 0.055 : 0.042) * k, color: C.shackle, tip: C.shackle, taper: 1 });
	// The keyhole, its mouth : a round and a slot, on a plate of brass (the padlock is brass already)
	const mouthY = -h * 0.2;
	if (big) {
		const plate = S.box(0.12 * k, 0.14 * k, 0.015 * k, C.plate, 0.35);
		plate.position.set(0, mouthY, d / 2 + 0.005 * k);
		hull.add(plate);
		// Its rivets at the corners, its edges banded
		for (const [x, y] of [[-1, -1], [-1, 1], [1, -1], [1, 1]]) {
			const rivet = S.box(0.035 * k, 0.035 * k, 0.02 * k, C.edge, 0.5);
			rivet.position.set(x * (w / 2 - 0.04 * k), y * (h / 2 - 0.04 * k), d / 2 + 0.004 * k);
			hull.add(rivet);
		}
		for (const y of [-1, 1]) {
			const band = S.box(w * 1.01, 0.025 * k, d * 1.02, C.edge, 0.2);
			band.position.y = y * (h / 2 - 0.012 * k);
			hull.add(band);
		}
	}
	const holeR = (big ? 0.025 : 0.02) * k;
	const hole = S.part(new THREE.CylinderGeometry(holeR, holeR, 0.012, 10, 1), C.hole, { flat: true });
	hole.rotation.x = Math.PI / 2;
	hole.position.set(0, mouthY + holeR * 0.6, d / 2 + (big ? 0.014 : 0.006) * k);
	hole.userData.noInk = true;
	hull.add(hole);
	const slot = S.box(holeR * 0.9, holeR * 2.2, 0.012, C.hole, 0.2, { flat: true });
	slot.position.set(0, mouthY - holeR * 0.7, d / 2 + (big ? 0.014 : 0.006) * k);
	slot.userData.noInk = true;
	hull.add(slot);
	// Its bolts, the arms of the strongroom lock ; the padlock has two little nubs
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * w / 2, big ? -0.02 * k : -h * 0.1, 0);
		hull.add(arm);
		if (big) {
			const bolt = S.box(0.12 * k, 0.06 * k, 0.07 * k, C.shackle, 0.25);
			bolt.position.x = side * 0.05 * k;
			arm.add(bolt);
			const knob = S.box(0.06 * k, 0.09 * k, 0.09 * k, C.plate, 0.4);
			knob.position.x = side * 0.12 * k;
			arm.add(knob);
		} else {
			const nub = S.box(0.04 * k, 0.05 * k, 0.05 * k, C.edge, 0.5);
			nub.position.x = side * 0.015 * k;
			arm.add(nub);
		}
		arms.push(arm);
	}
	S.eyes(THREE, hull, { y: h * 0.12, spread: (big ? 0.09 : 0.06) * k, face: d / 2 + (big ? 0.004 : 0.002), size: (big ? 0.95 : 0.75) * k, blush: null });
	S.ink(root);
	const hullY = hull.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			// (A waddle : the legs, the case rocking, the bolts sliding out and in, the shackle rattling)
			legs[0].rotation.x = step * 0.4;
			legs[1].rotation.x = -step * 0.4;
			hull.position.y = hullY + Math.abs(step) * 0.012 * k;
			hull.rotation.z = step * 0.06;
			for (const [i, arm] of arms.entries()) arm.position.x = (i ? 1 : -1) * (w / 2 + (big ? Math.abs(step) * 0.03 * k : 0));
			shackle.rotation.y = step * 0.15;
		},
	};
}
