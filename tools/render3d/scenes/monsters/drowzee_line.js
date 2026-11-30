// Soporifik and Hypnomade (scenes/monsters/96.js, 97.js) : the sleepers. A plump yellow tapir, brown from the waist
// down, its short trunk, its heavy lids. Then a tall one : long ears, a hooked nose, a white fur collar, the pendulum
// swinging from its hand. Their walk : a waddle, the feet in turn
import { kit, scene } from "./kit.js";

const YELLOW = "#f2c838", DEEP = "#d0a024", BROWN = "#6c5448", INNER = "#745090", DARK = "#40301c", WHITE = "#f8f8fc";

function feetOf(k, body, x, color, legs) {
	return [-1, 1].map((side) => {
		const foot = k.group(body, [side * x, 0, 0]);
		if (legs) k.limb(foot, [-side * 0.02, legs + 0.06, -0.01], [side * 0.02, 0.07, 0.01], 0.13, color);
		k.block(foot, [0.17, 0.11, 0.24], color, [side * 0.02, 0.055, 0.06]);
		return foot;
	});
}

// Heavy lids over small eyes
function lids(k, head, y, spread, face, slant, lid) {
	for (const side of [-1, 1]) {
		k.mark(head, [0.12, 0.075, 0.025], WHITE, [side * spread, y, face]);
		k.mark(head, [0.055, 0.06, 0.02], "#26222a", [side * (spread - 0.02), y - 0.006, face + 0.014]);
		k.mark(head, [0.15, 0.045, 0.02], lid, [side * spread, y + 0.04, face + 0.022], [0, 0, side * slant]);
	}
}

export function drowzee(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const feet = feetOf(k, body, 0.18, DEEP);
	const torso = k.group(body, [0, 0.3, -0.02]);
	// The brown below, jagged at the waist, the yellow above
	k.block(torso, [0.58, 0.3, 0.46], BROWN, [0, -0.06, 0], [0, 0, 0], 0.45);
	k.block(torso, [0.5, 0.24, 0.41], YELLOW, [0, 0.13, 0], [0, 0, 0], 0.4);
	for (const x of [-0.19, -0.065, 0.065, 0.19]) for (const z of [-1, 1]) k.spike(torso, [x, 0.07, z * 0.205], [x, -0.03, z * 0.24], 0.075, YELLOW, 0.35);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.27, 0.1, 0.07]);
		k.limb(arm, [0, 0, 0], [side * 0.07, -0.08, 0.14], 0.11, YELLOW);
		k.block(arm, [0.13, 0.12, 0.13], DEEP, [side * 0.075, -0.09, 0.18]);
		return arm;
	});
	const head = k.group(body, [0, 0.69, 0.03]);
	k.block(head, [0.6, 0.46, 0.46], YELLOW, [0, 0, 0], [0, 0, 0], 0.46);
	for (const side of [-1, 1]) {
		k.spike(head, [side * 0.2, 0.15, -0.02], [side * 0.33, 0.37, -0.03], 0.12, YELLOW, 0.65);
		k.spike(head, [side * 0.22, 0.18, 0.045], [side * 0.3, 0.32, 0.035], 0.058, INNER, 0.4);
	}
	lids(k, head, 0.02, 0.18, 0.232, -0.12, DEEP);
	// The trunk : out then down, its folds
	k.limb(head, [0, -0.03, 0.2], [0, -0.12, 0.34], 0.17, YELLOW);
	const trunk = k.group(head, [0, -0.12, 0.34]);
	k.limb(trunk, [0, 0, 0], [0, -0.16, 0.05], 0.14, YELLOW);
	k.mark(trunk, [0.15, 0.022, 0.02], DEEP, [0, -0.04, 0.083]);
	k.mark(trunk, [0.14, 0.022, 0.02], DEEP, [0, -0.1, 0.1]);
	return scene(S, root, "drowzee", 38, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = s * 0.09;
			foot.position.y = Math.max(0, s) * 0.04;
		});
		arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.35; });
		body.position.y = step === 0 ? 0 : 0.03;
		torso.rotation.z = -step * 0.07;
		head.rotation.z = step * 0.09;
		trunk.rotation.x = step === 0 ? 0 : -0.25;
		trunk.rotation.z = step * 0.25;
	}, { y: 0.5, span: 1.5 });
}

export function hypno(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const feet = feetOf(k, body, 0.15, YELLOW, 0.2);
	const torso = k.group(body, [0, 0.45, -0.01]);
	k.block(torso, [0.38, 0.38, 0.3], YELLOW, [0, 0, 0]);
	// The collar : tufts of white fur all around
	const collar = k.group(torso, [0, 0.16, 0]);
	k.block(collar, [0.5, 0.11, 0.4], WHITE, [0, 0, 0], [0, 0, 0], 0.5);
	for (let a = 0; a < 360; a += 36) {
		const x = Math.sin(a * Math.PI / 180), z = Math.cos(a * Math.PI / 180);
		k.spike(collar, [x * 0.21, 0.01, z * 0.17], [x * 0.34, z > 0.5 ? -0.15 : -0.07, z * 0.28], 0.1, WHITE, 0.7);
	}
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.2, 0.05, 0.01]);
		k.limb(arm, [0, 0, 0], [side * 0.2, -0.1, 0.1], 0.1, YELLOW);
		k.block(arm, [0.13, 0.12, 0.13], DEEP, [side * 0.23, -0.11, 0.13]);
		return arm;
	});
	// The pendulum : its string, the coin
	const pendulum = k.group(arms[1], [0.25, -0.13, 0.19]);
	k.block(pendulum, [0.028, 0.2, 0.028], "#3c3c48", [0, -0.1, 0]);
	k.ball(pendulum, [0.085, 0.085, 0.04], "#c4ccdc", [0, -0.23, 0]);
	k.mark(pendulum, [0.035, 0.035, 0.02], "#54586c", [0, -0.23, 0.045]);
	const head = k.group(body, [0, 0.9, 0.04]);
	k.block(head, [0.52, 0.4, 0.42], YELLOW, [0, 0, 0], [0, 0, 0], 0.42);
	for (const side of [-1, 1]) {
		k.spike(head, [side * 0.17, 0.13, -0.02], [side * 0.31, 0.46, -0.05], 0.13, YELLOW, 0.65);
		k.spike(head, [side * 0.19, 0.18, 0.05], [side * 0.28, 0.39, 0.02], 0.062, INNER, 0.4);
	}
	lids(k, head, 0.0, 0.15, 0.213, 0.4, DARK);
	// The nose : long, hooked
	k.block(head, [0.18, 0.14, 0.2], YELLOW, [0, -0.09, 0.23]);
	k.spike(head, [0, -0.08, 0.28], [0, -0.21, 0.47], 0.105, YELLOW, 0.8);
	k.mark(head, [0.16, 0.022, 0.02], DARK, [0, -0.17, 0.214]);
	return scene(S, root, "hypno", 39, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = s * 0.1;
			foot.position.y = Math.max(0, s) * 0.045;
		});
		arms[0].rotation.x = step * 0.4;
		arms[1].rotation.x = -step * 0.2;
		pendulum.rotation.z = step * 0.75;
		body.position.y = step === 0 ? 0 : 0.035;
		head.rotation.z = -step * 0.07;
	}, { y: 0.65, span: 1.8 });
}
