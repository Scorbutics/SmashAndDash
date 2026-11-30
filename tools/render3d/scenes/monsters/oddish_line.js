// The line of Mystherbe (43 Mystherbe, 44 Ortide, 45 Rafflesia) : a round blue body on two little feet, long leaves on
// the head, then a flower, then a huge one. Their walk : the feet in turn, a hop, a waddle
import { sheet, turn, step as stepOf } from "./common.js";
import { ellipsoid, decal, oval, lit } from "./surface.js";

export const BLUE = "#3c6cc8";
export const BLUE_DEEP = "#2c4c94";
export const BLUE_LIT = "#6c98e4";

// The root, the body (its centre at height y, its radii) and the feet ; "arms" : two little ones
export function walker(THREE, S, { rx, ry, rz, y, color = BLUE, foot = 0.16, spread = 0.13, arms = false }) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const f = lit(S.box(foot, foot * 0.7, foot * 1.35, BLUE_DEEP, 0.48), "#456cb8");
		f.position.set(side * spread, foot * 0.35, 0.04);
		root.add(f);
		feet.push(f);
	}
	const trunk = new THREE.Group();
	trunk.position.y = y;
	body.add(trunk);
	trunk.add(lit(S.blob(rx, ry, rz, color), BLUE_LIT));
	const hands = [];
	if (arms) {
		for (const side of [-1, 1]) {
			const arm = lit(S.box(0.2, 0.11, 0.12, color, 0.48), BLUE_LIT);
			arm.position.set(side * (rx + 0.03), -ry * 0.2, 0.05);
			arm.rotation.z = -side * 0.55;
			trunk.add(arm);
			hands.push(arm);
		}
	}
	const surface = ellipsoid(THREE, rx, ry, rz);
	function pose(view) {
		turn(S, root, view);
		const step = stepOf(view);
		feet[0].position.set(-spread, foot * 0.35 + Math.max(0, step) * 0.06, 0.04 + step * 0.09);
		feet[1].position.set(spread, foot * 0.35 + Math.max(0, -step) * 0.06, 0.04 - step * 0.09);
		body.position.y = step === 0 ? 0 : 0.045;
		body.rotation.z = step * 0.08;
		hands.forEach((arm, i) => { arm.rotation.z = (i === 0 ? 1 : -1) * (0.55 - Math.abs(step) * 0.45); });
		return step;
	}
	// A flat accent on the face : "points" at (x, y) of the front of the body
	const face = (points, c, x, fy, lift = 0.008, roll = 0) => decal(THREE, S, trunk, surface, points, c, [x, fy, rz * Math.sqrt(Math.max(0.05, 1 - (x / rx) ** 2 - (fy / ry) ** 2))], { lift, roll });
	return { root, body, trunk, feet, hands, pose, face, views: (name, unit, options, big) => sheet(S, name, unit, options, big) };
}

// The round red eyes of Mystherbe and Rafflesia
export function beadEyes(w, { x, y, size = 1 }) {
	for (const side of [-1, 1]) {
		w.face(oval(0.062 * size, 0.08 * size), "#2c1a20", side * x, y, 0.006);
		w.face(oval(0.047 * size, 0.064 * size), "#e83a44", side * x, y, 0.012);
		w.face(oval(0.019 * size, 0.024 * size), "#ffffff", side * x - 0.016 * size, y + 0.026 * size, 0.018);
	}
}
