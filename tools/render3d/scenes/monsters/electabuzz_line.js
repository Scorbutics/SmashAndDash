// Élektek : a yellow brute striped with black, a broad head bristling, two antennae tipped with balls, the black bolt on
// its brow, fangs, long arms, a thin striped tail. Its walk : the feet in turn, the arms swinging wide, the tail lashing
import { kit, scene } from "./kit.js";

export function electabuzz(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	body.position.z = 0.06;
	const YELLOW = "#fcd414", DEEP = "#dca010", BLACK = "#34343c", WHITE = "#fbf8ef";
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * 0.18, 0, 0]);
		k.limb(foot, [-side * 0.04, 0.28, -0.02], [side * 0.02, 0.09, 0], 0.15, YELLOW);
		k.block(foot, [0.17, 0.055, 0.17], BLACK, [0, 0.18, -0.005], [0, 0, side * 0.3], 0.3);
		k.block(foot, [0.18, 0.11, 0.24], DEEP, [side * 0.025, 0.055, 0.05]);
		for (const t of [-1, 1]) k.spike(foot, [side * 0.025 + t * 0.045, 0.04, 0.15], [side * 0.025 + t * 0.055, 0.025, 0.24], 0.035, "#c8ccd4");
		return foot;
	});
	const torso = k.group(body, [0, 0.46, -0.01]);
	k.block(torso, [0.44, 0.38, 0.31], YELLOW, [0, 0, 0]);
	// The bolt on its chest, the stripes of its back and its sides
	for (const [x, y, w, angle] of [[-0.09, 0.05, 0.21, -0.6], [0.015, 0.015, 0.13, 0.65], [0.09, -0.035, 0.19, -0.6]]) k.mark(torso, [w, 0.065, 0.025], BLACK, [x, y, 0.158], [0, 0, angle]);
	for (const [y, w] of [[0.09, 0.34], [-0.04, 0.3]]) k.mark(torso, [w, 0.055, 0.025], BLACK, [0, y, -0.158]);
	for (const side of [-1, 1]) for (const y of [0.04, -0.09]) k.mark(torso, [0.025, 0.055, 0.2], BLACK, [side * 0.221, y, 0], [side * 0.35, 0, 0]);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.25, 0.1, 0.01]);
		k.limb(arm, [0, 0, 0], [side * 0.16, -0.13, 0.02], 0.12, YELLOW);
		k.limb(arm, [side * 0.16, -0.13, 0.02], [side * 0.2, -0.25, 0.14], 0.11, YELLOW);
		k.block(arm, [0.14, 0.055, 0.14], BLACK, [side * 0.13, -0.105, 0.015], [0, 0, side * 0.9], 0.25);
		k.block(arm, [0.13, 0.05, 0.14], BLACK, [side * 0.185, -0.2, 0.09], [0.85, 0, side * 0.3], 0.25);
		k.block(arm, [0.16, 0.14, 0.16], YELLOW, [side * 0.2, -0.27, 0.17]);
		return arm;
	});
	const head = k.group(body, [0, 0.83, 0.03]);
	k.block(head, [0.6, 0.4, 0.44], YELLOW, [0, 0, 0], [0, 0, 0], 0.46);
	// The bristles : on the top and at the cheeks
	for (const [x, tall] of [[-0.14, 0.34], [0, 0.4], [0.14, 0.34]]) k.spike(head, [x, 0.13, 0.0], [x * 1.25, tall, -0.04], 0.095, YELLOW, 0.8);
	for (const side of [-1, 1]) {
		k.spike(head, [side * 0.24, -0.02, 0], [side * 0.43, -0.08, -0.02], 0.11, YELLOW, 0.7);
		// The antennae
		k.limb(head, [side * 0.23, 0.12, -0.02], [side * 0.33, 0.3, -0.03], 0.045, BLACK);
		k.ball(head, [0.082, 0.082, 0.082], YELLOW, [side * 0.35, 0.34, -0.03]);
		// The eyes, the black bolt of its brow, the fangs
		k.mark(head, [0.13, 0.095, 0.025], WHITE, [side * 0.15, -0.02, 0.222]);
		k.mark(head, [0.05, 0.07, 0.02], "#241c1c", [side * 0.13, -0.027, 0.238]);
		k.mark(head, [0.22, 0.05, 0.02], BLACK, [side * 0.135, 0.055, 0.248], [0, 0, side * 0.46]);
		k.mark(head, [0.035, 0.055, 0.02], WHITE, [side * 0.075, -0.14, 0.232]);
	}
	k.mark(head, [0.06, 0.1, 0.02], BLACK, [0, 0.02, 0.242], [0, 0, 0]);
	k.mark(head, [0.2, 0.025, 0.02], "#5c2c20", [0, -0.12, 0.222]);
	const tail = k.group(body, [0, 0.33, -0.15]);
	const points = [[0, 0, 0], [0.04, -0.07, -0.13], [0.11, -0.06, -0.25], [0.19, 0.03, -0.33], [0.25, 0.14, -0.35], [0.29, 0.26, -0.32]];
	for (let i = 0; i + 1 < points.length; i++) k.limb(tail, points[i], points[i + 1], 0.07, i % 2 ? BLACK : YELLOW);
	return scene(S, root, "electabuzz", 40, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = s * 0.1;
			foot.position.y = Math.max(0, s) * 0.045;
		});
		arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.45; });
		body.position.y = step === 0 ? 0 : 0.035;
		torso.rotation.y = step * 0.12;
		head.rotation.z = -step * 0.05;
		tail.rotation.y = step * 0.35;
	}, { y: 0.58, span: 1.8 });
}
