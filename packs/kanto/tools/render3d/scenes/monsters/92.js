// Fantominus : a black ball with great white eyes and a fanged mouth, wrapped behind in puffs of violet gas, wisps
// floating around it. Its walk : it floats up and down, the gas billowing
import { sheet, turn, step as stepOf } from "./common.js";
import { ellipsoid, decal, oval, lit, spike } from "./surface.js";
import { GAS, GAS_LIT, DARK } from "./gastly_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const ball = new THREE.Group();
	ball.position.y = 0.45;
	body.add(ball);
	const R = 0.33;
	ball.add(lit(S.blob(R, R, R, "#2c2434"), "#463a52"));
	const surface = ellipsoid(THREE, R, R, R);
	// (The face turned up a little, towards the camera)
	const face = new THREE.Group();
	face.rotation.x = -0.14;
	ball.add(face);
	const on = (points, color, x, y, l) => decal(THREE, S, face, surface, points.map(([a, b]) => [a * 1.12, b * 1.12]), color, [x * 1.08, y, Math.sqrt(Math.max(0.01, R * R - x * x * 1.17 - y * y))], { lift: l, normal: [0, 0, 1] });
	for (const side of [-1, 1]) {
		on([[-0.095, side * -0.035 + 0.055], [-0.02, side * -0.007 + 0.07], [0.095, side * 0.035 + 0.055], [0.1, -0.015], [0.04, -0.07], [-0.04, -0.07], [-0.1, -0.015]], "#ffffff", side * 0.125, 0.045, 0.008);
		on(oval(0.025, 0.036), DARK, side * 0.095, 0.028, 0.015);
	}
	on([[-0.14, 0.02], [-0.06, -0.005], [0.06, -0.005], [0.14, 0.02], [0.09, -0.07], [0, -0.1], [-0.09, -0.07]], "#c82c4c", 0, -0.11, 0.008);
	on(oval(0.055, 0.026), "#f47c8c", 0, -0.175, 0.015);
	for (const side of [-1, 1]) face.add(spike(THREE, S, [side * 0.082, -0.11, 0.31], [side * 0.07, -0.185, 0.31], 0.027, "#ffffff"));
	// The gas : puffs around the back of the ball, none before its face
	const puffs = [];
	const count = 34;
	const rand = S.random(92);
	for (let i = 0; i < count; i++) {
		const y = 1 - 2 * (i + 0.5) / count, a = i * 2.39996;
		const d = new THREE.Vector3(Math.cos(a) * Math.sqrt(1 - y * y), y, Math.sin(a) * Math.sqrt(1 - y * y));
		// (The back of the ball shows in the middle : a dark hollow in the gas)
		if (d.z > 0.2 || d.z < -0.72) continue;
		const r = 0.12 + rand() * 0.05 + Math.max(0, d.y) * 0.02;
		const puff = lit(S.blob(r, r, r, GAS), GAS_LIT);
		const base = d.clone().multiplyScalar(R + 0.045);
		puff.position.copy(base);
		ball.add(puff);
		puffs.push([puff, base]);
	}
	// A flame of gas on top
	const flame = spike(THREE, S, [0, 0.38, -0.1], [0.06, 0.62, -0.2], 0.12, GAS);
	lit(flame, GAS_LIT);
	ball.add(flame);
	const wisps = [];
	for (const [x, y, z, r] of [[-0.55, 0.28, -0.05, 0.07], [0.5, 0.42, -0.1, 0.085], [0.55, -0.12, 0.05, 0.055], [-0.46, 0.52, -0.1, 0.045]]) {
		const wisp = lit(S.blob(r, r, r, GAS), GAS_LIT);
		wisp.position.set(x, y, z);
		ball.add(wisp);
		wisps.push([wisp, [x, y, z]]);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "fantominus", 33, options, { span: 1.75, y: 0.52 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			body.position.y = step === 0 ? 0 : 0.1;
			ball.rotation.z = step * 0.07;
			puffs.forEach(([puff, base], i) => { const k = 1 + step * (i % 2 ? 0.09 : -0.05); puff.position.copy(base).multiplyScalar(k); });
			wisps.forEach(([wisp, [x, y, z]], i) => { wisp.position.set(x - step * (i % 2 ? 0.06 : -0.05), y + step * (i % 2 ? -0.08 : 0.09), z); });
			flame.rotation.x = -0.4 - step * 0.2;
			flame.rotation.z = -0.25 + step * 0.35;
		},
	};
}
