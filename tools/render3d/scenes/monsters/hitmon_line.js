// Kicklee and Tygnon (scenes/monsters/106.js, 107.js) : the two masters. Kicklee : a brown egg that is its head and its
// body, fierce eyes, long ringed legs that stretch, big clawed feet. Tygnon : a tan head with its ridged crest, a violet
// tunic, big red boxing gloves. Their walk : long strides (it kicks) ; the gloves jabbing in turn
import { kit, scene } from "./kit.js";

const BROWN = "#b07c44", BROWN_DEEP = "#80542c", BAND = "#e0b878", CLAW = "#f4ecd8", DARK = "#3c241c";

export function hitmonlee(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const legs = [-1, 1].map((side) => {
		const leg = k.group(body, [side * 0.16, 0.5, 0]);
		// The rings of its spring legs
		for (let i = 0; i < 5; i++) {
			const t = i / 4;
			k.block(leg, [i % 2 ? 0.105 : 0.13, 0.095, i % 2 ? 0.105 : 0.13], i % 2 ? BAND : BROWN_DEEP, [side * t * 0.07, -0.04 - i * 0.082, 0], [0, 0, side * 0.2], 0.4);
		}
		const foot = k.group(leg, [side * 0.075, -0.44, 0.02]);
		k.block(foot, [0.22, 0.12, 0.24], BROWN, [0, 0, 0.03]);
		for (const t of [-1, 0, 1]) k.spike(foot, [t * 0.072, -0.015, 0.12], [t * 0.095, -0.045, 0.25], 0.045, CLAW);
		return leg;
	});
	const torso = k.group(body, [0, 0.76, 0]);
	k.ball(torso, [0.34, 0.4, 0.29], BROWN, [0, 0, 0]);
	k.ball(torso, [0.29, 0.22, 0.27], BROWN_DEEP, [0, -0.2, 0.025]);
	k.fierce(torso, { y: 0.07, spread: 0.13, face: 0.3, w: 0.12, h: 0.095, pupil: DARK, brow: DARK, slant: 0.5 });
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.29, 0.0, 0]);
		k.limb(arm, [0, 0.03, 0], [side * 0.15, -0.12, 0.02], 0.095, BROWN);
		k.limb(arm, [side * 0.15, -0.12, 0.02], [side * 0.17, -0.32, 0.08], 0.085, BROWN_DEEP);
		k.block(arm, [0.13, 0.12, 0.13], BROWN, [side * 0.17, -0.34, 0.09]);
		for (const t of [-1, 0, 1]) k.spike(arm, [side * 0.17 + t * 0.045, -0.38, 0.12], [side * 0.17 + t * 0.065, -0.47, 0.14], 0.028, BAND);
		return arm;
	});
	return scene(S, root, "hitmonlee", 39, options, (step) => {
		legs.forEach((leg, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			leg.rotation.x = -s * 0.42;
			leg.position.y = 0.5 + (s > 0 ? 0.04 : 0);
		});
		arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.45; });
		body.position.y = step === 0 ? 0 : 0.01;
		torso.rotation.z = -step * 0.09;
	}, { y: 0.6, span: 1.8 });
}

export function hitmonchan(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const TAN = "#d8a868", TAN_DEEP = "#a87840", TUNIC = "#8c68e0", TUNIC_DEEP = "#6044ac", GLOVE = "#ec3830";
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * 0.13, 0, 0]);
		k.limb(foot, [-side * 0.02, 0.27, -0.01], [side * 0.02, 0.1, 0], 0.11, TAN_DEEP);
		k.block(foot, [0.16, 0.13, 0.23], TUNIC_DEEP, [side * 0.025, 0.065, 0.05]);
		return foot;
	});
	const torso = k.group(body, [0, 0.43, 0]);
	// The tunic : the chest, the skirt and its band
	k.block(torso, [0.34, 0.3, 0.27], TUNIC_DEEP, [0, 0.03, 0]);
	k.block(torso, [0.47, 0.15, 0.37], TUNIC, [0, -0.13, 0], [0, 0, 0], 0.3);
	k.mark(torso, [0.38, 0.04, 0.03], TUNIC_DEEP, [0, -0.14, 0.176]);
	for (const side of [-1, 1]) k.block(torso, [0.2, 0.17, 0.25], TAN, [side * 0.21, 0.15, 0]);
	const head = k.group(body, [0, 0.82, 0.02]);
	k.block(head, [0.46, 0.43, 0.42], TAN, [0, 0, 0], [0, 0, 0], 0.46);
	// The crest : ridges standing from the brow to the back
	for (const x of [-0.15, -0.05, 0.05, 0.15]) {
		const tall = Math.abs(x) < 0.1 ? 0.07 : 0;
		k.spike(head, [x, 0.14, 0.07], [x * 1.1, 0.34 + tall, 0.02], 0.075, TAN, 0.9);
		k.spike(head, [x, 0.13, -0.1], [x * 1.1, 0.27 + tall, -0.19], 0.075, TAN_DEEP, 0.9);
		k.mark(head, [0.026, 0.11, 0.02], TAN_DEEP, [x * 0.72, 0.14, 0.214]);
	}
	k.fierce(head, { y: -0.04, spread: 0.12, face: 0.213, w: 0.11, h: 0.095, pupil: DARK, brow: DARK, slant: 0.4 });
	k.mark(head, [0.13, 0.025, 0.02], DARK, [0, -0.15, 0.213]);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.24, 0.13, 0.01]);
		k.limb(arm, [0, 0, 0], [side * 0.1, -0.14, 0.07], 0.1, TAN);
		k.block(arm, [0.14, 0.09, 0.14], "#f4f0e8", [side * 0.11, -0.17, 0.12], [0.5, 0, 0], 0.35);
		k.block(arm, [0.23, 0.22, 0.25], GLOVE, [side * 0.12, -0.2, 0.22], [0, 0, 0], 0.46);
		k.block(arm, [0.09, 0.1, 0.12], GLOVE, [side * 0.01, -0.18, 0.25]);
		return arm;
	});
	return scene(S, root, "hitmonchan", 39, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = s * 0.1;
			foot.position.y = Math.max(0, s) * 0.045;
		});
		// The jabs : one fist out and up, the other drawn back
		arms.forEach((arm, i) => {
			const s = (i === 0 ? -1 : 1) * step;
			arm.position.z = 0.01 + (s > 0 ? 0.2 : s * 0.07);
			arm.position.y = 0.13 + (s > 0 ? 0.08 : 0);
		});
		body.position.y = step === 0 ? 0 : 0.035;
		torso.rotation.y = step * 0.16;
		head.rotation.z = -step * 0.05;
	}, { y: 0.55, span: 1.7 });
}
