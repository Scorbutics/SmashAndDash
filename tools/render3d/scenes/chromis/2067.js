// Colophon (Esprit / Encre) : the last page of the Carnet : a little leaf of paper, its corner folded down, its face on it ; a
// ribbon of red velvet for a tail, a quill nib at its end, drops of ink behind it. Rare, small. It never evolves. It floats,
// its ribbon waving
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { page: "#f4ecd8", fold: "#e0d2b2", line: "#b8a888", ribbon: "#b0303c", ribbon2: "#7a1e28", nib: "#3a3a44", gold: "#d8b048", ink: "#1e1c2a" };
	const root = new THREE.Group();
	const leaf = new THREE.Group();
	leaf.position.y = 0.36;
	root.add(leaf);
	// The leaf : a page, its top right corner folded forward
	const shape = new THREE.Shape();
	shape.moveTo(-0.11, -0.14); shape.lineTo(0.11, -0.14); shape.lineTo(0.11, 0.07); shape.lineTo(0.04, 0.14); shape.lineTo(-0.11, 0.14); shape.lineTo(-0.11, -0.14);
	const page = new THREE.ExtrudeGeometry(shape, { depth: 0.03, bevelEnabled: true, bevelSize: 0.008, bevelThickness: 0.008, bevelSegments: 2 });
	page.translate(0, 0, -0.015);
	leaf.add(S.part(page, C.page));
	const corner = new THREE.Shape();
	corner.moveTo(0.04, 0.14); corner.lineTo(0.04, 0.07); corner.lineTo(0.11, 0.07); corner.lineTo(0.04, 0.14);
	const fold = S.part(new THREE.ExtrudeGeometry(corner, { depth: 0.01, bevelEnabled: false }), C.fold);
	fold.position.z = 0.02;
	leaf.add(fold);
	// The lines of the text at its foot
	for (let i = 0; i < 3; i++) {
		const line = S.box(0.14 - i * 0.03, 0.008, 0.004, C.line, 0.2, { flat: true });
		line.position.set(-0.01 - i * 0.015, -0.07 - i * 0.022, 0.026);
		line.userData.noInk = true;
		leaf.add(line);
	}
	S.eyes(THREE, leaf, { y: 0.0, spread: 0.045, face: 0.025, size: 0.6, blush: "#f0a0a0" });
	// The ribbon : from the top, down and back, the nib at its end
	const ribbon = new THREE.Group();
	ribbon.position.set(-0.05, 0.13, -0.01);
	leaf.add(ribbon);
	const points = [[0, 0, 0], [-0.03, -0.06, -0.08], [0.0, -0.16, -0.14], [0.04, -0.26, -0.16], [0.02, -0.32, -0.2]];
	stroke(THREE, S, ribbon, { points, width: 0.04, thick: 0.012, color: C.ribbon, tip: C.ribbon2, taper: 0.8 });
	const nib = S.part(new THREE.ConeGeometry(0.022, 0.08, 4), C.nib);
	nib.position.set(0.02, -0.37, -0.21);
	nib.rotation.x = Math.PI;
	ribbon.add(nib);
	const band = S.box(0.04, 0.02, 0.04, C.gold, 0.3);
	band.position.set(0.02, -0.33, -0.205);
	ribbon.add(band);
	// Its drops of ink, behind and below
	const drops = [];
	for (let i = 0; i < 3; i++) {
		const drop = S.blob(0.012 - i * 0.002, 0.016 - i * 0.002, 0.012 - i * 0.002, C.ink);
		drop.position.set(0.02, 0.1 - i * 0.04, -0.3 - i * 0.07);
		root.add(drop);
		drops.push(drop);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "colophon", 40, options, { span: 1.0, y: 0.32 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			leaf.position.y = 0.36 + step * 0.03;
			leaf.rotation.z = step * 0.08;
			ribbon.rotation.x = step * 0.2;
		},
	};
}
