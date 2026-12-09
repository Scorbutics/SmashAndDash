// Apprêt (Esprit / Lumière) : the gesso, the white ground under every painting : a mask of plaster that floats in the stretcher
// of a canvas not painted yet, two hands of white primer beside it, dripping. The being of the white tower. It never evolves.
// It floats, its hands turning slowly
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { plaster: "#f6f2ea", shade: "#d8d2c4", primer: "#fbfaf6", bar: "#c8a878", nail: "#8a8a90", halo: "#e8e0f4" };
	const root = new THREE.Group();
	const being = new THREE.Group();
	being.position.y = 0.62;
	root.add(being);
	// The stretcher behind it : four bars, empty
	const frame = new THREE.Group();
	frame.position.z = -0.12;
	being.add(frame);
	for (const [w, h, x, y] of [[0.62, 0.05, 0, 0.32], [0.62, 0.05, 0, -0.32], [0.05, 0.62, 0.3, 0], [0.05, 0.62, -0.3, 0]]) {
		const bar = S.box(w, h, 0.04, C.bar, 0.3);
		bar.position.set(x, y, 0);
		frame.add(bar);
	}
	const cross = S.box(0.04, 0.6, 0.03, C.bar, 0.3);
	cross.position.z = -0.02;
	frame.add(cross);
	// The mask : an oval of plaster, its brow and its cheeks
	const mask = new THREE.Group();
	being.add(mask);
	mask.rotation.x = -0.1;
	mask.add(S.box(0.3, 0.4, 0.08, C.plaster, 0.9));
	for (const side of [-1, 1]) {
		const cheek = S.blob(0.05, 0.035, 0.03, C.plaster);
		cheek.position.set(side * 0.08, -0.07, 0.06);
		mask.add(cheek);
	}
	const nose = S.box(0.035, 0.08, 0.03, C.plaster, 0.5);
	nose.position.set(0, -0.01, 0.085);
	mask.add(nose);
	S.eyes(THREE, mask, { y: 0.02, spread: 0.07, face: 0.08, size: 0.75, blush: null });
	// A drip of primer under its chin
	stroke(THREE, S, mask, { points: [[0, -0.2, 0.03], [0, -0.28, 0.03], [0, -0.36, 0.02]], width: 0.04, thick: 0.03, color: C.primer, tip: C.shade, taper: 0.5 });
	// The hands : open, of primer, dripping
	const hands = [];
	for (const side of [-1, 1]) {
		const hand = new THREE.Group();
		hand.position.set(side * 0.4, -0.08, 0.1);
		being.add(hand);
		hand.add(S.box(0.12, 0.1, 0.05, C.primer, 0.5));
		for (let f = 0; f < 4; f++) {
			const finger = S.box(0.022, 0.08, 0.035, C.primer, 0.5);
			finger.position.set(-0.045 + f * 0.03, 0.085, 0);
			hand.add(finger);
		}
		const thumb = S.box(0.06, 0.022, 0.035, C.primer, 0.5);
		thumb.position.set(-side * 0.08, 0.02, 0);
		hand.add(thumb);
		stroke(THREE, S, hand, { points: [[0.02, -0.05, 0], [0.02, -0.12, 0], [0.025, -0.18, 0]], width: 0.028, thick: 0.025, color: C.primer, tip: C.shade, taper: 0.5 });
		hands.push(hand);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "appret", 40, options, { span: 1.7, y: 0.6 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			being.position.y = 0.62 + step * 0.025;
			hands[0].position.y = -0.08 + step * 0.04;
			hands[1].position.y = -0.08 - step * 0.04;
			hands[0].rotation.z = step * 0.15;
			hands[1].rotation.z = step * 0.15;
		},
	};
}
