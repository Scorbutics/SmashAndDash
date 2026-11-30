// Chétiflor : a yellow bud of a head with pink lips on a thin brown stem, two leaves for arms, little roots for feet
import { sheet, turn, step as stepOf } from "./common.js";
import { ellipsoid, decal, oval, leaf, tube } from "./surface.js";
import { YELLOW, LEAF, RIB, LIPS, MOUTH, STEM } from "./bellsprout_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// The roots : two feet spread, a third behind
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		foot.add(tube(THREE, S, [[0, 0.17, 0], [side * 0.08, 0.1, 0.01], [side * 0.13, 0.035, 0.05], [side * 0.18, 0.035, 0.12]], 0.042, STEM));
		root.add(foot);
		feet.push(foot);
	}
	body.add(tube(THREE, S, [[0, 0.14, 0], [0.02, 0.28, -0.02], [-0.01, 0.42, -0.02], [0, 0.55, 0]], 0.044, STEM));
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.02, 0.34, -0.01);
		const l = leaf(THREE, S, { length: 0.42, width: 0.26, color: LEAF, rib: RIB, curl: 0.35 });
		// (Out to the side, its face up and forward)
		l.rotation.set(0.5, 0, 0);
		arm.add(l);
		arm.rotation.z = -side * 1.35;
		body.add(arm);
		arms.push([arm, side]);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.8, 0.01);
	body.add(head);
	const radii = [0.29, 0.31, 0.29];
	head.add(S.blob(...radii, YELLOW));
	const surface = ellipsoid(THREE, ...radii);
	for (const side of [-1, 1]) {
		const at = [side * 0.13, 0.03, 0.25];
		decal(THREE, S, head, surface, oval(0.04, 0.062), "#241c14", at, { lift: 0.007 });
		decal(THREE, S, head, surface, oval(0.015, 0.02, -0.01, 0.024), "#ffffff", at, { lift: 0.013 });
		decal(THREE, S, head, surface, oval(0.04, 0.02), "#f2905a", [side * 0.21, -0.07, 0.19], { lift: 0.006 });
	}
	// The lips : a thick pink ring at the bottom of the face, pushed out
	const lips = new THREE.Group();
	lips.position.set(0, -0.16, 0.26);
	lips.rotation.x = 0.35;
	const ring = S.part(new THREE.TorusGeometry(0.095, 0.045, 12, 24), LIPS);
	ring.scale.set(1.15, 0.85, 1);
	lips.add(ring);
	const hole = S.blob(0.085, 0.06, 0.03, MOUTH, { flat: true });
	lips.add(hole);
	head.add(lips);
	// The little leaf stalk on the crown
	const sprig = S.box(0.05, 0.11, 0.05, STEM, 0.45);
	sprig.position.set(0, 0.33, -0.02);
	sprig.rotation.z = -0.35;
	head.add(sprig);
	S.ink(root);

	return {
		root,
		views: sheet(S, "chetiflor", 30, options, { span: 1.65, y: 0.58 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.set(0, Math.max(0, step) * 0.07, step * 0.08);
			feet[1].position.set(0, Math.max(0, -step) * 0.07, -step * 0.08);
			body.position.y = step === 0 ? 0 : 0.035;
			body.rotation.z = step * 0.06;
			head.rotation.z = -step * 0.16;
			arms.forEach(([arm, side]) => { arm.rotation.z = -side * (1.35 - step * side * 0.35); });
		},
	};
}
