// Empiflor : a tall yellow pitcher, its great mouth open on top between pink lips, white fangs, a leaf for a lid, a long
// brown vine falling behind it, two big leaves at its sides
import { sheet, turn, step as stepOf } from "./common.js";
import { revolution, decal, oval, leaf, tube, spike } from "./surface.js";
import { YELLOW, LEAF, RIB, LIPS, MOUTH, STEM } from "./bellsprout_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const profile = [[0, 0.0], [0.17, 0.01], [0.28, 0.08], [0.33, 0.22], [0.31, 0.38], [0.25, 0.52], [0.25, 0.64], [0.31, 0.76]];
	const radius = (y) => {
		for (let i = 1; i < profile.length; i++) {
			const [r0, y0] = profile[i - 1], [r1, y1] = profile[i];
			if (y <= y1) return r0 + (r1 - r0) * Math.max(0, (y - y0) / (y1 - y0));
		}
		return 0.31;
	};
	const trunk = new THREE.Group();
	trunk.position.y = 0.04;
	body.add(trunk);
	trunk.add(S.part(new THREE.LatheGeometry(profile.map(([r, y]) => new THREE.Vector2(r, y)), 32), YELLOW));
	const surface = revolution(THREE, radius);
	const on = (points, color, a, y, lift = 0.008) => decal(THREE, S, trunk, surface, points, color, [Math.sin(a) * radius(y), y, Math.cos(a) * radius(y)], { lift });
	// The angry eyes under the lip
	for (const side of [-1, 1]) {
		on([[-0.1, side * -0.03 + 0.045], [0.1, side * 0.03 + 0.045], [0.078, -0.065], [-0.078, -0.065]], "#3a2410", side * 0.45, 0.46, 0.007);
		on([[-0.08, side * -0.027 + 0.022], [0.08, side * 0.027 + 0.022], [0.06, -0.048], [-0.06, -0.048]], "#ffffff", side * 0.45, 0.46, 0.014);
		on(oval(0.028, 0.04, -side * 0.014, -0.014), "#b0202c", side * 0.45, 0.46, 0.02);
	}
	for (const [a, y, r] of [[0.2, 0.2, 0.04], [-0.55, 0.14, 0.03], [0.85, 0.28, 0.026], [-1.4, 0.24, 0.045], [2.0, 0.3, 0.04], [-2.5, 0.16, 0.035], [2.8, 0.14, 0.03]]) on(oval(r, r * 1.2), "#7cc22c", a, y);
	// The mouth : the dark throat, the lips around it, the whole tilted forward ; the fangs
	const mouth = new THREE.Group();
	mouth.position.set(0, 0.8, 0.02);
	mouth.rotation.x = 0.35;
	const throat = S.blob(0.3, 0.05, 0.3, MOUTH, { flat: true });
	throat.userData.noInk = true;
	mouth.add(throat);
	const ring = S.part(new THREE.TorusGeometry(0.3, 0.07, 14, 32), LIPS);
	ring.rotation.x = Math.PI / 2;
	mouth.add(ring);
	for (const a of [-0.55, 0.55]) mouth.add(spike(THREE, S, [Math.sin(a) * 0.32, 0.0, Math.cos(a) * 0.34], [Math.sin(a) * 0.33, -0.19, Math.cos(a) * 0.39], 0.055, "#ffffff"));
	trunk.add(mouth);
	// The lid : a stalk at the back of the mouth, the leaf over it
	const lid = new THREE.Group();
	lid.position.set(0, 0.8, -0.28);
	trunk.add(lid);
	lid.add(tube(THREE, S, [[0, 0, 0], [0, 0.17, -0.04], [0, 0.31, 0.02]], 0.04, STEM));
	const cap = new THREE.Group();
	cap.position.set(0, 0.31, 0.02);
	for (const [yaw, length] of [[0, 0.46], [75, 0.34], [-75, 0.34], [150, 0.24], [-150, 0.24]]) {
		const holder = new THREE.Group();
		holder.rotation.y = yaw * Math.PI / 180;
		const l = leaf(THREE, S, { length, width: length * 0.62, color: LEAF, rib: RIB, curl: 0.35 });
		l.rotation.x = Math.PI / 2 - 0.12;
		holder.add(l);
		cap.add(holder);
	}
	lid.add(cap);
	// The vine : from the top, falling behind, a yellow leaf at its end
	const vine = new THREE.Group();
	vine.position.set(0, 1.1, -0.27);
	vine.add(tube(THREE, S, [[0, 0, 0], [0.03, 0.14, -0.16], [0.1, 0.02, -0.38], [0.18, -0.34, -0.42], [0.25, -0.68, -0.38]], 0.028, STEM));
	const tip = leaf(THREE, S, { length: 0.23, width: 0.15, color: YELLOW, curl: 0 });
	tip.position.set(0.25, -0.68, -0.38);
	tip.rotation.z = -2.2;
	vine.add(tip);
	trunk.add(vine);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.27, 0.24, 0.0);
		const l = leaf(THREE, S, { length: 0.47, width: 0.29, color: LEAF, rib: RIB, curl: 0.3 });
		l.rotation.x = 0.3;
		arm.add(l);
		arm.rotation.z = -side * 1.05;
		trunk.add(arm);
		arms.push([arm, side]);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "empiflor", 36, options, { span: 2.1, y: 0.65 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			body.position.y = step === 0 ? 0 : 0.08;
			body.rotation.z = step * 0.1;
			lid.rotation.x = step === 0 ? 0 : -0.14;
			vine.rotation.z = -step * 0.16;
			arms.forEach(([arm, side]) => { arm.rotation.z = -side * (1.05 + Math.abs(step) * 0.45); });
		},
	};
}
