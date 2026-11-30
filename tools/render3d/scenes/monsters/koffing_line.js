// What the line of Smogo shares (109 Smogo, 110 Smogogo) : a violet ball of gas studded with craters, its face, the pale
// skull and bones, the yellow clouds around
import { ellipsoid, decal, oval, lit } from "./surface.js";

export const BODY = "#7464c4";
export const BODY_LIT = "#8c7cd8";
const DEEP = "#4c3c90";
const CREAM = "#f4e8b0";
const INK = "#241438";

// The ball of radius R in "parent" : its craters, its face ("grin" : a wide toothy mouth, "frown" : a small one),
// "skull" : the mark under it
export function head(THREE, S, parent, R, { mouth = "grin", skull = true, craters = null } = {}) {
	// (The whole turned back a little : its face and its skull towards the camera)
	const ball = new THREE.Group();
	const tilt = new THREE.Group();
	tilt.rotation.x = -0.32;
	tilt.add(ball);
	parent.add(tilt);
	ball.add(lit(S.blob(R, R * 0.96, R, BODY), BODY_LIT));
	const k = R / 0.36;
	// The craters : short chimneys, dark inside, none on the face
	for (const [yaw, pitch, size] of craters ?? [[0, 72, 1], [75, 38, 1.1], [-80, 32, 0.9], [140, 5, 1.2], [-135, 40, 1], [185, 42, 1.15], [100, -25, 0.8], [-110, -15, 1], [-160, -25, 0.8], [45, 55, 0.7]]) {
		const a = yaw * Math.PI / 180, e = pitch * Math.PI / 180;
		const d = new THREE.Vector3(Math.cos(e) * Math.sin(a), Math.sin(e), Math.cos(e) * Math.cos(a));
		const crater = new THREE.Group();
		const chimney = lit(S.part(new THREE.CylinderGeometry(0.058 * k * size, 0.095 * k * size, 0.09 * k, 14), BODY), BODY_LIT);
		crater.add(chimney);
		const hole = S.blob(0.042 * k * size, 0.012 * k, 0.042 * k * size, DEEP, { flat: true });
		hole.position.y = 0.047 * k;
		hole.userData.noInk = true;
		crater.add(hole);
		crater.position.copy(d).multiplyScalar(R * 1.0);
		crater.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), d);
		ball.add(crater);
	}
	const surface = ellipsoid(THREE, R, R * 0.96, R);
	const on = (points, color, x, y, l) => decal(THREE, S, ball, surface, points.map(([a, b]) => [a * k * 1.14, b * k * 1.14]), color, [x * k * 1.1, y * k, Math.sqrt(Math.max(0.01, R * R - (x * k * 1.1) ** 2 - (y * k) ** 2))], { lift: l, normal: [0, 0, 1] });
	for (const side of [-1, 1]) {
		// Heavy lids over the eyes
		on([[-0.075, side * -0.012 + 0.025], [0.075, side * 0.012 + 0.025], [0.056, -0.045], [-0.056, -0.045]], INK, side * 0.125, 0.09, 0.007);
		on([[-0.058, side * -0.009 + 0.008], [0.058, side * 0.009 + 0.008], [0.043, -0.032], [-0.043, -0.032]], "#ffffff", side * 0.125, 0.09, 0.013);
		on(oval(0.019, 0.022), INK, side * 0.112, 0.073, 0.019);
	}
	if (mouth === "grin") {
		on([[-0.175, 0.03], [-0.06, 0.004], [0.06, 0.004], [0.175, 0.03], [0.11, -0.065], [0, -0.085], [-0.11, -0.065]], "#481c48", 0, -0.025, 0.008);
		for (const x of [-0.09, 0.09]) on([[-0.032, 0.012], [0.032, 0.012], [0, -0.055]], "#ffffff", x, -0.024, 0.015);
	} else {
		on([[-0.12, -0.035], [-0.05, 0.012], [0.05, 0.012], [0.12, -0.035], [0.06, -0.05], [-0.06, -0.05]], "#481c48", 0, -0.04, 0.008);
		for (const x of [-0.055, 0.055]) on([[-0.024, 0.01], [0.024, 0.01], [0, -0.035]], "#ffffff", x, -0.035, 0.015);
	}
	if (skull) {
		for (const turn of [-1, 1]) {
			const c = Math.cos(turn * 0.55), s = Math.sin(turn * 0.55);
			const bar = [[-0.115, -0.018], [0.115, -0.018], [0.115, 0.018], [-0.115, 0.018]].map(([a, b]) => [a * c - b * s, a * s + b * c]);
			on(bar, CREAM, 0, -0.225, 0.009);
		}
		on(oval(0.06, 0.05), CREAM, 0, -0.18, 0.015);
		for (const side of [-1, 1]) on(oval(0.015, 0.017), DEEP, side * 0.023, -0.18, 0.021);
	}
	return ball;
}

// A puff of the yellow gas
export function cloud(THREE, S, parent, [x, y, z], r) {
	const group = new THREE.Group();
	for (const [dx, dy, s] of [[0, 0, 1], [0.8, -0.25, 0.7], [-0.55, 0.5, 0.6]]) {
		const puff = S.blob(r * s, r * s, r * s, "#d8c460");
		puff.position.set(dx * r, dy * r, 0);
		group.add(puff);
	}
	group.position.set(x, y, z);
	parent.add(group);
	return { group, base: [x, y, z] };
}

// The clouds drift in the walk
export function drift(clouds, step) {
	clouds.forEach(({ group, base: [x, y, z] }, i) => {
		const k = i % 2 ? 1 : -1;
		group.position.set(x * (1 + step * 0.08 * k), y + step * 0.08 * k, z);
		group.scale.setScalar(1 + step * 0.18 * k);
	});
}
