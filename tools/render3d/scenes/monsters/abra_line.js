// Abra, Kadabra and Alakazam (scenes/monsters/63.js, 64.js, 65.js) : yellow fox seers in brown armour. Abra sits dozing,
// its eyes shut, its thick tail behind ; it bobs as it hovers. Kadabra : long ears, a red star on its brow, whiskers, a
// spoon, three red waves on its belly. Alakazam : very long ears, a long muzzle, a drooping moustache, a spoon in each
// hand. The walk of the two : the feet in turn, the spoons waving
import { kit, scene } from "./kit.js";

const YELLOW = "#f8d450", DEEP = "#e0ae30", BROWN = "#8c6440", BROWN_DEEP = "#664830", SILVER = "#e4e8f0", DARK = "#43301c", RED = "#d83850";

// A pointed ear : the yellow, its inner side darker
function ear(k, head, side, from, to, r) {
	k.spike(head, [side * from[0], from[1], from[2]], [side * to[0], to[1], to[2]], r, YELLOW, 0.6);
	const mid = from.map((v, i) => v + (to[i] - v) * 0.35);
	k.spike(head, [side * mid[0], mid[1], mid[2] + r * 0.36], [side * (mid[0] + (to[0] - mid[0]) * 0.7), mid[1] + (to[1] - mid[1]) * 0.7, to[2] + r * 0.2], r * 0.42, DEEP, 0.4);
}

// A spoon standing in a hand : its handle, its bowl
function spoon(k, parent, [x, y, z], lean) {
	const g = k.group(parent, [x, y, z]);
	g.rotation.z = lean;
	k.block(g, [0.045, 0.24, 0.045], SILVER, [0, 0.07, 0]);
	k.ball(g, [0.085, 0.105, 0.045], SILVER, [0, 0.27, 0]);
	return g;
}

export function abra(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	body.position.z = 0.05;
	// The legs folded : the thighs flat and out to the sides, the feet ahead
	const feet = [-1, 1].map((side) => {
		const leg = k.group(body, [side * 0.2, 0, 0]);
		k.block(leg, [0.3, 0.14, 0.2], YELLOW, [side * 0.09, 0.09, 0.02], [0, -side * 0.35, 0]);
		k.block(leg, [0.17, 0.11, 0.23], DEEP, [side * 0.19, 0.055, 0.17], [0, side * 0.45, 0]);
		for (const t of [-1, 1]) k.mark(leg, [0.032, 0.036, 0.03], "#fff4c0", [side * 0.24 + t * 0.036, 0.05, 0.28 - side * t * 0.018]);
		return leg;
	});
	const torso = k.group(body, [0, 0.27, -0.03]);
	k.block(torso, [0.34, 0.32, 0.28], YELLOW, [0, 0, 0]);
	k.block(torso, [0.28, 0.2, 0.1], BROWN, [0, 0.03, 0.12]);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.2, 0.08, 0]);
		k.block(arm, [0.17, 0.15, 0.2], BROWN, [side * 0.02, 0, 0]);
		k.limb(arm, [side * 0.05, -0.02, 0.02], [side * 0.03, -0.16, 0.17], 0.085, YELLOW);
		k.block(arm, [0.11, 0.09, 0.11], DEEP, [side * 0.02, -0.18, 0.2]);
		return arm;
	});
	const head = k.group(body, [0, 0.62, 0.02]);
	k.block(head, [0.56, 0.42, 0.46], YELLOW, [0, 0, 0], [0, 0, 0], 0.4);
	k.block(head, [0.26, 0.17, 0.14], YELLOW, [0, -0.12, 0.23]);
	for (const side of [-1, 1]) {
		ear(k, head, side, [0.18, 0.13, 0], [0.34, 0.39, -0.02], 0.14);
		k.spike(head, [side * 0.22, -0.08, 0.05], [side * 0.37, -0.15, 0.03], 0.08, YELLOW, 0.7);
		// The eyes shut : slanted lines
		k.mark(head, [0.14, 0.035, 0.02], DARK, [side * 0.14, 0.0, 0.234], [0, 0, side * 0.35]);
	}
	k.mark(head, [0.07, 0.022, 0.02], DARK, [0, -0.15, 0.303]);
	const tail = k.group(body, [0, 0.11, -0.15]);
	k.limb(tail, [0, 0, 0], [0.04, -0.03, -0.18], 0.15, YELLOW);
	k.limb(tail, [0.04, -0.03, -0.18], [0.13, 0.04, -0.34], 0.17, BROWN);
	k.limb(tail, [0.13, 0.04, -0.34], [0.2, 0.2, -0.38], 0.14, YELLOW);
	return scene(S, root, "abra", 38, options, (step) => {
		// It hovers, nodding in its sleep
		body.position.y = step === 0 ? 0 : 0.05;
		head.rotation.z = step * 0.12;
		head.rotation.x = step === 0 ? 0.06 : 0;
		feet.forEach((leg, i) => { leg.position.y = (i === 0 ? 1 : -1) * step > 0 ? 0.045 : 0; });
		arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.22; });
		tail.rotation.y = step * 0.3;
	}, { y: 0.48, span: 1.5 });
}

// The two that stand
function standing(THREE, S, options, o) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const alakazam = o.alakazam;
	const hip = alakazam ? 0.34 : 0.27;
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * 0.15, 0, 0]);
		k.limb(foot, [-side * 0.04, hip, -0.03], [side * 0.05, hip * 0.62, 0.08], 0.13, YELLOW);
		k.limb(foot, [side * 0.05, hip * 0.62, 0.08], [side * 0.04, 0.08, 0], 0.085, alakazam ? BROWN_DEEP : YELLOW);
		k.block(foot, [0.15, 0.13, 0.15], BROWN, [side * 0.05, hip * 0.62, 0.1]);
		k.block(foot, [0.15, 0.09, 0.23], DEEP, [side * 0.045, 0.045, 0.06]);
		for (const t of [-1, 1]) k.mark(foot, [0.035, 0.04, 0.03], SILVER, [side * 0.045 + t * 0.035, 0.035, 0.176]);
		return foot;
	});
	const torso = k.group(body, [0, hip + 0.14, -0.02]);
	k.block(torso, [0.26, 0.3, 0.22], YELLOW, [0, 0, 0]);
	k.block(torso, [0.32, 0.17, 0.27], BROWN, [0, 0.08, 0]);
	k.block(torso, [0.24, 0.1, 0.23], BROWN_DEEP, [0, -0.13, 0]);
	if (!alakazam) for (const y of [0.035, -0.025, -0.085]) k.mark(torso, [0.17, 0.028, 0.02], RED, [0, y - 0.02, 0.137]);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.2, 0.09, 0]);
		k.block(arm, [0.2, 0.17, 0.22], BROWN, [side * 0.03, 0.01, 0], [0, 0, -side * 0.25]);
		k.limb(arm, [side * 0.07, -0.03, 0], [side * 0.18, -0.15, 0.04], 0.075, YELLOW);
		k.limb(arm, [side * 0.18, -0.15, 0.04], [side * 0.2, -0.09, 0.2], 0.075, alakazam ? BROWN : YELLOW);
		k.block(arm, [0.11, 0.1, 0.11], DEEP, [side * 0.2, -0.08, 0.22]);
		if (alakazam || side === -1) spoon(k, arm, [side * 0.21, -0.07, 0.24], -side * 0.3);
		return arm;
	});
	const head = k.group(body, [0, torso.position.y + 0.38, 0.04]);
	k.block(head, [0.52, 0.36, 0.42], YELLOW, [0, 0, 0], [0, 0, 0], 0.4);
	// The muzzle : a long point, and the jaw
	const long = alakazam ? 0.2 : 0.12;
	k.block(head, [0.22, 0.15, long + 0.1], YELLOW, [0, -0.1, 0.18 + long / 2]);
	k.spike(head, [0, -0.1, 0.22 + long], [0, -0.14, 0.34 + long], 0.1, YELLOW, 0.6);
	for (const side of [-1, 1]) {
		if (alakazam) ear(k, head, side, [0.16, 0.1, -0.02], [0.47, 0.5, -0.1], 0.14);
		else ear(k, head, side, [0.17, 0.11, 0], [0.3, 0.45, -0.03], 0.14);
		k.spike(head, [side * 0.2, -0.08, 0.04], [side * (alakazam ? 0.42 : 0.37), -0.12, 0.0], 0.09, DEEP, 0.7);
	}
	return { k, root, body, torso, head, feet, arms, long };
}

function face(k, head, y) {
	k.fierce(head, { y, spread: 0.15, face: 0.213, w: 0.12, h: 0.085, pupil: DARK, brow: DARK, slant: 0.45 });
}

export function kadabra(THREE, S, options) {
	const { k, root, body, torso, head, feet, arms, long } = standing(THREE, S, options, { alakazam: false });
	face(k, head, 0.0);
	// The red star of its brow
	k.mark(head, [0.075, 0.075, 0.02], RED, [0, 0.11, 0.214], [0, 0, Math.PI / 4]);
	for (const side of [-1, 0, 1]) k.mark(head, [0.032, 0.09, 0.02], RED, [side * 0.07, 0.1 - Math.abs(side) * 0.02, 0.213], [0, 0, -side * 0.7]);
	// The whiskers
	for (const side of [-1, 1]) k.limb(head, [side * 0.07, -0.1, 0.2 + long], [side * 0.36, -0.2, 0.26], 0.038, "#fff0a8");
	const tail = k.group(torso, [0, -0.13, -0.1]);
	k.limb(tail, [0, 0, 0], [0.05, -0.08, -0.17], 0.13, DEEP);
	k.limb(tail, [0.05, -0.08, -0.17], [0.14, 0.03, -0.31], 0.2, BROWN);
	k.limb(tail, [0.14, 0.03, -0.31], [0.21, 0.25, -0.34], 0.23, YELLOW);
	k.spike(tail, [0.21, 0.27, -0.34], [0.25, 0.47, -0.3], 0.13, YELLOW);
	return scene(S, root, "kadabra", 39, options, walk({ body, head, feet, arms, tail }), { y: 0.55, span: 1.6 });
}

export function alakazam(THREE, S, options) {
	const { k, root, body, head, feet, arms, long } = standing(THREE, S, options, { alakazam: true });
	face(k, head, 0.01);
	// The moustache : long, drooping from the muzzle
	for (const side of [-1, 1]) {
		k.limb(head, [side * 0.07, -0.11, 0.2 + long], [side * 0.27, -0.2, 0.31], 0.065, "#fbe27a");
		k.spike(head, [side * 0.27, -0.2, 0.31], [side * 0.36, -0.46, 0.24], 0.055, "#fbe27a");
	}
	return scene(S, root, "alakazam", 39, options, walk({ body, head, feet, arms }), { y: 0.65, span: 1.8 });
}

function walk({ body, head, feet, arms, tail }) {
	return (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = s * 0.09;
			foot.position.y = Math.max(0, s) * 0.045;
		});
		arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.35; });
		body.position.y = step === 0 ? 0 : 0.04;
		head.rotation.z = -step * 0.06;
		if (tail) tail.rotation.y = step * 0.25;
	};
}
