// Spectrum : a violet ghost head bristling with points, great slanted eyes and a wide grin, two clawed hands floating
// free. Its walk : it floats, its hands drifting in turn
import { sheet, turn, step as stepOf } from "./common.js";
import { ellipsoid, decal, oval, lit, spike } from "./surface.js";
import { GHOST, GHOST_LIT, DARK } from "./gastly_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const head = new THREE.Group();
	head.position.y = 0.5;
	body.add(head);
	const radii = [0.35, 0.29, 0.28];
	head.add(lit(S.blob(...radii, GHOST), GHOST_LIT));
	const point = (from, to, r) => head.add(lit(spike(THREE, S, from, to, r, GHOST, 8), GHOST_LIT));
	for (const side of [-1, 1]) {
		point([side * 0.18, 0.14, -0.02], [side * 0.43, 0.54, -0.05], 0.14);
		point([side * 0.24, 0.0, -0.05], [side * 0.62, 0.12, -0.14], 0.12);
		point([side * 0.2, -0.12, -0.05], [side * 0.46, -0.2, -0.14], 0.1);
		point([side * 0.1, 0.1, -0.2], [side * 0.22, 0.3, -0.55], 0.11);
	}
	point([0, -0.02, -0.18], [0, -0.04, -0.62], 0.16);
	// The wisp of the body below, curling back
	point([0, -0.18, -0.02], [0, -0.42, -0.16], 0.18);
	const surface = ellipsoid(THREE, ...radii);
	const on = (points, color, x, y, l) => decal(THREE, S, head, surface, points, color, [x, y, radii[2] * Math.sqrt(Math.max(0.05, 1 - (x / radii[0]) ** 2 - (y / radii[1]) ** 2))], { lift: l, normal: [0, 0, 1] });
	for (const side of [-1, 1]) {
		const eye = [[-0.1, side * -0.055 + 0.04], [0.1, side * 0.055 + 0.04], [0.065, -0.05], [-0.02, -0.072], [-0.075, -0.035]];
		on(eye.map(([a, b]) => [a * 1.18, b * 1.2]), DARK, side * 0.135, 0.065, 0.006);
		on(eye, "#ffffff", side * 0.135, 0.065, 0.013);
		on(oval(0.018, 0.028), DARK, side * 0.108, 0.048, 0.02);
	}
	on([[-0.23, 0.045], [-0.1, 0.0], [0.1, 0.0], [0.23, 0.045], [0.14, -0.085], [0, -0.115], [-0.14, -0.085]], "#4a1038", 0, -0.09, 0.007);
	on([[-0.09, -0.01], [0, 0.015], [0.09, -0.01], [0.05, -0.045], [-0.05, -0.045]], "#e4648c", 0, -0.15, 0.015);
	for (const [x, h] of [[-0.12, -0.05], [-0.04, -0.045], [0.04, -0.045], [0.12, -0.05]]) on([[-0.028, 0.012], [0.028, 0.012], [0, h]], "#ffffff", x, -0.093, 0.018);
	// The hands : a palm, three fingers with their claws
	const hands = [];
	for (const side of [-1, 1]) {
		const hand = new THREE.Group();
		hand.add(lit(S.blob(0.12, 0.1, 0.1, GHOST), GHOST_LIT));
		for (const t of [-1, 0, 1]) hand.add(lit(spike(THREE, S, [t * 0.07, -0.02, 0.04], [t * 0.15, -0.09, 0.22], 0.055, GHOST, 8), GHOST_LIT));
		hand.add(lit(spike(THREE, S, [-side * 0.06, 0.0, 0.02], [-side * 0.2, 0.08, 0.08], 0.05, GHOST, 8), GHOST_LIT));
		root.add(hand);
		hands.push([hand, side]);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "spectrum", 35, options, { span: 2.0, y: 0.45 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			body.position.y = step === 0 ? 0 : 0.09;
			head.rotation.z = step * 0.1;
			hands.forEach(([hand, side]) => {
				const s = side * step;
				hand.position.set(side * 0.5, 0.17 + s * 0.09, 0.25 + s * 0.12);
				hand.rotation.z = side * 0.25 - step * 0.2;
			});
		},
	};
}
