// The fairies of the line of Mélofée (35 Mélofée, 36 Mélodelfe), in the manner of Cube World : one soft round pink
// block, the head and the body, pointed ears tipped brown, the curl on the forehead, the little wings, the curled tail,
// tiny arms and feet. The walk : hops, the wings flapping. (Not a scene)
import { sheet } from "./common.js";
import { block, flat, ball, taper, spike, curl, waddle } from "./mammals_kit.js";

// "o" : { name, unit, big, skin, deep, size : [w, h, d], ear : [r, h, angle], wing : the number of feathers }
export function buildFairy(THREE, S, options, o) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const [w, h, d] = o.size;
	const legY = 0.07;
	const y = legY + h / 2;
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		block(S, foot, [0.16, 0.11, 0.2], o.deep, [0, 0.055, 0]);
		foot.userData.base = [side * w * 0.26, 0, 0.05];
		foot.position.set(...foot.userData.base);
		body.add(foot);
		feet.push(foot);
	}
	const torso = new THREE.Group();
	torso.position.y = y;
	body.add(torso);
	block(S, torso, [w, h, d], o.skin, [0, 0, 0], [0, 0, 0], 0.48);
	const face = d / 2;
	// The face : the eyes, the pink-red cheeks, the smile with its little fang
	S.eyes(THREE, torso, { y: h * 0.04, spread: w * 0.2, face: face - 0.004, size: o.eye, blush: null });
	for (const side of [-1, 1]) flat(S, torso, [0.085, 0.05, 0.03], "#ee5f78", [side * w * 0.31, -h * 0.1, face - 0.012], [0, side * 0.2, 0]);
	flat(S, torso, [0.11, 0.025, 0.02], "#8a2c44", [0, -h * 0.13, face + 0.004]);
	for (const side of [-1, 1]) flat(S, torso, [0.04, 0.022, 0.02], "#8a2c44", [side * 0.065, -h * 0.112, face + 0.002], [0, 0, side * 0.6]);
	// The curl on the forehead : a thick lock rolled
	const lock = new THREE.Group();
	lock.position.set(0.01, h / 2 - 0.06, face - 0.02);
	lock.rotation.y = Math.PI / 2 - 0.12;
	torso.add(lock);
	taper(THREE, S, lock, [[-0.02, -0.03, 0.1], [0, 0.06, 0.05], ...curl([0, 0.11, -0.05], 0.085, 1.1, Math.PI / 2, -1)], (t) => 0.055 * (1 - t * 0.65), o.curl);
	// The ears : pointed, out to the sides, their tips brown
	const [er, eh, ea] = o.ear;
	for (const side of [-1, 1]) {
		spike(THREE, S, torso, { r: er, h: eh, color: o.skin, tip: "#6a4038", cut: 0.56, at: [side * w * 0.3, h * 0.36, -0.02], rotation: [-0.1, 0, -side * ea], flatten: 0.55 });
	}
	// The arms
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * (w / 2 - 0.02), -h * 0.08, 0.05);
		block(S, arm, [0.1, 0.2, 0.11], o.skin, [side * 0.035, -0.06, 0.02], [-0.3, 0, side * 0.7]);
		torso.add(arm);
		arms.push(arm);
	}
	// The wings : on the back, soft feathers fanned, a darker pink
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		wing.position.set(side * w * 0.3, h * 0.05, -d / 2 + 0.02);
		torso.add(wing);
		for (let i = 0; i < o.wing; i++) {
			const feather = new THREE.Group();
			feather.rotation.z = side * (0.75 - i * 0.48);
			wing.add(feather);
			const length = o.wingLength * (1 - i * 0.16);
			block(S, feather, [length, 0.09, 0.05], o.wingColor, [side * length / 2, 0, -0.02 - i * 0.012]);
		}
		wing.rotation.y = side * 0.5;
		wings.push(wing);
	}
	// The tail : a thick curl out behind
	const tail = new THREE.Group();
	tail.position.set(0, -h * 0.24, -d / 2 + 0.03);
	torso.add(tail);
	taper(THREE, S, tail, [[0, -0.04, 0.04], [0, -0.05, -0.1], ...curl([0, 0.04, -0.2], 0.12 * o.tail, 1.15, -Math.PI / 2, -1)], (t) => 0.085 * o.tail * (1 - t * 0.65), o.curl);
	S.ink(root);

	return {
		root,
		views: sheet(S, o.name, o.unit, options, o.big),
		pose(view) {
			const step = waddle(S, { root, body, feet, arms }, view, { stride: 0.08, bounce: 0.05, swing: 0.5 });
			wings.forEach((wing, i) => { wing.rotation.y = (i === 0 ? -1 : 1) * (0.5 - Math.abs(step) * 0.45); });
			tail.rotation.y = step * 0.35;
		},
	};
}
