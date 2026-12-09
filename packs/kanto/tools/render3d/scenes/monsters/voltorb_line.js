// What the line of Voltorbe shares (100 Voltorbe, 101 Électrode) : a ball in two halves, its walk (it hops and rolls)
import { turn, step as stepOf } from "./common.js";
import { ellipsoid, decal, lit } from "./surface.js";

export const RED = "#e0302c";
export const RED_LIT = "#f2463a";
export const WHITE = "#e8e8e4";
export const INK = "#1c1414";

// The ball of radius R, the colours of its halves. Returns { root, body, ball, on (a flat accent on its front), pose }
export function sphere(THREE, S, R, top, bottom) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const ball = new THREE.Group();
	ball.position.y = R;
	body.add(ball);
	for (const [color, start] of [[top, 0], [bottom, Math.PI / 2]]) {
		const half = S.part(new THREE.SphereGeometry(R, 40, 18, 0, Math.PI * 2, start, Math.PI / 2), color);
		lit(half, color === RED ? RED_LIT : "#ffffff");
		ball.add(half);
	}
	// The seam of the two halves
	const seam = S.part(new THREE.TorusGeometry(R, 0.009, 6, 64), "#3a2424", { flat: true });
	seam.rotation.x = Math.PI / 2;
	seam.userData.noInk = true;
	ball.add(seam);
	const surface = ellipsoid(THREE, R, R, R);
	// (The face turned up a little, towards the camera)
	const face = new THREE.Group();
	face.rotation.x = -0.16;
	ball.add(face);
	const on = (points, color, x, y, l = 0.008) => decal(THREE, S, face, surface, points, color, [x, y, Math.sqrt(Math.max(0.01, R * R - x * x - y * y))], { lift: l, normal: [0, 0, 1] });
	function pose(view) {
		turn(S, root, view);
		const step = stepOf(view);
		// It hops, rocking from a side to the other
		body.position.y = step === 0 ? 0 : 0.09;
		ball.rotation.z = step * 0.28;
		ball.rotation.x = step === 0 ? 0 : 0.14;
		ball.scale.set(step === 0 ? 1.02 : 0.98, step === 0 ? 0.97 : 1.02, 1);
	}
	return { root, body, ball, on, pose };
}
