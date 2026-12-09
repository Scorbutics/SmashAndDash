// Lippoutou : a violet face, long golden hair down to its waist, white eyelids, big pink lips, a red dress spreading in
// folds to the ground, violet hands raised at the sides. Its walk : a dance, the dress swaying, the arms waving, the hair
// swinging
import { kit, scene } from "./kit.js";

export function build(THREE, S, options = {}) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const HAIR = "#fcd050", HAIR_DEEP = "#e0a828", FACE = "#7c40d0", FACE_DEEP = "#5c2ca4", DRESS = "#ec2c28", DRESS_DEEP = "#a81c20", LIPS = "#f878ac";
	// The dress : a bell of blocks, its folds
	const dress = k.group(body);
	k.block(dress, [0.62, 0.16, 0.56], DRESS, [0, 0.1, 0], [0, 0, 0], 0.45);
	k.block(dress, [0.5, 0.18, 0.44], DRESS, [0, 0.23, 0], [0, 0, 0], 0.45);
	for (let a = 0; a < 360; a += 45) {
		const x = Math.sin(a * Math.PI / 180), z = Math.cos(a * Math.PI / 180);
		k.limb(dress, [x * 0.2, 0.28, z * 0.18], [x * 0.31, 0.07, z * 0.28], 0.14, a % 90 ? DRESS_DEEP : DRESS);
	}
	const feet = [-1, 1].map((side) => k.block(body, [0.13, 0.08, 0.16], FACE_DEEP, [side * 0.15, 0.04, 0.25]));
	const torso = k.group(body, [0, 0.42, 0]);
	k.block(torso, [0.32, 0.24, 0.26], DRESS, [0, 0, 0]);
	k.mark(torso, [0.27, 0.045, 0.03], "#fcd830", [0, 0.07, 0.132]);
	for (const side of [-1, 1]) k.mark(torso, [0.075, 0.075, 0.03], "#fcd830", [side * 0.07, 0.025, 0.134], [0, 0, Math.PI / 4]);
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * 0.18, 0.06, 0.03]);
		k.limb(arm, [0, 0, 0], [side * 0.17, -0.07, 0.08], 0.1, "#b8b4e0");
		k.limb(arm, [side * 0.17, -0.07, 0.08], [side * 0.28, 0.0, 0.11], 0.09, FACE);
		const hand = k.group(arm, [side * 0.33, 0.04, 0.12]);
		k.block(hand, [0.14, 0.13, 0.1], FACE, [0, 0, 0]);
		for (const t of [0, 1, 2]) k.block(hand, [0.05, 0.1, 0.07], FACE, [side * (t * 0.05 - 0.02), 0.09 - t * 0.018, 0], [0, 0, -side * t * 0.35]);
		return arm;
	});
	const head = k.group(body, [0, 0.81, 0]);
	k.block(head, [0.46, 0.46, 0.38], FACE, [0, -0.01, 0.03], [0, 0, 0], 0.45);
	// The hair : the crown, parted in the middle, the long locks at the sides and the back
	const hair = k.group(head);
	for (const side of [-1, 1]) {
		k.ball(hair, [0.22, 0.15, 0.27], HAIR, [side * 0.13, 0.23, -0.01]);
		k.ball(hair, [0.11, 0.36, 0.23], HAIR, [side * 0.26, -0.05, -0.01]);
		k.ball(hair, [0.12, 0.065, 0.07], HAIR, [side * 0.14, 0.18, 0.2]).rotation.z = side * -0.6;
	}
	const back = k.group(hair, [0, 0.1, -0.12]);
	k.ball(back, [0.34, 0.43, 0.19], HAIR, [0, -0.17, 0]);
	for (const x of [-0.17, 0, 0.17]) k.spike(back, [x, -0.44, -0.01], [x * 1.25, -0.65, -0.04], 0.12, HAIR_DEEP, 0.6);
	k.mark(back, [0.025, 0.3, 0.02], HAIR_DEEP, [0, -0.17, -0.19]);
	// The face : the white lids, the eyes, the lips
	for (const side of [-1, 1]) {
		k.mark(head, [0.12, 0.11, 0.025], "#ece8fc", [side * 0.1, 0.02, 0.222]);
		k.mark(head, [0.052, 0.065, 0.02], "#221c30", [side * 0.092, 0.012, 0.237]);
		k.mark(head, [0.02, 0.025, 0.02], "#ffffff", [side * 0.092 - 0.012, 0.03, 0.25]);
	}
	k.block(head, [0.15, 0.115, 0.08], LIPS, [0, -0.13, 0.23], [0, 0, 0], 0.5);
	k.mark(head, [0.055, 0.035, 0.02], "#a8386c", [0, -0.13, 0.275]);
	return scene(S, root, "jynx", 41, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = 0.25 + s * 0.09;
			foot.position.y = 0.04 + Math.max(0, s) * 0.04;
		});
		dress.rotation.y = step * 0.22;
		dress.position.x = step * 0.025;
		torso.rotation.z = -step * 0.08;
		arms.forEach((arm, i) => { arm.rotation.z = step * 0.45; });
		head.rotation.z = step * 0.1;
		back.rotation.z = -step * 0.14;
		body.position.y = step === 0 ? 0 : 0.025;
	}, { y: 0.55, span: 1.7 });
}
