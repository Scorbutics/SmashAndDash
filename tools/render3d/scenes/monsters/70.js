// Boustiflor : a yellow bell with a wide mouth of pink lips, big eyes, green spots on its crown, a brown hook on top,
// two leaves at its sides. Its walk : it hops, the leaves flapping
import { sheet, turn, step as stepOf } from "./common.js";
import { revolution, decal, oval, leaf, tube } from "./surface.js";
import { YELLOW, LEAF, RIB, LIPS, MOUTH, STEM } from "./bellsprout_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// The bell : its profile from the bottom to the top
	const profile = [[0, 0.0], [0.17, 0.01], [0.27, 0.07], [0.34, 0.2], [0.35, 0.34], [0.3, 0.5], [0.22, 0.62], [0.12, 0.7], [0, 0.73]];
	const radius = (y) => {
		for (let i = 1; i < profile.length; i++) {
			const [r0, y0] = profile[i - 1], [r1, y1] = profile[i];
			if (y <= y1) return r0 + (r1 - r0) * Math.max(0, (y - y0) / (y1 - y0));
		}
		return 0;
	};
	const trunk = new THREE.Group();
	trunk.position.y = 0.08;
	body.add(trunk);
	trunk.add(S.part(new THREE.LatheGeometry(profile.map(([r, y]) => new THREE.Vector2(r, y)), 32), YELLOW));
	const surface = revolution(THREE, radius);
	const on = (points, color, a, y, lift = 0.008) => decal(THREE, S, trunk, surface, points, color, [Math.sin(a) * radius(y), y, Math.cos(a) * radius(y)], { lift });
	for (const side of [-1, 1]) {
		on(oval(0.082, 0.095), "#3a2a14", side * 0.45, 0.42, 0.006);
		on(oval(0.068, 0.082), "#ffffff", side * 0.45, 0.42, 0.012);
		on(oval(0.032, 0.048, -side * 0.008, -0.008), "#201408", side * 0.45, 0.42, 0.018);
	}
	// The green spots
	for (const [a, y, r] of [[0.1, 0.57, 0.035], [-0.75, 0.55, 0.028], [0.9, 0.57, 0.024], [2.4, 0.4, 0.045], [-2.2, 0.5, 0.035], [3.14, 0.22, 0.05], [-2.7, 0.27, 0.03], [1.9, 0.22, 0.032], [-1.6, 0.35, 0.028]]) on(oval(r, r), "#78c030", a, y);
	// The mouth : wide pink lips
	const mouth = new THREE.Group();
	mouth.position.set(0, 0.17, 0.33);
	mouth.rotation.x = 0.1;
	const ring = S.part(new THREE.TorusGeometry(0.13, 0.058, 12, 28), LIPS);
	ring.scale.set(1.35, 0.82, 1);
	mouth.add(ring);
	const hole = S.blob(0.16, 0.085, 0.035, MOUTH, { flat: true });
	mouth.add(hole);
	const tongue = S.blob(0.09, 0.03, 0.02, "#d84458", { flat: true });
	tongue.position.set(0, -0.045, 0.027);
	tongue.userData.noInk = true;
	mouth.add(tongue);
	trunk.add(mouth);
	// The hook : a brown vine curling over the crown
	trunk.add(tube(THREE, S, [[0, 0.7, 0], [0, 0.84, -0.03], [0, 0.93, 0.04], [0.02, 0.89, 0.13], [0.03, 0.81, 0.11]], 0.033, STEM));
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.31, 0.3, -0.03);
		const l = leaf(THREE, S, { length: 0.37, width: 0.26, color: LEAF, rib: RIB, curl: 0.3 });
		l.rotation.x = 0.35;
		arm.add(l);
		arm.rotation.z = -side * 0.95;
		trunk.add(arm);
		arms.push([arm, side]);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "boustiflor", 40, options, { span: 1.65, y: 0.5 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			body.position.y = step === 0 ? 0 : 0.1;
			body.rotation.z = step * 0.13;
			arms.forEach(([arm, side]) => { arm.rotation.z = -side * (0.95 + Math.abs(step) * 0.55); });
		},
	};
}
