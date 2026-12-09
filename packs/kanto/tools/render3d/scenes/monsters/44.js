// Ortide : a blue body, its eyes shut, drool at its mouth, a wilting flower of red petals on its head, orange leaves
// hanging at its sides
import { walker } from "./oddish_line.js";
import { leaf, oval, decal, ellipsoid } from "./surface.js";

export function build(THREE, S, options = {}) {
	const w = walker(THREE, S, { rx: 0.35, ry: 0.28, rz: 0.31, y: 0.37, foot: 0.17, spread: 0.15, arms: true });
	// The eyes shut (heavy lines), the open mouth, the drool, the blush
	for (const side of [-1, 1]) {
		w.face([[-0.09, 0.03], [0, -0.012], [0.09, 0.03], [0.082, 0.075], [0, 0.04], [-0.082, 0.075]], "#141c34", side * 0.14, -0.0, 0.012, side * 0.1);
		w.face(oval(0.05, 0.026), "#d86a8e", side * 0.24, -0.07);
	}
	w.face(oval(0.11, 0.065), "#251a30", 0, -0.12);
	w.face(oval(0.055, 0.022, 0, -0.025), "#e0607a", 0, -0.12, 0.012);
	const drool = new THREE.Group();
	const drop = S.blob(0.035, 0.075, 0.03, "#b8ecf8", { flat: true });
	drop.position.set(0.07, -0.2, 0.3);
	drool.add(drop);
	w.trunk.add(drool);

	const flower = new THREE.Group();
	flower.position.y = 0.27;
	w.trunk.add(flower);
	const petals = [];
	for (let i = 0; i < 5; i++) {
		const holder = new THREE.Group();
		holder.rotation.y = (180 + i * 72) * Math.PI / 180;
		const petal = new THREE.Group();
		const block = S.blob(0.19, 0.095, 0.23, "#d8455a");
		block.position.z = 0.21;
		petal.add(block);
		for (const [x, z, r] of [[0.05, 0.24, 0.04], [-0.07, 0.17, 0.028]]) {
			const surface = ellipsoid(THREE, 0.19, 0.095, 0.23, [0, 0, 0.21]);
			decal(THREE, S, petal, surface, oval(r, r), "#f6b088", [x, 0.095, z], { normal: [0, 1, 0], lift: 0.006 });
		}
		petal.position.y = 0.08;
		petal.rotation.x = -0.12;
		holder.add(petal);
		flower.add(holder);
		petals.push(petal);
	}
	const heart = S.blob(0.15, 0.12, 0.15, "#f09028");
	heart.position.y = 0.16;
	flower.add(heart);
	const hole = S.blob(0.075, 0.03, 0.075, "#8a3a18", { flat: true });
	hole.position.y = 0.28;
	flower.add(hole);
	// The orange leaves hanging at the sides, wavy
	const hanging = [];
	for (const side of [-1, 1]) {
		const l = leaf(THREE, S, { length: 0.48, width: 0.2, color: "#e87a24", rib: "#ffc050", curl: -0.5, depth: 0.03, widest: 0.6 });
		l.position.set(side * 0.27, 0.09, 0.08);
		l.rotation.set(0, side * 0.35, -side * 2.0);
		flower.add(l);
		hanging.push([l, side]);
	}
	S.ink(w.root);
	return {
		root: w.root,
		views: w.views("ortide", 40, options, { span: 1.7, y: 0.52 }),
		pose(view) {
			const step = w.pose(view);
			petals.forEach((p, i) => { p.rotation.x = -0.12 + Math.abs(step) * 0.12; });
			hanging.forEach(([l, side]) => { l.rotation.z = -side * (2.0 - Math.abs(step) * 0.3); });
			drop.scale.y = 0.075 * (step === 0 ? 1 : 1.3);
		},
	};
}
