// Ectoplasma : a round dark violet ghost, long pointed ears, a bristling back, red eyes over a huge white grin, stubby
// arms and legs, a little tail. Its walk : a swagger
import { sheet, turn, step as stepOf } from "./common.js";
import { ellipsoid, decal, oval, lit, spike } from "./surface.js";
import { SHADOW, SHADOW_LIT, DARK } from "./gastly_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const ball = new THREE.Group();
	ball.position.y = 0.5;
	body.add(ball);
	const radii = [0.43, 0.39, 0.36];
	ball.add(lit(S.blob(...radii, SHADOW), SHADOW_LIT));
	const point = (from, to, r) => ball.add(lit(spike(THREE, S, from, to, r, SHADOW, 8), SHADOW_LIT));
	for (const side of [-1, 1]) point([side * 0.24, 0.23, 0.02], [side * 0.5, 0.67, -0.02], 0.15);
	// The quills of the back
	for (const [x, y, len] of [[0, 0.36, 0.2], [-0.15, 0.24, 0.2], [0.15, 0.24, 0.2], [0, 0.14, 0.22], [-0.27, 0.07, 0.19], [0.27, 0.07, 0.19], [-0.13, -0.04, 0.2], [0.13, -0.04, 0.2]]) {
		const z = -radii[2] * Math.sqrt(Math.max(0.05, 1 - (x / radii[0]) ** 2 - (y / radii[1]) ** 2));
		point([x, y, z + 0.08], [x * 1.45, y * 1.35 + 0.05, z - len * 0.75], 0.11);
	}
	point([0, -0.2, -0.27], [0, -0.22, -0.62], 0.13);
	const surface = ellipsoid(THREE, ...radii);
	const on = (points, color, x, y, l) => decal(THREE, S, ball, surface, points, color, [x, y, radii[2] * Math.sqrt(Math.max(0.05, 1 - (x / radii[0]) ** 2 - (y / radii[1]) ** 2))], { lift: l, normal: [0, 0, 1] });
	for (const side of [-1, 1]) {
		const eye = [[-0.1, side * -0.06 + 0.035], [0.1, side * 0.06 + 0.035], [0.065, -0.05], [0, -0.068], [-0.065, -0.05]];
		on(eye.map(([a, b]) => [a * 1.18, b * 1.2]), DARK, side * 0.155, 0.075, 0.006);
		on(eye, "#f0343c", side * 0.155, 0.075, 0.013);
		on(oval(0.017, 0.024), "#ffffff", side * 0.13, 0.062, 0.02);
	}
	const grin = [[-0.3, 0.075], [-0.15, 0.02], [0, 0.005], [0.15, 0.02], [0.3, 0.075], [0.23, -0.055], [0.1, -0.12], [-0.1, -0.12], [-0.23, -0.055]];
	on(grin.map(([a, b]) => [a * 1.08, (b + 0.02) * 1.14 - 0.02]), DARK, 0, -0.095, 0.007);
	on(grin, "#ffffff", 0, -0.095, 0.014);
	for (const x of [-0.18, -0.09, 0, 0.09, 0.18]) on([[-0.007, 0.06 - Math.abs(x) * -0.1], [0.007, 0.06 - Math.abs(x) * -0.1], [0.007, -0.1 + Math.abs(x) * 0.25], [-0.007, -0.1 + Math.abs(x) * 0.25]], "#6c5878", x, -0.1, 0.021);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.38, -0.08, 0.06);
		const block = lit(S.box(0.28, 0.15, 0.15, SHADOW, 0.48), SHADOW_LIT);
		block.position.x = side * 0.08;
		arm.add(block);
		for (const t of [-1, 0, 1]) arm.add(lit(spike(THREE, S, [side * 0.18, t * 0.045, 0.01], [side * 0.31, t * 0.085, 0.04], 0.038, SHADOW, 8), SHADOW_LIT));
		arm.rotation.z = -side * 0.25;
		ball.add(arm);
		arms.push([arm, side]);
	}
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = lit(S.box(0.22, 0.18, 0.28, SHADOW, 0.48), SHADOW_LIT);
		root.add(foot);
		feet.push(foot);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "ectoplasma", 36, options, { span: 1.9, y: 0.52 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.set(-0.22, 0.09 + Math.max(0, step) * 0.09, 0.07 + step * 0.14);
			feet[1].position.set(0.22, 0.09 + Math.max(0, -step) * 0.09, 0.07 - step * 0.14);
			body.position.y = step === 0 ? 0 : 0.06;
			ball.rotation.z = step * 0.1;
			arms.forEach(([arm, side]) => { arm.rotation.y = step * 0.5; arm.rotation.z = -side * (0.25 - Math.abs(step) * 0.45); });
		},
	};
}
