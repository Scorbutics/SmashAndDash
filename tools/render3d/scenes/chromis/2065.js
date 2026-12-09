// Toile-d'orage (Foudre / Vent) : the legend of the storms, a great stretched canvas that glides as a ray : a storm painted on
// it, its paint cracked by bolts ; the bars of its stretcher stick out at its front corners, the tips of its fins ; its front
// rolled over its bar, its face there. The master of the towers of the storms. It never evolves. It glides, its fins beating
import { sheet, turn, step as stepOf, spark } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { canvas: "#ece2cc", edge: "#cfc2a8", cloud: "#4a5468", cloud2: "#6e7890", bar: "#8a6a48", bolt: "#ffd23c", tip: "#3a3020" };
	const root = new THREE.Group();
	const ray = new THREE.Group();
	ray.position.y = 0.55;
	ray.rotation.x = 0.35;
	root.add(ray);
	// The painted storm : flat clouds, never inked
	const paint = (group, x, z, w, d, color) => {
		const p = S.blob(w / 2, 0.004, d / 2, color, { flat: true });
		p.position.set(x, 0.03, z);
		p.userData.noInk = true;
		group.add(p);
	};
	// Its middle, thicker ; its front rolled, its face
	ray.add(S.box(0.32, 0.06, 0.5, C.canvas, 0.3));
	const roll = S.part(new THREE.CylinderGeometry(0.07, 0.07, 0.34, 16), C.canvas);
	roll.rotation.z = Math.PI / 2;
	roll.position.set(0, 0.03, 0.26);
	ray.add(roll);
	S.eyes(THREE, ray, { y: 0.04, spread: 0.08, face: 0.33, size: 0.8, blush: null });
	paint(ray, 0, -0.05, 0.22, 0.26, C.cloud);
	// The fins : a triangle of canvas each, the bar along its front edge
	const fins = [];
	for (const side of [-1, 1]) {
		const fin = new THREE.Group();
		fin.position.set(side * 0.16, 0, 0);
		ray.add(fin);
		const shape = new THREE.Shape();
		shape.moveTo(0, 0.24); shape.lineTo(side * 0.46, 0.06); shape.lineTo(0, -0.24); shape.lineTo(0, 0.24);
		const geometry = new THREE.ExtrudeGeometry(shape, { depth: 0.035, bevelEnabled: false });
		geometry.rotateX(Math.PI / 2);
		geometry.translate(0, 0.0175, 0);
		const wing = S.part(geometry, C.canvas);
		fin.add(wing);
		paint(fin, side * 0.15, 0.0, 0.2, 0.2, C.cloud2);
		const bar = S.box(0.56, 0.035, 0.035, C.bar, 0.3);
		bar.position.set(side * 0.25, 0.0, 0.16);
		bar.rotation.y = side * 0.37;
		fin.add(bar);
		spark(THREE, S, fin, { at: [side * 0.12, 0.04, 0.02], direction: [side, 0, -0.5], size: 0.24, width: 0.04, color: C.bolt, tip: C.tip });
		fins.push(fin);
	}
	// Its tail : the long bar, a sparking end
	const tail = S.box(0.035, 0.035, 0.34, C.bar, 0.3);
	tail.position.set(0, 0, -0.41);
	ray.add(tail);
	spark(THREE, S, ray, { at: [0, 0.02, -0.58], direction: [0, 0.4, -1], size: 0.14, width: 0.03, color: C.bolt, tip: C.tip });
	S.ink(root);
	return {
		root,
		views: sheet(S, "toiledorage", 40, options, { span: 1.9, y: 0.55 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			ray.position.y = 0.55 + step * 0.03;
			fins[0].rotation.z = -step * 0.25;
			fins[1].rotation.z = step * 0.25;
		},
	};
}
