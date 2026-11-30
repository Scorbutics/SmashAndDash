// The dogs of the line of Caninos (58 Caninos, 59 Arcanin), in the manner of Cube World : orange soft blocks striped
// black on four legs, the cream muzzle, the fluffy cream fur : Caninos the tuft on the head and the plume of its tail,
// Arcanin the great mane around its head, the tufts at its legs. (Not a scene)
import { sheet } from "./common.js";
import { block, flat, ball, taper, spike, irisEyes, quadruped } from "./mammals_kit.js";

const ORANGE = "#f27828", CREAM = "#f6dca4", CREAM_DEEP = "#e8c488", STRIPE = "#3a2a2c";

// A stripe over the back and down the sides, at z
function stripe(S, torso, [w, h], z, wide = 0.065) {
	flat(S, torso, [w * 0.74, 0.03, wide], STRIPE, [0, h / 2 - 0.006, z]);
	for (const side of [-1, 1]) {
		flat(S, torso, [0.03, h * 0.55, wide], STRIPE, [side * (w / 2 - 0.006), h * 0.14, z], [0.25, 0, 0]);
		flat(S, torso, [0.045, 0.045, wide], STRIPE, [side * (w / 2 - 0.035), h / 2 - 0.035, z], [0, 0, Math.PI / 4]);
	}
}

// A fluff : soft blocks around, [x, y, z, size, colour]
function fluff(S, parent, list) {
	for (const [x, y, z, s, color = CREAM] of list) ball(S, parent, [s, s * 0.92, s], color, [x, y, z], [0, 0, 0], { facets: true });
}

export function build58(THREE, S, options) {
	const q = quadruped(THREE, S, {
		leg: [0.12, 0.17, 0.13], legColor: ORANGE, paw: CREAM, hips: [0.15, 0.14, -0.19], center: 0.07, stride: 0.075,
		torso: { size: [0.4, 0.32, 0.5], color: ORANGE, y: 0.32, z: -0.03 },
		head: { size: [0.54, 0.42, 0.42], color: ORANGE, y: 0.61, z: 0.21 },
	});
	const { head, torso, body } = q;
	stripe(S, torso, [0.4, 0.32], -0.02);
	stripe(S, torso, [0.4, 0.32], -0.17);
	fluff(S, torso, [[0, -0.04, 0.23, 0.15], [-0.11, 0.02, 0.2, 0.1], [0.11, 0.02, 0.2, 0.1]]);
	const face = 0.21;
	block(S, head, [0.26, 0.16, 0.14], CREAM, [0, -0.11, face + 0.01]);
	flat(S, head, [0.07, 0.05, 0.03], "#2c2024", [0, -0.07, face + 0.085]);
	flat(S, head, [0.1, 0.018, 0.02], "#8a3c28", [0, -0.145, face + 0.082]);
	irisEyes(THREE, S, head, { y: 0.02, spread: 0.16, face: face + 0.002, size: 1.05, iris: "#2c1c1c" });
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.13, h: 0.24, color: ORANGE, inner: STRIPE, at: [side * 0.22, 0.13, -0.05], rotation: [-0.1, 0, -side * 0.65] });
		// (the stripes at the sides of the head, the cream cheeks)
		flat(S, head, [0.03, 0.05, 0.2], STRIPE, [side * 0.266, 0.01, 0.0], [0.3, 0, 0]);
		fluff(S, head, [[side * 0.25, -0.13, 0.04, 0.08]]);
	}
	// The tuft on the head
	fluff(S, head, [[0, 0.23, 0.08, 0.13], [0.01, 0.3, -0.01, 0.11], [-0.02, 0.22, -0.1, 0.09], [0.02, 0.36, 0.03, 0.065]]);
	const tail = new THREE.Group();
	tail.position.set(0, 0.38, -0.27);
	body.add(tail);
	fluff(S, tail, [[0, 0.03, -0.06, 0.11], [0, 0.14, -0.14, 0.15], [0.01, 0.28, -0.14, 0.13], [0, 0.38, -0.1, 0.07]]);
	S.ink(q.root);
	return {
		root: q.root,
		views: sheet(S, "caninos", 40, options, { span: 1.5, y: 0.45 }),
		pose(view) { q.pose(view, (step) => { tail.rotation.y = step * 0.3; tail.rotation.z = step * 0.12; }); },
	};
}

export function build59(THREE, S, options) {
	const q = quadruped(THREE, S, {
		leg: [0.15, 0.32, 0.16], legColor: ORANGE, paw: CREAM, hips: [0.19, 0.2, -0.28], center: 0.08, stride: 0.1,
		torso: { size: [0.46, 0.38, 0.68], color: ORANGE, y: 0.53, z: -0.05 },
		head: { size: [0.46, 0.38, 0.38], color: ORANGE, y: 0.94, z: 0.32 },
	});
	const { head, torso, body, legs } = q;
	for (const z of [0.02, -0.14, -0.28]) stripe(S, torso, [0.46, 0.38], z);
	// The tufts at the feet, the stripes of the legs
	for (const leg of legs) {
		fluff(S, leg, [[0, 0.11, -0.07, 0.085]]);
		const side = Math.sign(leg.userData.base[0]);
		flat(S, leg, [0.025, 0.04, 0.14], STRIPE, [side * 0.074, 0.24, 0]);
	}
	// The mane : the fluffy cream ruff around the neck and the chest
	fluff(S, body, [
		[0, 0.62, 0.33, 0.19], [-0.2, 0.72, 0.24, 0.16], [0.2, 0.72, 0.24, 0.16], [-0.26, 0.9, 0.16, 0.15], [0.26, 0.9, 0.16, 0.15],
		[-0.2, 1.06, 0.1, 0.14], [0.2, 1.06, 0.1, 0.14], [0, 0.94, 0.04, 0.21], [0, 1.15, 0.12, 0.14], [0, 0.76, 0.1, 0.19, CREAM_DEEP], [-0.12, 0.54, 0.28, 0.1], [0.12, 0.54, 0.28, 0.1],
	]);
	const face = 0.19;
	block(S, head, [0.25, 0.16, 0.18], CREAM, [0, -0.1, face + 0.04]);
	flat(S, head, [0.08, 0.05, 0.03], "#2c2024", [0, -0.055, face + 0.135]);
	flat(S, head, [0.12, 0.018, 0.02], "#8a3c28", [0, -0.14, face + 0.132]);
	irisEyes(THREE, S, head, { y: 0.035, spread: 0.13, face: face + 0.002, size: 0.9, iris: "#3a1c18", white: "#fff8ea", tilt: 0.38 });
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.1, h: 0.25, color: ORANGE, inner: STRIPE, at: [side * 0.18, 0.13, 0.0], rotation: [-0.2, 0, -side * 0.55] });
		flat(S, head, [0.13, 0.035, 0.03], STRIPE, [side * 0.14, 0.125, face], [0, 0, side * 0.45]);
	}
	// The crest on the head
	fluff(S, head, [[0, 0.22, 0.05, 0.12], [0, 0.26, -0.07, 0.11]]);
	const tail = new THREE.Group();
	tail.position.set(0, 0.62, -0.4);
	body.add(tail);
	fluff(S, tail, [[0, 0.03, -0.05, 0.12], [0, 0.15, -0.15, 0.18], [0.01, 0.34, -0.17, 0.19], [0, 0.52, -0.11, 0.13], [0, 0.62, -0.05, 0.07]]);
	S.ink(q.root);
	return {
		root: q.root,
		views: sheet(S, "arcanin", 38, options, { span: 2.15, y: 0.7 }),
		pose(view) { q.pose(view, (step) => { tail.rotation.y = step * 0.28; tail.rotation.z = step * 0.1; }); },
	};
}
