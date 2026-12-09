// The line of Encrion (2046 Encrion, 2047 Encrier, 2048 Stylographe) : the ink of the writers. The first a little glass
// inkwell on feet, its label its face, a quill stuck in its ink ; the second a big inkwell of cut glass, two quills, the ink
// lapping over its rim ; the third a fountain pen standing, lacquered, its bands of gold, its nib a fist that strikes, ink
// dripping from it. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { glass, ink, label, quill, vane, feet, lacquer, gold }, kind: "well" | "cut" | "pen", k }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildInk(THREE, S, spec) {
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
	const arms = [];
	const quill = (base, lean, len) => {
		const [x, y, z] = base;
		const top = [x + lean[0] * len, y + len, z + lean[1] * len];
		stroke(THREE, S, hull, { points: [base, [(x + top[0]) / 2, (y + top[1]) / 2, (z + top[2]) / 2], top], width: 0.018 * k, thick: 0.018 * k, color: C.quill, taper: 0.6 });
		const vane = S.blob(0.035 * k, len * 0.38, 0.012 * k, C.vane);
		vane.position.set(x + lean[0] * len * 0.65, y + len * 0.65, z + lean[1] * len * 0.65);
		vane.rotation.z = -lean[0] * 0.8;
		vane.rotation.x = lean[1] * 0.8;
		hull.add(vane);
	};
	let face;
	if (spec.kind === "well" || spec.kind === "cut") {
		const cut = spec.kind === "cut";
		const r = (cut ? 0.22 : 0.16) * k, h = (cut ? 0.24 : 0.2) * k;
		const glass = S.part(new THREE.CylinderGeometry(r * 0.92, r, h, cut ? 8 : 20), C.glass);
		glass.position.y = h / 2;
		hull.add(glass);
		const ink = S.part(new THREE.CylinderGeometry(r * 0.94, r * 1.01, h * 0.45, cut ? 8 : 20), C.ink);
		ink.position.y = h * 0.25;
		hull.add(ink);
		const neck = S.part(new THREE.CylinderGeometry(r * 0.45, r * 0.5, 0.06 * k, 16), C.glass);
		neck.position.y = h + 0.03 * k;
		hull.add(neck);
		const top = S.part(new THREE.CylinderGeometry(r * 0.42, r * 0.42, 0.01, 16), C.ink, { flat: true });
		top.position.y = h + 0.062 * k;
		hull.add(top);
		// The label : its face
		const label = S.box(r * 1.1, h * 0.38, 0.012, C.label, 0.3);
		label.position.set(0, h * 0.62, r * 0.93);
		hull.add(label);
		quill([0.02 * k, h + 0.05 * k, -0.01 * k], [0.25, -0.35], 0.3 * k);
		if (cut) {
			quill([-0.03 * k, h + 0.05 * k, 0.0], [-0.35, -0.2], 0.26 * k);
			for (const a of [0.6, 2.2, 3.9]) {
				stroke(THREE, S, hull, { points: [[Math.sin(a) * r * 0.45, h + 0.06 * k, Math.cos(a) * r * 0.45], [Math.sin(a) * r * 0.8, h - 0.02 * k, Math.cos(a) * r * 0.8], [Math.sin(a) * r * 0.98, h * 0.7, Math.cos(a) * r * 0.98]], width: 0.035 * k, thick: 0.02 * k, color: C.ink, taper: 0.6 });
			}
		}
		face = { y: h * 0.62, z: r * 0.93 + 0.008, spread: r * 0.3, size: (cut ? 0.95 : 0.8) * k };
	} else {
		// The pen : a lacquered body standing, its cap the head, bands of gold, a clip ; its nib a fist
		const h = 0.48 * k, r = 0.1 * k;
		const barrel = S.part(new THREE.CylinderGeometry(r, r * 0.85, h, 20), C.lacquer);
		barrel.position.y = h / 2;
		hull.add(barrel);
		const cap = S.blob(r * 1.02, r * 0.7, r * 1.02, C.lacquer);
		cap.position.y = h;
		hull.add(cap);
		for (const y of [h * 0.72, h * 0.3]) {
			const band = S.part(new THREE.CylinderGeometry(r * 1.03, r * 1.03, 0.025 * k, 20), C.gold);
			band.position.y = y;
			hull.add(band);
		}
		const clip = S.box(0.025 * k, h * 0.32, 0.03 * k, C.gold, 0.4);
		clip.position.set(0, h * 0.86, -r * 1.05);
		hull.add(clip);
		// Its arms : one a fist with a nib, the other a small hand
		const fist = new THREE.Group();
		fist.position.set(r * 1.2, h * 0.5, 0.02);
		hull.add(fist);
		const nib = S.part(new THREE.ConeGeometry(0.05 * k, 0.14 * k, 4), C.gold);
		nib.rotation.x = Math.PI / 2;
		nib.position.set(0.02 * k, 0, 0.08 * k);
		fist.add(nib);
		const slit = S.box(0.006, 0.006, 0.1 * k, C.ink, 0.3, { flat: true });
		slit.position.set(0.02 * k, 0.03 * k, 0.09 * k);
		slit.userData.noInk = true;
		fist.add(slit);
		stroke(THREE, S, fist, { points: [[0.02 * k, -0.02 * k, 0.15 * k], [0.02 * k, -0.08 * k, 0.16 * k], [0.02 * k, -0.14 * k, 0.15 * k]], width: 0.03 * k, thick: 0.02 * k, color: C.ink, taper: 0.6 });
		arms.push(fist);
		const hand = S.blob(0.04 * k, 0.05 * k, 0.04 * k, C.lacquer);
		hand.position.set(-r * 1.15, h * 0.48, 0.02);
		hull.add(hand);
		arms.push(hand);
		face = { y: h * 0.84, z: r * 0.98, spread: 0.045 * k, size: 0.75 * k };
	}
	S.eyes(THREE, hull, { y: face.y, spread: face.spread, face: face.z, size: face.size, blush: "#f0a0a8" });
	S.ink(root);
	const hullY = hull.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.z = 0.02 + step * 0.035 * k;
			feet[1].position.z = 0.02 - step * 0.035 * k;
			hull.rotation.z = step * 0.05;
			hull.position.y = hullY + Math.abs(step) * 0.015;
			for (const [i, a] of arms.entries()) a.rotation.x = (i ? step : -step) * 0.35;
		},
	};
}
