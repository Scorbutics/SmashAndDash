// The balloons of the line of Rondoudou (39 Rondoudou, 40 Grodoudou), in the manner of Cube World : a round soft block,
// huge blue eyes, the curled tuft on the forehead, pointed ears dark inside (Grodoudou : the long ears, the white
// belly), stubby arms and feet. The walk : bouncing, squashed and stretched. (Not a scene)
import { sheet } from "./common.js";
import { block, flat, taper, spike, discEyes, curl, waddle } from "./mammals_kit.js";

// "o" : { name, unit, big, skin, deep, size : [w, h, d], ear : [r, h, angle], belly }
export function buildBalloon(THREE, S, options, o) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const [w, h, d] = o.size;
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		block(S, foot, [0.17, 0.1, 0.22], o.deep, [0, 0.05, 0]);
		foot.userData.base = [side * w * 0.25, 0, 0.07];
		foot.position.set(...foot.userData.base);
		body.add(foot);
		feet.push(foot);
	}
	const torso = new THREE.Group();
	torso.position.y = 0.05;
	body.add(torso);
	const ball = new THREE.Group();
	ball.position.y = h / 2;
	torso.add(ball);
	const r = [w / 2 * 1.04, h / 2 * 1.03, d / 2 * 1.04];
	const skin = S.blob(...r, o.skin);
	ball.add(skin);
	// (the front of the ball at a height)
	const front = (y, x = 0) => r[2] * Math.sqrt(Math.max(0, 1 - (x / r[0]) ** 2 - (y / r[1]) ** 2));
	const face = d / 2;
	if (o.belly) {
		const belly = S.blob(w * 0.36, h * 0.29, d * 0.3, o.belly);
		belly.position.set(0, -h * 0.2, d * 0.245);
		ball.add(belly);
	}
	discEyes(THREE, S, ball, r, { x: w * 0.24, y: h * o.eyeY, size: [0.17 * o.eye, 0.19 * o.eye] });
	for (const side of [-1, 1]) flat(S, ball, [0.07, 0.035, 0.03], "#ee5f86", [side * w * 0.37, -h * 0.13, front(-h * 0.13, w * 0.37) - 0.008], [0, side * 0.7, 0]);
	flat(S, ball, [0.07, 0.028, 0.02], "#9a2c4c", [0, -h * 0.14, (o.belly ? d * 0.545 : front(-h * 0.14)) + 0.006]);
	// The tuft : a thick lock falling and curled on the forehead
	const lock = new THREE.Group();
	lock.position.set(0, h / 2 - 0.025, face - 0.1);
	lock.rotation.y = Math.PI / 2 - 0.2;
	ball.add(lock);
	taper(THREE, S, lock, [[0, -0.03, -0.14], [0, 0.07, -0.02], ...curl([0, 0.04, 0.13], 0.1, 1.1, Math.PI / 2 - 0.4, -1)], (t) => 0.08 * (1 - t * 0.65), o.curl);
	const [er, eh, ea] = o.ear;
	const ears = [];
	for (const side of [-1, 1]) {
		ears.push(spike(THREE, S, ball, { r: er, h: eh, color: o.skin, inner: "#4c2c36", at: [side * w * 0.3, h * 0.33, -0.02], rotation: [-0.08, 0, -side * ea], flatten: 0.6 }));
	}
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * (w / 2 - 0.02), -h * 0.12, 0.07);
		block(S, arm, [0.1, 0.18, 0.11], o.skin, [side * 0.04, -0.04, 0.02], [-0.2, 0, side * 0.85]);
		ball.add(arm);
		arms.push(arm);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, o.name, o.unit, options, o.big),
		pose(view) {
			const step = waddle(S, { root, body, feet, arms }, view, { stride: 0.08, bounce: 0.06, swing: 0.5, roll: 0.09 });
			torso.scale.set(step === 0 ? 1.03 : 0.97, step === 0 ? 0.96 : 1.03, 1);
			ears.forEach((ear, i) => { ear.rotation.x = -0.08 - Math.abs(step) * 0.22; });
		},
	};
}
