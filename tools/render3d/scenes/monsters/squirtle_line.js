// The line of Carapuce (7 Carapuce, 8 Carabaffe, 9 Tortank) : a turtle standing, in the manner of Cube World (soft blocks,
// a big head, big eyes low on the face, short legs), its shell on the back (brown, a cream rim), its plastron in front
// (yellow, crossed by lines). A species gives its colours and sizes, and adds its own parts (the ears and the furry tail of
// Carabaffe, the cannons of Tortank) to the parts returned
import { step as stepOf } from "./common.js";

export function turtle(THREE, S, c) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const k = c.scale ?? 1;

	// The feet : short legs, three white claws in front
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		const leg = S.box(0.15 * k, 0.13 * k, 0.18 * k, c.skin, 0.45);
		leg.position.y = 0.065 * k;
		foot.add(leg);
		if (c.claws) {
			for (const x of [-0.04, 0.04]) {
				const claw = S.box(0.03 * k, 0.03 * k, 0.03 * k, S.PAL.white, 0.4, { flat: true });
				claw.position.set(x * k, 0.03 * k, 0.095 * k);
				claw.userData.noInk = true;
				foot.add(claw);
			}
		}
		foot.position.set(side * 0.12 * k * (c.hips ?? 1), 0, 0.02 * k);
		body.add(foot);
		feet.push(foot);
	}
	// The body : a round block, the plastron in front
	const torsoY = 0.27 * k;
	const torso = S.box(0.42 * k * (c.girth ?? 1), 0.36 * k, 0.32 * k, c.skin, 0.42);
	torso.position.y = torsoY;
	body.add(torso);
	const plastron = S.box(0.34 * k * (c.girth ?? 1), 0.32 * k, 0.16 * k, c.belly, 0.45);
	plastron.position.set(0, torsoY - 0.01 * k, 0.095 * k);
	body.add(plastron);
	for (const y of [0.05, -0.05]) {
		const line = S.box(0.24 * k * (c.girth ?? 1), 0.018 * k, 0.02 * k, c.bellyLine, 0.4, { flat: true });
		line.position.set(0, torsoY + y * k - 0.01 * k, 0.178 * k);
		line.userData.noInk = true;
		body.add(line);
	}
	// The shell on the back : brown, its cream rim sticking out around the body, plates drawn on it
	const shell = new THREE.Group();
	shell.position.set(0, torsoY + 0.02 * k, -0.18 * k);
	body.add(shell);
	const rim = S.box(0.54 * k * (c.girth ?? 1), 0.46 * k, 0.12 * k, c.rim, 0.42);
	rim.position.z = 0.04 * k;
	shell.add(rim);
	const back = S.box(0.48 * k * (c.girth ?? 1), 0.42 * k, 0.22 * k, c.shell, 0.48);
	back.position.z = -0.05 * k;
	shell.add(back);
	for (const [x, y] of [[0, 0.07], [-0.11, -0.07], [0.11, -0.07]]) {
		const plate = S.box(0.12 * k, 0.11 * k, 0.02 * k, c.shellDeep, 0.45, { flat: true });
		plate.position.set(x * k * (c.girth ?? 1), y * k, -0.164 * k);
		plate.userData.noInk = true;
		shell.add(plate);
	}
	// The arms : short, at the sides
	const arms = [];
	const armY = torsoY + 0.05 * k;
	for (const side of [-1, 1]) {
		const arm = S.box(0.12 * k, 0.17 * k, 0.12 * k, c.skin, 0.48);
		arm.position.set(side * 0.27 * k * (c.girth ?? 1), armY, 0.04 * k);
		arm.rotation.z = side * 0.35;
		body.add(arm);
		arms.push(arm);
	}
	// The head : big, round, the eyes low, a little smile
	const head = new THREE.Group();
	head.position.set(0, torsoY + 0.18 * k + c.headH * 0.5 * k - 0.02 * k, 0.02 * k);
	body.add(head);
	head.add(S.box(c.headW * k, c.headH * k, c.headD * k, c.skin, 0.4));
	const face = c.headD * 0.5 * k + 0.005;
	S.eyes(THREE, head, { y: -0.01 * k, spread: c.spread * k, face, size: c.eyeSize * k, blush: c.blush ?? null });
	if (c.eyeColor) {
		// The irises (brown) : a block of colour on the black, under the glint
		for (const side of [-1, 1]) {
			const iris = S.box(0.05 * k * c.eyeSize, 0.06 * k * c.eyeSize, 0.02, c.eyeColor, 0.45, { flat: true });
			iris.position.set(side * c.spread * k + 0.004, -0.01 * k - 0.025 * k * c.eyeSize, face + 0.015);
			iris.userData.noInk = true;
			head.add(iris);
		}
	}
	if (c.brows) {
		for (const side of [-1, 1]) {
			const brow = S.box(0.1 * k, 0.025 * k, 0.02, c.skinDeep, 0.4, { flat: true });
			brow.position.set(side * c.spread * k, 0.075 * k * c.eyeSize, face + 0.004);
			brow.rotation.z = side * 0.35;
			brow.userData.noInk = true;
			head.add(brow);
		}
	}
	const mouth = S.box(0.1 * k, 0.02 * k, 0.02, c.skinDeep, 0.4, { flat: true });
	mouth.position.set(0, -0.13 * k * (c.headH / 0.48), face + 0.002);
	mouth.userData.noInk = true;
	head.add(mouth);
	// The tail, behind, low : a group the species fills
	const tail = new THREE.Group();
	tail.position.set(0, 0.07 * k, -0.32 * k);
	body.add(tail);

	return {
		root, body, head, torso, shell, tail, feet, arms, k,
		pose(view, { tailSway = 0.25 } = {}) {
			// The walk : the feet in turn, the arms swinging the other way, a small bounce, the head and tail rocking
			const step = stepOf(view);
			feet[0].position.z = 0.02 * k + step * 0.08 * k;
			feet[1].position.z = 0.02 * k - step * 0.08 * k;
			// The body up, the foot on the ground stays on it, the other lifted
			const bounce = step === 0 ? 0 : 0.035 * k;
			feet[0].position.y = step > 0 ? 0 : -bounce;
			feet[1].position.y = step < 0 ? 0 : -bounce;
			arms[0].position.z = 0.04 * k - step * 0.05 * k;
			arms[1].position.z = 0.04 * k + step * 0.05 * k;
			body.position.y = bounce;
			head.rotation.z = -step * 0.05;
			tail.rotation.y = step * tailSway;
		},
	};
}
