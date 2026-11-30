// Magmar : a red creature of fire, a yellow belly, a crest of flames on its head, a pink duck bill under heavy brows,
// ridges on its back, the flame at the tip of its tail. Its walk : the feet in turn, the arms swinging, the flames
// swaying
import { kit, scene } from "./kit.js";
import { flame } from "./charmander_line.js";

export function build(THREE, S, options = {}) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	body.position.z = 0.07;
	const RED = "#ec3010", DEEP = "#b01808", YELLOW = "#fcc418", ORANGE = "#f88c18", BILL = "#fca4b8";
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * 0.17, 0, 0]);
		k.limb(foot, [-side * 0.03, 0.29, -0.02], [side * 0.02, 0.09, 0], 0.14, YELLOW);
		k.block(foot, [0.17, 0.11, 0.24], RED, [side * 0.025, 0.055, 0.05]);
		for (const t of [-1, 1]) k.spike(foot, [side * 0.025 + t * 0.045, 0.04, 0.15], [side * 0.025 + t * 0.055, 0.025, 0.24], 0.035, "#d8d4d8");
		return foot;
	});
	const torso = k.group(body, [0, 0.46, -0.01]);
	k.block(torso, [0.37, 0.38, 0.3], RED, [0, 0, 0]);
	k.block(torso, [0.39, 0.15, 0.32], YELLOW, [0, -0.12, 0.005], [0, 0, 0], 0.4);
	k.mark(torso, [0.14, 0.12, 0.025], ORANGE, [0, -0.1, 0.168], [0, 0, Math.PI / 4]);
	// The flames of its back
	for (const [y, h] of [[0.13, 0.2], [-0.01, 0.17]]) {
		k.spike(torso, [0, y - 0.02, -0.13], [0, y + 0.08, -0.13 - h], 0.095, YELLOW, 0.8);
		for (const side of [-1, 1]) k.spike(torso, [side * 0.12, y - 0.07, -0.12], [side * 0.19, y - 0.01, -0.25], 0.065, ORANGE, 0.8);
	}
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.21, 0.09, 0.01]);
		k.spike(arm, [side * 0.02, 0.03, -0.02], [side * 0.19, 0.17, -0.07], 0.09, YELLOW, 0.8);
		k.limb(arm, [0, 0, 0], [side * 0.18, -0.1, 0.04], 0.115, RED);
		k.limb(arm, [side * 0.18, -0.1, 0.04], [side * 0.25, -0.16, 0.17], 0.1, RED);
		k.block(arm, [0.12, 0.05, 0.13], YELLOW, [side * 0.17, -0.09, 0.04], [0, 0, side * 1], 0.25);
		k.block(arm, [0.15, 0.12, 0.15], DEEP, [side * 0.26, -0.17, 0.2]);
		return arm;
	});
	const head = k.group(body, [0, 0.84, 0.03]);
	k.block(head, [0.46, 0.4, 0.4], RED, [0, 0, 0], [0, 0, 0], 0.45);
	// The crest : two tall flames, smaller tongues between and behind them
	const crest = [-1, 1].map((side) => {
		const g = k.group(head, [side * 0.14, 0.13, -0.02]);
		k.spike(g, [0, 0, 0], [side * 0.1, 0.37, -0.06], 0.14, YELLOW, 0.65);
		k.spike(g, [side * 0.04, -0.02, -0.07], [side * 0.2, 0.2, -0.16], 0.11, ORANGE, 0.65);
		return g;
	});
	k.spike(head, [0, 0.14, -0.04], [0, 0.3, -0.14], 0.11, DEEP, 0.8);
	k.spike(head, [0, 0.07, -0.16], [0, 0.12, -0.35], 0.12, ORANGE, 0.8);
	k.fierce(head, { y: 0.02, spread: 0.13, face: 0.203, w: 0.11, h: 0.085, pupil: "#40140c", brow: "#701408", slant: 0.5 });
	// The bill
	k.block(head, [0.24, 0.115, 0.19], BILL, [0, -0.095, 0.24], [0, 0, 0], 0.46);
	k.block(head, [0.17, 0.065, 0.14], "#e06c8c", [0, -0.17, 0.21], [0, 0, 0], 0.45);
	for (const side of [-1, 1]) k.mark(head, [0.028, 0.025, 0.02], "#90304c", [side * 0.05, -0.07, 0.338]);
	const tail = k.group(body, [0, 0.33, -0.14]);
	k.limb(tail, [0, 0, 0], [0.05, -0.1, -0.15], 0.13, RED);
	k.limb(tail, [0.05, -0.1, -0.15], [0.17, -0.07, -0.29], 0.11, RED);
	k.limb(tail, [0.17, -0.07, -0.29], [0.25, 0.09, -0.32], 0.09, ORANGE);
	const fire = flame(THREE, S, 0.95);
	fire.position.set(0.25, 0.1, -0.32);
	tail.add(fire);
	return scene(S, root, "magmar", 40, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = s * 0.1;
			foot.position.y = Math.max(0, s) * 0.045;
		});
		arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.45; });
		crest.forEach((g) => { g.rotation.z = step * 0.18; });
		body.position.y = step === 0 ? 0 : 0.035;
		head.rotation.z = -step * 0.05;
		tail.rotation.y = step * 0.3;
		fire.rotation.z = step * 0.25;
	}, { y: 0.6, span: 1.9 });
}
