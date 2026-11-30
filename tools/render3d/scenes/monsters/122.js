// M. Mime : a pink face with red cheeks, two tufts of dark blue hair spread to the sides, a white round body with its
// red button, red joints, big white gloves with red finger tips, curled dark blue shoes. Its walk : a mime's prance, its
// hands pressing against its invisible wall in turn
import { kit, scene } from "./kit.js";

export function build(THREE, S, options = {}) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const PINK = "#fcaccc", RED = "#e43c60", WHITE = "#e8e8fc", BLUE = "#23488c", BLUE_DEEP = "#182c60";
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * 0.18, 0, 0]);
		k.limb(foot, [-side * 0.08, 0.33, -0.01], [0, 0.1, 0], 0.085, PINK);
		k.ball(foot, [0.08, 0.075, 0.08], RED, [-side * 0.05, 0.24, 0]);
		k.block(foot, [0.17, 0.11, 0.24], BLUE, [side * 0.025, 0.055, 0.06]);
		k.spike(foot, [side * 0.03, 0.07, 0.15], [side * 0.07, 0.19, 0.26], 0.065, BLUE);
		return foot;
	});
	const torso = k.group(body, [0, 0.46, 0]);
	k.ball(torso, [0.23, 0.2, 0.2], WHITE, [0, -0.02, 0]);
	k.ball(torso, [0.08, 0.08, 0.04], RED, [0, -0.03, 0.2]);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.19, 0.08, 0]);
		k.ball(arm, [0.095, 0.095, 0.095], RED, [side * 0.03, 0, 0]);
		k.limb(arm, [side * 0.05, 0, 0], [side * 0.22, -0.07, 0.07], 0.065, PINK);
		const hand = k.group(arm, [side * 0.27, -0.04, 0.12]);
		k.block(hand, [0.17, 0.15, 0.1], WHITE, [0, 0, 0]);
		for (const [x, y] of [[-0.062, 0.1], [0, 0.12], [0.062, 0.1]]) {
			k.block(hand, [0.055, 0.1, 0.07], WHITE, [x, y, 0]);
			k.block(hand, [0.058, 0.055, 0.075], RED, [x, y + 0.055, 0]);
		}
		k.block(hand, [0.08, 0.055, 0.07], RED, [-side * 0.11, 0, 0], [0, 0, side * 0.5]);
		return arm;
	});
	const head = k.group(body, [0, 0.83, 0.02]);
	k.block(head, [0.48, 0.42, 0.42], PINK, [0, 0, 0], [0, 0, 0], 0.46);
	k.block(head, [0.26, 0.12, 0.28], PINK, [0, 0.21, -0.01], [0, 0, 0], 0.48);
	// The hair : on each side a tuft in three points, out and up
	for (const side of [-1, 1]) {
		k.ball(head, [0.13, 0.11, 0.13], BLUE_DEEP, [side * 0.26, 0.13, -0.04]);
		k.spike(head, [side * 0.25, 0.14, -0.04], [side * 0.52, 0.31, -0.06], 0.12, BLUE, 0.75);
		k.spike(head, [side * 0.28, 0.12, -0.04], [side * 0.55, 0.12, -0.06], 0.1, BLUE_DEEP, 0.75);
		k.spike(head, [side * 0.22, 0.16, -0.08], [side * 0.34, 0.37, -0.12], 0.09, BLUE, 0.75);
		k.mark(head, [0.11, 0.1, 0.03], RED, [side * 0.165, -0.09, 0.206]);
		k.mark(head, [0.025, 0.09, 0.02], "#fbf8ef", [side * 0.1, 0.01, 0.209]);
	}
	S.eyes(THREE, head, { y: 0.01, spread: 0.1, face: 0.216, size: 0.9, blush: null });
	k.mark(head, [0.13, 0.025, 0.02], "#8c2c44", [0, -0.13, 0.213]);
	for (const side of [-1, 1]) k.mark(head, [0.05, 0.022, 0.02], "#8c2c44", [side * 0.075, -0.115, 0.213], [0, 0, side * 0.6]);
	return scene(S, root, "mrmime", 38, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = s * 0.1;
			foot.position.y = Math.max(0, s) * 0.06;
		});
		arms.forEach((arm, i) => {
			const s = (i === 0 ? -1 : 1) * step;
			arm.position.z = s * 0.1;
			arm.rotation.z = (i === 0 ? -1 : 1) * s * 0.4;
		});
		body.position.y = step === 0 ? 0 : 0.035;
		head.rotation.z = -step * 0.09;
	}, { y: 0.55, span: 1.7 });
}
