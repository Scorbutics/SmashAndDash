// Mewtwo : the one made to fight. Pale lavender, a head with two blunt horns, narrow violet eyes, the tube from its nape
// to its back, a slim chest, long arms ending in three round fingers, strong thighs, a violet belly and the long thick
// violet tail curling behind. Its walk : long calm strides, the arms swaying, the tail waving
import { kit, scene } from "./kit.js";

export function build(THREE, S, options = {}) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	body.position.z = 0.1;
	const SKIN = "#ccc0f8", SHADE = "#a490dc", PURPLE = "#9c44c4", PURPLE_DEEP = "#743498";
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * 0.18, 0, 0]);
		k.limb(foot, [-side * 0.05, 0.45, -0.04], [side * 0.05, 0.28, 0.06], 0.2, SKIN);
		k.limb(foot, [side * 0.05, 0.27, 0.05], [side * 0.03, 0.08, -0.03], 0.1, SKIN);
		k.block(foot, [0.13, 0.09, 0.2], SKIN, [side * 0.035, 0.05, 0.03]);
		for (const t of [-1, 1]) k.ball(foot, [0.05, 0.048, 0.055], SHADE, [side * 0.035 + t * 0.055, 0.045, 0.14]);
		return foot;
	});
	const torso = k.group(body, [0, 0.55, -0.02]);
	k.block(torso, [0.29, 0.2, 0.25], SKIN, [0, -0.06, 0], [0, 0, 0], 0.45);
	k.mark(torso, [0.21, 0.19, 0.11], PURPLE, [0, -0.06, 0.088], [0, 0, 0], 0.48);
	k.block(torso, [0.15, 0.16, 0.15], SHADE, [0, 0.09, -0.01]);
	k.block(torso, [0.34, 0.18, 0.23], SKIN, [0, 0.2, 0]);
	k.block(torso, [0.2, 0.09, 0.06], SHADE, [0, 0.2, 0.115]);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.18, 0.22, 0]);
		k.ball(arm, [0.075, 0.075, 0.075], SKIN, [side * 0.02, 0, 0]);
		k.limb(arm, [side * 0.03, 0, 0], [side * 0.2, -0.1, 0.01], 0.07, SHADE);
		k.limb(arm, [side * 0.2, -0.1, 0.01], [side * 0.3, -0.16, 0.15], 0.085, SKIN);
		for (const [x, y, z] of [[0.28, -0.14, 0.24], [0.37, -0.15, 0.2], [0.33, -0.23, 0.2]]) {
			k.limb(arm, [side * 0.31, -0.17, 0.16], [side * x, y, z], 0.045, SKIN);
			k.ball(arm, [0.045, 0.045, 0.045], SKIN, [side * x, y, z]);
		}
		return arm;
	});
	const head = k.group(body, [0, 1.09, 0.03]);
	k.block(head, [0.44, 0.36, 0.4], SKIN, [0, 0, 0], [0, 0, 0], 0.46);
	k.block(head, [0.24, 0.15, 0.15], SKIN, [0, -0.09, 0.19], [0, 0, 0], 0.46);
	for (const side of [-1, 1]) {
		k.limb(head, [side * 0.14, 0.1, -0.03], [side * 0.2, 0.3, -0.05], 0.12, SKIN);
		k.mark(head, [0.115, 0.075, 0.025], "#ffffff", [side * 0.12, 0.005, 0.203], [0, 0, side * 0.25]);
		k.mark(head, [0.062, 0.062, 0.02], PURPLE_DEEP, [side * 0.105, -0.004, 0.219]);
		k.mark(head, [0.17, 0.038, 0.02], "#4c3860", [side * 0.12, 0.05, 0.226], [0, 0, side * 0.36]);
		k.mark(head, [0.025, 0.07, 0.02], SHADE, [side * 0.04, 0.11, 0.202]);
	}
	k.mark(head, [0.09, 0.02, 0.02], "#6c5480", [0, -0.12, 0.268]);
	// The tube from the nape to the back
	k.limb(body, [0, 1.0, -0.15], [0, 0.88, -0.25], 0.075, SHADE);
	k.limb(body, [0, 0.88, -0.25], [0, 0.73, -0.13], 0.075, SHADE);
	// The tail : from under the back, down, then far back and up, curling at its end
	const tail = k.group(body, [0, 0.47, -0.12]);
	const points = [[0, 0, 0], [0.04, -0.2, -0.16], [0.13, -0.31, -0.34], [0.26, -0.25, -0.45], [0.36, -0.08, -0.46], [0.39, 0.1, -0.38], [0.36, 0.17, -0.27]];
	const widths = [0.13, 0.19, 0.18, 0.15, 0.12, 0.1];
	for (let i = 0; i + 1 < points.length; i++) k.limb(tail, points[i], points[i + 1], widths[i], PURPLE);
	k.ball(tail, [0.085, 0.085, 0.085], PURPLE, points[6]);
	return scene(S, root, "mewtwo", 39, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = s * 0.12;
			foot.position.y = Math.max(0, s) * 0.05;
		});
		arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.4; });
		body.position.y = step === 0 ? 0 : 0.035;
		torso.rotation.y = step * 0.1;
		head.rotation.z = -step * 0.04;
		tail.rotation.y = step * 0.3;
	}, { y: 0.7, span: 2.1 });
}
