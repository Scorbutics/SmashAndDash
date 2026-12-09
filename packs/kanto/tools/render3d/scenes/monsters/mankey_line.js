// Férosinge and Colossinge (scenes/monsters/56.js, 57.js) : a furry ball with a face, a pink snout, fierce eyes. The
// first one : long thin arms raised with brown fists, a curled tail. The second : bigger, bristling, big brown fists and
// feet in grey shackles, the vein of its anger on its brow. Their walk : a furious hop, the fists shaking
import { kit, scene } from "./kit.js";

const FUR = "#f2e0a4", FUR_DEEP = "#d9b878", BROWN = "#a8702c", NOSE = "#f07896", NOSE_DEEP = "#8c2c44", DARK = "#4a3428";

function snout(k, face, y, s) {
	k.block(face.parent, [0.22 * s, 0.15 * s, 0.1], NOSE, [0, y, face.z], [0, 0, 0], 0.48);
	for (const side of [-1, 1]) k.mark(face.parent, [0.04 * s, 0.065 * s, 0.02], NOSE_DEEP, [side * 0.048 * s, y, face.z + 0.052]);
}

export function mankey(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * 0.16, 0, 0.02]);
		k.limb(foot, [0, 0.2, 0], [side * 0.01, 0.07, 0.02], 0.08, FUR_DEEP);
		k.block(foot, [0.16, 0.1, 0.2], BROWN, [0, 0.05, 0.05]);
		return foot;
	});
	const torso = k.group(body, [0, 0.47, 0]);
	k.block(torso, [0.64, 0.6, 0.56], FUR, [0, 0, 0], [0, 0, 0], 0.47);
	// Tufts : on the top and at the cheeks
	k.spike(torso, [0, 0.24, 0.06], [0.03, 0.43, 0.05], 0.09, FUR);
	for (const side of [-1, 1]) {
		k.spike(torso, [side * 0.25, -0.12, 0.05], [side * 0.43, -0.2, 0.04], 0.09, FUR_DEEP, 0.7);
		// The ears
		k.spike(torso, [side * 0.19, 0.2, 0], [side * 0.35, 0.43, 0], 0.13, FUR, 0.6);
		k.spike(torso, [side * 0.29, 0.34, 0.012], [side * 0.37, 0.46, 0.012], 0.058, BROWN, 0.75);
	}
	k.fierce(torso, { y: 0.03, spread: 0.15, face: 0.283, w: 0.12, h: 0.11, pupil: "#c0203c", brow: DARK, slant: 0.45 });
	snout(k, { parent: torso, z: 0.3 }, -0.11, 1);
	k.mark(torso, [0.1, 0.03, 0.02], NOSE_DEEP, [0, -0.22, 0.275]);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.28, -0.06, 0.02]);
		k.limb(arm, [0, 0, 0], [side * 0.17, 0.01, 0.04], 0.07, FUR_DEEP);
		k.limb(arm, [side * 0.17, 0.01, 0.04], [side * 0.23, 0.13, 0.07], 0.07, FUR_DEEP);
		k.block(arm, [0.16, 0.16, 0.16], BROWN, [side * 0.245, 0.18, 0.08]);
		return arm;
	});
	// The tail : curling up behind, brown rings
	const tail = k.group(torso, [0, -0.15, -0.26]);
	const points = [[0, 0, 0], [0.04, -0.07, -0.14], [0.12, 0, -0.25], [0.19, 0.16, -0.27], [0.19, 0.31, -0.2]];
	for (let i = 0; i + 1 < points.length; i++) k.limb(tail, points[i], points[i + 1], 0.08, i % 2 ? BROWN : FUR_DEEP);
	k.block(tail, [0.12, 0.12, 0.12], BROWN, points[4]);
	return scene(S, root, "mankey", 38, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = 0.02 + s * 0.09;
			foot.position.y = Math.max(0, s) * 0.04;
		});
		arms.forEach((arm, i) => { arm.rotation.z = (i === 0 ? 1 : -1) * step * 0.32 * (i === 0 ? -1 : -1); });
		arms[0].rotation.z = step * 0.35;
		arms[1].rotation.z = step * 0.35;
		body.position.y = step === 0 ? 0 : 0.06;
		torso.rotation.z = -step * 0.08;
		tail.rotation.y = step * 0.35;
	}, { y: 0.48, span: 1.5 });
}

export function primeape(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const SHACKLE = "#8a8c94";
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * 0.21, 0, 0.06]);
		k.limb(foot, [0, 0.24, -0.04], [0, 0.12, 0], 0.13, FUR_DEEP);
		k.block(foot, [0.2, 0.07, 0.2], SHACKLE, [0, 0.135, 0.01], [0, 0, 0], 0.4);
		k.block(foot, [0.21, 0.11, 0.28], BROWN, [0, 0.055, 0.06]);
		return foot;
	});
	const torso = k.group(body, [0, 0.6, 0]);
	k.block(torso, [0.84, 0.78, 0.7], FUR, [0, 0, 0], [0, 0, 0], 0.48);
	// The bristles : all around
	for (let a = 15; a < 360; a += 30) {
		const c = Math.cos(a * Math.PI / 180), s = Math.sin(a * Math.PI / 180);
		if (a > 45 && a < 135) continue;
		k.spike(torso, [c * 0.31, s * 0.28, -0.05], [c * 0.5, s * 0.46, -0.07], 0.12, s < 0 ? FUR_DEEP : FUR, 0.75);
	}
	for (const [x, y, z] of [[-0.15, 0.1, -0.3], [0.16, 0.02, -0.3], [0, -0.17, -0.3], [0, 0.27, -0.22]]) k.spike(torso, [x, y, z], [x * 1.4, y * 1.2, z - 0.17], 0.12, FUR);
	k.spike(torso, [0, 0.33, 0.05], [0.02, 0.5, 0.04], 0.12, FUR);
	for (const side of [-1, 1]) {
		k.spike(torso, [side * 0.24, 0.28, 0.05], [side * 0.39, 0.53, 0.05], 0.14, FUR, 0.6);
		k.spike(torso, [side * 0.27, 0.32, 0.1], [side * 0.36, 0.48, 0.1], 0.065, "#c0708a", 0.45);
	}
	k.fierce(torso, { y: -0.04, spread: 0.17, face: 0.353, w: 0.14, h: 0.1, pupil: "#a81830", brow: DARK, slant: 0.5 });
	snout(k, { parent: torso, z: 0.37 }, -0.18, 1.05);
	// The vein of its anger
	for (const [x, y, w, h] of [[0.15, 0.24, 0.16, 0.032], [0.15, 0.17, 0.16, 0.032], [0.115, 0.205, 0.032, 0.17], [0.185, 0.205, 0.032, 0.17]]) k.mark(torso, [w, h, 0.02], "#b0524c", [x, y, 0.352]);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.39, -0.08, 0.06]);
		k.limb(arm, [0, 0, 0], [side * 0.1, -0.08, 0.08], 0.13, FUR_DEEP);
		k.block(arm, [0.22, 0.08, 0.22], SHACKLE, [side * 0.11, -0.09, 0.09], [0.5, 0, side * 0.7]);
		k.block(arm, [0.24, 0.24, 0.26], BROWN, [side * 0.16, -0.18, 0.15], [0, 0, 0], 0.45);
		return arm;
	});
	return scene(S, root, "primeape", 43, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = 0.06 + s * 0.1;
			foot.position.y = Math.max(0, s) * 0.05;
		});
		arms.forEach((arm, i) => {
			const s = (i === 0 ? -1 : 1) * step;
			arm.position.y = -0.08 + s * 0.07;
			arm.position.z = 0.06 + s * 0.08;
		});
		body.position.y = step === 0 ? 0 : 0.06;
		torso.rotation.z = -step * 0.07;
	}, { y: 0.56, span: 1.7 });
}
