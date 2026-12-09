// The line of Craillon (2037 Craillon, 2038 Craiéclat) : chalk that glows under the moon. The first a stick of white chalk
// standing, its top worn round, its face powdered, little arms and feet, sparks of light round it ; the second a big block of
// chalk, drawings scratched on its sides (a sun, a spiral, stars), chunky arms. They hop. (Not a scene : the pipeline renders
// the numbered ones.)
//   spec : { colors: { chalk, dust, glow, scratch, feet }, size: [w, h, d], block, drawings }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildChalk(THREE, S, spec) {
	const C = spec.colors;
	const [w, h, d] = spec.size;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const f = S.box(w * 0.32, 0.05, w * 0.4, C.feet, 0.45);
		f.position.set(side * w * 0.24, 0.025, 0.02);
		body.add(f);
		feet.push(f);
	}
	const hull = new THREE.Group();
	hull.position.y = 0.05 + h / 2;
	body.add(hull);
	hull.add(S.box(w, h, d, C.chalk, spec.block ? 0.18 : 0.42));
	// The worn top : a paler cap of dust
	const cap = S.blob(w * 0.48, h * 0.08, d * 0.48, C.dust);
	cap.position.y = h / 2 - 0.005;
	hull.add(cap);
	S.eyes(THREE, hull, { y: h * 0.12, spread: w * 0.24, face: d / 2 + 0.004, size: Math.min(1, w * 3.2), blush: "#f2b4c0" });
	// The drawings scratched on the sides
	for (const side of spec.drawings ? [-1, 1] : []) {
		const g = new THREE.Group();
		g.position.set(side * (w / 2 + 0.003), 0, 0);
		g.rotation.y = side * Math.PI / 2;
		hull.add(g);
		const mark = (x0, y0, x1, y1) => {
			const m = S.box(Math.hypot(x1 - x0, y1 - y0), 0.012, 0.004, C.scratch, 0.3, { flat: true });
			m.position.set((x0 + x1) / 2, (y0 + y1) / 2, 0);
			m.rotation.z = Math.atan2(y1 - y0, x1 - x0);
			m.userData.noInk = true;
			g.add(m);
		};
		if (side < 0) {
			// A sun : rays round a ring
			for (let i = 0; i < 8; i++) {
				const a = i * Math.PI / 4;
				mark(Math.cos(a) * 0.05, h * 0.15 + Math.sin(a) * 0.05, Math.cos(a) * 0.09, h * 0.15 + Math.sin(a) * 0.09);
			}
			for (let i = 0; i < 8; i++) {
				const a = i * Math.PI / 4, b = (i + 1) * Math.PI / 4;
				mark(Math.cos(a) * 0.035, h * 0.15 + Math.sin(a) * 0.035, Math.cos(b) * 0.035, h * 0.15 + Math.sin(b) * 0.035);
			}
		} else {
			// A star, and a spiral below
			for (let i = 0; i < 5; i++) {
				const a = Math.PI / 2 + i * 4 * Math.PI / 5, b = Math.PI / 2 + (i + 1) * 4 * Math.PI / 5;
				mark(Math.cos(a) * 0.06, h * 0.18 + Math.sin(a) * 0.06, Math.cos(b) * 0.06, h * 0.18 + Math.sin(b) * 0.06);
			}
			let px = 0, py = -h * 0.15;
			for (let i = 1; i < 14; i++) {
				const a = i * 0.7, r = i * 0.006;
				const nx = Math.cos(a) * r, ny = -h * 0.15 + Math.sin(a) * r;
				mark(px, py, nx, ny);
				px = nx; py = ny;
			}
		}
	}
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = S.box(spec.block ? 0.09 : 0.045, spec.block ? 0.14 : 0.08, spec.block ? 0.09 : 0.045, C.chalk, 0.4);
		arm.position.set(side * (w / 2 + (spec.block ? 0.05 : 0.025)), -h * 0.05, 0.02);
		hull.add(arm);
		arms.push(arm);
	}
	// Sparks of light round it
	const sparks = new THREE.Group();
	hull.add(sparks);
	for (const [x, y, z] of [[-w * 0.9, h * 0.35, 0.05], [w * 0.95, h * 0.5, -0.02], [w * 0.7, -h * 0.1, 0.1]]) {
		for (const a of [0, Math.PI / 2]) {
			const s = S.box(0.06, 0.014, 0.014, C.glow, 0.3, { flat: true });
			s.position.set(x, y, z);
			s.rotation.z = a;
			s.userData.noInk = true;
			sparks.add(s);
		}
	}
	S.ink(root);
	const hullY = hull.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			hull.position.y = hullY + Math.abs(step) * 0.04;
			feet[0].position.z = 0.02 + step * 0.025;
			feet[1].position.z = 0.02 - step * 0.025;
			for (const [i, a] of arms.entries()) a.rotation.x = (i ? step : -step) * 0.4;
			sparks.rotation.y = step * 0.3;
		},
	};
}
