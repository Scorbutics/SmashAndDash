// Rafflesia : a small blue body under a huge flower, five wide red petals dotted with pale spots around an orange heart
import { walker, beadEyes } from "./oddish_line.js";
import { oval, decal, ellipsoid } from "./surface.js";

export function build(THREE, S, options = {}) {
	const w = walker(THREE, S, { rx: 0.33, ry: 0.29, rz: 0.29, y: 0.37, foot: 0.18, spread: 0.16, arms: true });
	beadEyes(w, { x: 0.13, y: -0.02, size: 1.15 });
	w.face([[-0.065, 0.01], [0, -0.015], [0.065, 0.01], [0.04, -0.05], [-0.04, -0.05]], "#251a30", 0, -0.12);
	for (const side of [-1, 1]) w.face(oval(0.05, 0.025), "#e0708a", side * 0.225, -0.1);

	const flower = new THREE.Group();
	flower.position.set(0, 0.34, -0.06);
	flower.rotation.x = -0.1;
	w.trunk.add(flower);
	const petals = [];
	for (let i = 0; i < 5; i++) {
		const holder = new THREE.Group();
		holder.rotation.y = (180 + i * 72) * Math.PI / 180;
		const petal = new THREE.Group();
		const radii = [0.31, 0.11, 0.35];
		const block = S.blob(...radii, "#e24a5c");
		block.position.z = 0.34;
		petal.add(block);
		const surface = ellipsoid(THREE, ...radii, [0, 0, 0.34]);
		for (const [x, z, r] of [[0.02, 0.5, 0.075], [-0.16, 0.34, 0.05], [0.16, 0.3, 0.04], [0.1, 0.62, 0.028]]) {
			const y = radii[1] * Math.sqrt(Math.max(0.05, 1 - (x / radii[0]) ** 2 - ((z - 0.34) / radii[2]) ** 2));
			decal(THREE, S, petal, surface, oval(r, r), "#fbd0b8", [x, y, z], { normal: [0, 1, 0], lift: 0.006 });
		}
		petal.rotation.x = -0.1;
		holder.add(petal);
		flower.add(holder);
		petals.push(petal);
	}
	const ring = S.part(new THREE.TorusGeometry(0.15, 0.075, 12, 24), "#f4a02c");
	ring.rotation.x = Math.PI / 2;
	ring.position.y = 0.14;
	flower.add(ring);
	const hole = S.blob(0.1, 0.04, 0.1, "#7a2c1c", { flat: true });
	hole.position.y = 0.185;
	flower.add(hole);
	S.ink(w.root);
	return {
		root: w.root,
		views: w.views("rafflesia", 41, options, { span: 2.0, y: 0.55 }),
		pose(view) {
			const step = w.pose(view);
			petals.forEach((p) => { p.rotation.x = -0.1 + Math.abs(step) * 0.11; });
			flower.rotation.z = step * 0.06;
		},
	};
}
