// Mystherbe : a round blue body with red eyes, two little feet, a tuft of five long leaves on its head
import { walker, beadEyes } from "./oddish_line.js";
import { leaf, oval } from "./surface.js";

export function build(THREE, S, options = {}) {
	const w = walker(THREE, S, { rx: 0.33, ry: 0.3, rz: 0.3, y: 0.38, foot: 0.17, spread: 0.14 });
	beadEyes(w, { x: 0.13, y: 0.0, size: 1.2 });
	w.face(oval(0.045, 0.022), "#2a2440", 0, -0.13);
	for (const side of [-1, 1]) w.face(oval(0.045, 0.022), "#e0708a", side * 0.22, -0.09);
	const crown = new THREE.Group();
	crown.position.y = 0.24;
	crown.scale.setScalar(1.14);
	w.trunk.add(crown);
	// The leaves : around the top, each turned to its side and leaning out
	const leaves = [];
	for (const [yaw, lean, length, color] of [[0, 0.2, 0.62, "#5cc22e"], [74, 0.85, 0.56, "#43a62a"], [-74, 0.85, 0.56, "#43a62a"], [142, 0.65, 0.58, "#58b82c"], [-142, 0.65, 0.58, "#58b82c"]]) {
		const holder = new THREE.Group();
		holder.rotation.y = yaw * Math.PI / 180;
		const l = leaf(THREE, S, { length, width: 0.26, color, rib: "#a8e458", curl: 0.28, depth: 0.025, widest: 0.55 });
		l.rotation.x = lean;
		holder.add(l);
		crown.add(holder);
		leaves.push([l, lean]);
	}
	S.ink(w.root);
	return {
		root: w.root,
		views: w.views("mystherbe", 27, options, { span: 1.7, y: 0.6 }),
		pose(view) {
			const step = w.pose(view);
			leaves.forEach(([l, lean], i) => { l.rotation.x = lean + Math.abs(step) * 0.16; l.rotation.z = step * 0.12 * (i % 2 ? 1 : -1); });
		},
	};
}
