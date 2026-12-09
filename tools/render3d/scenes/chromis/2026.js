// Nacrelle (Eau) : a scallop of mother-of-pearl, its two shells ribbed like fans, half open on its hinge ; inside, its lining
// of pearly colours and its face ; it hops on its hinge. It never evolves
import { sheet, turn, step as stepOf } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { shell: "#f2e4d6", rib: "#c8a494", lining: "#f6d8e0", sheen: ["#c8ecdc", "#dcd0f0", "#f8e8c0"], pearl: "#fbf6ee", lip: "#e8a0a8" };
	const root = new THREE.Group();
	const hull = new THREE.Group();
	hull.position.y = 0.05;
	root.add(hull);
	// A shell : a flattened half dome in front of the hinge, its ribs dark lines fanning out on its back
	const shell = (up) => {
		const g = new THREE.Group();
		const dome = S.blob(0.24, 0.06, 0.22, C.shell);
		dome.position.z = 0.2;
		g.add(dome);
		for (let i = 0; i < 7; i++) {
			const a = (i / 6 - 0.5) * 2.0;
			const rib = S.box(0.016, 0.012, 0.2, C.rib, 0.3, { flat: true });
			const pivot = new THREE.Group();
			pivot.rotation.y = a;
			rib.position.set(0, up ? 0.055 : -0.055, 0.12);
			rib.userData.noInk = true;
			pivot.add(rib);
			g.add(pivot);
		}
		// Its scalloped rim : little bumps along the edge
		for (let i = 0; i < 7; i++) {
			const a = (i / 6 - 0.5) * 2.3;
			const bump = S.blob(0.04, 0.03, 0.03, C.shell);
			bump.position.set(Math.sin(a) * 0.22, 0, 0.2 + Math.cos(a) * 0.2);
			g.add(bump);
		}
		return g;
	};
	const lower = shell(false);
	lower.position.set(0, 0.04, -0.18);
	hull.add(lower);
	const lining = S.blob(0.2, 0.02, 0.18, C.lining, { flat: true });
	lining.position.set(0, 0.085, 0.02);
	lining.userData.noInk = true;
	hull.add(lining);
	C.sheen.forEach((color, i) => {
		const band = S.blob(0.16 - i * 0.04, 0.012, 0.03, color, { flat: true });
		band.position.set(0, 0.1, 0.12 - i * 0.05);
		band.userData.noInk = true;
		hull.add(band);
	});
	const upper = shell(true);
	upper.position.set(0, 0.1, -0.18);
	upper.rotation.x = -0.7;
	hull.add(upper);
	S.eyes(THREE, hull, { y: 0.16, spread: 0.06, face: 0.08, size: 0.75, blush: C.lip });
	const hinge = S.box(0.12, 0.09, 0.07, C.rib, 0.45);
	hinge.position.set(0, 0.07, -0.19);
	hull.add(hinge);
	S.ink(root);
	return {
		root,
		views: sheet(S, "nacrelle", 40, options, { span: 1.1, y: 0.22 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			hull.position.y = 0.05 + Math.abs(step) * 0.04;
			upper.rotation.x = -0.7 - Math.abs(step) * 0.15;
		},
	};
}
