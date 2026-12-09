// Cervolant (Vent / Encre) : a paper kite, a diamond of four panels in two colours on its cross of sticks, its face on it ;
// its tail a string of ribbon bows down to the ground. It never evolves. It glides, swaying
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { a: "#e05a48", b: "#f2e2b8", stick: "#6a5038", string: "#3a3430", bows: ["#4a7ac8", "#f0c040", "#4aa060"] };
	const root = new THREE.Group();
	const kite = new THREE.Group();
	kite.position.set(0, 0.45, 0.02);
	root.add(kite);
	const flier = new THREE.Group();
	flier.rotation.x = -0.25;
	kite.add(flier);
	// The four panels : triangles from the middle to two corners, thick as card
	const corners = [[0, 0.3], [0.22, 0.02], [0, -0.36], [-0.22, 0.02]];
	for (let i = 0; i < 4; i++) {
		const [ax, ay] = corners[i], [bx, by] = corners[(i + 1) % 4];
		const shape = new THREE.Shape();
		shape.moveTo(0, 0); shape.lineTo(ax, ay); shape.lineTo(bx, by); shape.lineTo(0, 0);
		const geometry = new THREE.ExtrudeGeometry(shape, { depth: 0.025, bevelEnabled: false });
		geometry.translate(0, 0, -0.0125);
		flier.add(S.part(geometry, i % 2 ? C.a : C.b));
	}
	// The cross of sticks, in front
	const upright = S.box(0.02, 0.66, 0.02, C.stick, 0.3);
	upright.position.set(0, -0.03, 0.02);
	flier.add(upright);
	const spar = S.box(0.44, 0.02, 0.02, C.stick, 0.3);
	spar.position.set(0, 0.02, 0.02);
	flier.add(spar);
	S.eyes(THREE, flier, { y: 0.1, spread: 0.07, face: 0.035, size: 0.8, blush: "#f0a0a0" });
	// The tail : a string down and back, bows along it
	const points = [[0, -0.36, 0], [0.02, -0.46, -0.08], [-0.02, -0.52, -0.18], [0.03, -0.56, -0.28], [0, -0.6, -0.38]];
	stroke(THREE, S, flier, { points, width: 0.012, thick: 0.012, color: C.string, taper: 1 });
	points.slice(1).forEach(([x, y, z], i) => {
		for (const side of [-1, 1]) {
			const bow = S.blob(0.035, 0.022, 0.012, C.bows[i % C.bows.length]);
			bow.position.set(x + side * 0.03, y, z);
			bow.rotation.z = side * 0.4;
			flier.add(bow);
		}
	});
	S.ink(root);
	return {
		root,
		views: sheet(S, "cervolant", 40, options, { span: 1.4, y: 0.42 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			kite.position.y = 0.45 + step * 0.03;
			kite.rotation.z = step * 0.12;
		},
	};
}
