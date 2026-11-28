// The body that Bulbizarre, Herbizarre and Florizarre share (scenes/monsters/1.js, 2.js, 3.js) : a stubby quadruped
// in the manner of Cube World, a big wide head with red eyes and little ears, dark spots on its blue-green skin, a group
// on its back for the plant of the stage (the bulb, the bud, the flower). Its walk : the diagonal legs together, a bounce
import { turn, step as stepOf } from "./common.js";

// The red eyes of the line : a white of the eye, the red iris on its inner side, a white glint
export function redEyes(THREE, S, head, { y = 0, spread = 0.15, face = 0.23, size = 1, brow = null } = {}) {
	for (const side of [-1, 1]) {
		const white = S.box(0.1 * size, 0.11 * size, 0.03, S.PAL.white, 0.45, { flat: true });
		white.position.set(side * spread, y, face);
		white.userData.noInk = true;
		head.add(white);
		const iris = S.box(0.07 * size, 0.1 * size, 0.03, "#d22c3a", 0.45, { flat: true });
		iris.position.set(side * (spread - 0.018 * size), y - 0.004 * size, face + 0.01);
		iris.userData.noInk = true;
		head.add(iris);
		const pupil = S.box(0.03 * size, 0.06 * size, 0.02, S.PAL.black, 0.45, { flat: true });
		pupil.position.set(side * (spread - 0.022 * size), y - 0.01 * size, face + 0.022);
		pupil.userData.noInk = true;
		head.add(pupil);
		const glint = S.box(0.025 * size, 0.03 * size, 0.02, "#ffffff", 0.45, { flat: true });
		glint.position.set(side * (spread - 0.032 * size), y + 0.025 * size, face + 0.032);
		glint.userData.noInk = true;
		head.add(glint);
		if (brow) {
			// A stern brow (the later stages) : a dark block over the eye, tilted in
			const b = S.box(0.11 * size, 0.025 * size, 0.03, brow, 0.4, { flat: true });
			b.position.set(side * spread, y + 0.07 * size, face + 0.012);
			b.rotation.z = side * 0.3;
			b.userData.noInk = true;
			head.add(b);
		}
	}
}

// A flat accent (no ink) : a spot, a stripe
export function flat(S, parent, w, h, d, color, [x, y, z], rotation = [0, 0, 0]) {
	const mesh = S.box(w, h, d, color, 0.45, { flat: true });
	mesh.position.set(x, y, z);
	mesh.rotation.set(...rotation);
	mesh.userData.noInk = true;
	parent.add(mesh);
	return mesh;
}

// The quadruped. "o" : the sizes of the stage (k : the scale of the body, skin, spot, headSize, legs, ears, brow)
export function quadruped(THREE, S, o) {
	const k = o.k ?? 1;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// (The head ahead of the body : the whole moved back, so it turns around its middle)
	body.position.z = -(o.center ?? 0.1) * k;
	const legH = 0.15 * k * (o.legs ?? 1);
	const legs = [];
	// The legs : front left, front right, back left, back right ; a toe of claws at the front of each
	for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = new THREE.Group();
		const w = 0.15 * k * (z > 0 ? (o.frontLegs ?? 1) : 1);
		const block = S.box(w, legH, 0.16 * k, o.skin, 0.42);
		block.position.y = legH / 2;
		leg.add(block);
		for (const t of [-1, 0, 1]) flat(S, leg, 0.025 * k, 0.03 * k, 0.02, S.PAL.white, [t * w * 0.28, 0.025 * k, 0.08 * k + 0.005]);
		leg.position.set(x * 0.15 * k, 0, z * 0.13 * k);
		leg.userData.base = [x * 0.15 * k, 0, z * 0.13 * k];
		body.add(leg);
		legs.push(leg);
	}
	const torsoH = 0.28 * k;
	const torso = S.box(0.44 * k, torsoH, 0.5 * k, o.skin, 0.4);
	torso.position.set(0, legH + torsoH / 2 - 0.04 * k, -0.02 * k);
	body.add(torso);
	const back = legH + torsoH - 0.04 * k;
	// The spots of the skin
	for (const [x, y, z, w] of o.spots ?? [[0.222, 0.26, 0.05, 0.09], [-0.222, 0.3, -0.1, 0.08], [0.222, 0.32, -0.14, 0.06], [-0.222, 0.22, 0.08, 0.06]]) {
		flat(S, body, 0.02, w * k, w * k * 1.2, o.spot, [x * k, y * k, z * k]);
	}
	const head = new THREE.Group();
	const hs = o.headSize ?? 1;
	head.position.set(0, legH + 0.26 * k, 0.26 * k);
	body.add(head);
	const hw = 0.6 * k * hs, hh = 0.42 * k * hs, hd = 0.44 * k * hs;
	head.add(S.box(hw, hh, hd, o.skin, 0.36));
	// The cheeks and the chin a little paler
	flat(S, head, hw * 0.62, hh * 0.16, 0.02, o.pale ?? o.skin, [0, -hh * 0.42, hd / 2 + 0.035 * k]);
	// The muzzle : wide, a little lower, the mouth across it
	const muzzle = S.box(hw * 0.82, hh * 0.42, 0.08 * k, o.skin, 0.45);
	muzzle.position.set(0, -hh * 0.27, hd / 2);
	head.add(muzzle);
	flat(S, head, hw * 0.46, 0.028 * k, 0.02, "#2f3a32", [0, -hh * 0.3, hd / 2 + 0.042 * k]);
	for (const side of [-1, 1]) flat(S, head, 0.04 * k, 0.028 * k, 0.02, "#2f3a32", [side * hw * 0.24, -hh * 0.27, hd / 2 + 0.042 * k], [0, 0, side * 0.5]);
	for (const side of [-1, 1]) flat(S, head, 0.022 * k, 0.018 * k, 0.02, "#3c4a40", [side * 0.04 * k, -hh * 0.2, hd / 2 + 0.042 * k]);
	// Spots on the forehead
	flat(S, head, 0.09 * k, 0.02, 0.07 * k, o.spot, [0.08 * k * hs, hh / 2 + 0.002, 0.06 * k]);
	flat(S, head, 0.06 * k, 0.02, 0.05 * k, o.spot, [-0.12 * k * hs, hh / 2 + 0.002, -0.04 * k]);
	// The ears : little blocks at the top corners, out and back
	const ears = o.ears ?? 1;
	for (const side of [-1, 1]) {
		const ear = S.box(0.11 * k * ears, 0.13 * k * ears, 0.07 * k, o.skin, 0.4);
		ear.position.set(side * hw * 0.36, hh / 2 + 0.03 * k * ears, -0.04 * k);
		ear.rotation.z = -side * 0.45;
		head.add(ear);
		flat(S, ear, 0.06 * k * ears, 0.08 * k * ears, 0.02, o.earInside ?? o.spot, [0, 0, 0.036 * k]);
	}
	redEyes(THREE, S, head, { y: -hh * 0.02, spread: hw * 0.28, face: hd / 2 + 0.005, size: 1.15 * k * hs, brow: o.brow });
	// The plant of the stage goes there (its root on the top of the back)
	const plant = new THREE.Group();
	plant.position.set(0, back, -0.06 * k);
	body.add(plant);

	function pose(view) {
		turn(S, root, view);
		const step = stepOf(view);
		// The diagonal legs together : front left with back right, then the others
		legs.forEach((leg, i) => {
			const [x, y, z] = leg.userData.base;
			const s = (i === 0 || i === 3 ? 1 : -1) * step;
			leg.position.set(x, y + Math.max(0, s) * 0.035 * k, z + s * 0.05 * k);
		});
		body.position.y = step === 0 ? 0 : 0.025 * k;
		head.rotation.z = -step * 0.05;
		head.rotation.x = step === 0 ? 0 : 0.04;
		plant.rotation.z = step * 0.04;
	}
	return { root, body, head, plant, legs, pose, k };
}
