// Ombrelle (Ombre) : a little shadow that lives under the leaves, dark violet, no more than its outline and two pale eyes ; it
// carries a leaf as a parasol over it and trails off in a wisp. It never evolves. It drifts
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { shade: "#3e3650", deep: "#2a2438", eye: "#f4ecc8", leaf: "#5a9a3a", vein: "#2e5a22", stem: "#6a5038" };
	const root = new THREE.Group();
	const floater = new THREE.Group();
	floater.position.y = 0.06;
	root.add(floater);
	const shade = S.blob(0.15, 0.17, 0.14, C.shade);
	shade.position.y = 0.17;
	floater.add(shade);
	// Its wisp : the shadow trails off behind, to the ground
	stroke(THREE, S, floater, { points: [[0, 0.08, -0.05], [0, 0.02, -0.14], [0.03, 0.0, -0.22], [0.0, 0.01, -0.28]], width: 0.18, thick: 0.1, color: C.shade, tip: C.deep, taper: 0.1 });
	// Its eyes : two pale ovals, flat
	for (const side of [-1, 1]) {
		const eye = S.blob(0.028, 0.04, 0.01, C.eye, { flat: true });
		eye.position.set(side * 0.055, 0.2, 0.135);
		eye.userData.noInk = true;
		floater.add(eye);
	}
	// Its little arm holds the stem of the leaf
	const hand = S.blob(0.035, 0.035, 0.035, C.shade);
	hand.position.set(0.13, 0.17, 0.05);
	floater.add(hand);
	const parasol = new THREE.Group();
	parasol.position.set(0.13, 0.17, 0.05);
	floater.add(parasol);
	stroke(THREE, S, parasol, { points: [[0, 0, 0], [-0.03, 0.15, -0.01], [-0.08, 0.27, -0.02]], width: 0.02, thick: 0.02, color: C.stem, taper: 0.8 });
	const leaf = S.blob(0.2, 0.035, 0.24, C.leaf);
	leaf.position.set(-0.11, 0.3, -0.02);
	leaf.rotation.z = 0.15;
	parasol.add(leaf);
	for (const a of [-0.6, 0, 0.6]) {
		const vein = S.box(0.008, 0.006, 0.2, C.vein, 0.3, { flat: true });
		vein.position.set(-0.11, 0.338, -0.02);
		vein.rotation.y = a;
		vein.userData.noInk = true;
		parasol.add(vein);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "ombrelle", 40, options, { span: 1.1, y: 0.3 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			floater.position.y = 0.06 + step * 0.025;
			parasol.rotation.z = step * 0.1;
		},
	};
}
