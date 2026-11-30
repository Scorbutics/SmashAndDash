// Machoc, Machopeur and Mackogneur (scenes/monsters/66.js, 67.js, 68.js) : the fighters. A grey blue boy with three tan
// ridges on its head and a little tail ; then a violet one, broad, red veins on its arms, black trunks and the golden
// belt ; then the champion with four arms, two raised, and yellow lips. Their walk : the feet in turn, the arms swinging
import { kit, scene } from "./kit.js";

const TAN = "#f0cc98", TAN_DEEP = "#8a6a48", GOLD = "#f8cc20", TRUNKS = "#45444e", VEIN = "#d0344c", DARK = "#33323c";

// "o" : skin, deep ; w : the width of the chest ; arm : the thickness of the arms ; stage 0, 1, 2
function fighter(THREE, S, options, o) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const { skin, deep, stage } = o;
	const legH = o.legs;
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * o.hips, 0, 0]);
		k.limb(foot, [-side * 0.02, legH + 0.08, -0.01], [side * 0.02, 0.07, 0], o.arm * 1.2, stage ? skin : deep);
		k.block(foot, [o.arm * 1.35, 0.1, 0.25], deep, [side * 0.02, 0.05, 0.05]);
		return foot;
	});
	const torso = k.group(body, [0, legH + 0.08 + o.h / 2, 0]);
	if (stage) {
		// The trunks, the belt and its buckle
		k.block(torso, [o.w * 0.72, 0.14, 0.27], TRUNKS, [0, -o.h / 2 + 0.01, 0]);
		k.block(torso, [o.w * 0.74, 0.05, 0.29], GOLD, [0, -o.h / 2 + 0.075, 0], [0, 0, 0], 0.3);
		const size = stage === 2 ? 0.14 : 0.1;
		k.block(torso, [size, size, 0.04], GOLD, [0, -o.h / 2 + 0.06, 0.155], [0, 0, Math.PI / 4], 0.3);
		k.mark(torso, [size * 0.4, size * 0.4, 0.02], "#fff09a", [0, -o.h / 2 + 0.06, 0.18], [0, 0, Math.PI / 4]);
		k.block(torso, [o.w * 0.66, o.h * 0.4, 0.26], skin, [0, -o.h * 0.08, 0]);
	} else {
		k.block(torso, [o.w * 0.85, o.h * 0.75, 0.25], skin, [0, -o.h * 0.12, 0]);
	}
	// The chest : two broad plates, the lines of the muscles
	k.block(torso, [o.w, o.h * 0.52, 0.31], skin, [0, o.h * 0.22, 0]);
	k.mark(torso, [0.025, o.h * 0.36, 0.02], deep, [0, o.h * 0.2, 0.157]);
	k.mark(torso, [o.w * 0.66, 0.025, 0.02], deep, [0, o.h * 0.03, 0.157]);
	const head = k.group(body, [0, torso.position.y + o.h / 2 + o.head[1] / 2 - 0.04, 0.04]);
	const [hw, hh, hd] = o.head;
	k.block(head, o.head, skin, [0, 0, 0], [0, 0, 0], 0.4);
	k.block(head, [hw * 0.55, hh * 0.34, 0.1], skin, [0, -hh * 0.24, hd / 2]);
	// The three ridges, from the brow to the nape
	for (const x of [-1, 0, 1]) {
		const px = x * hw * 0.23;
		const tall = x === 0 ? 1.15 : 1;
		k.block(head, [hw * 0.11, hh * 0.22 * tall, hd * 0.72], TAN, [px, hh * 0.54, -hd * 0.03], [0, 0, 0], 0.48);
		k.block(head, [hw * 0.11, hh * 0.2, hd * 0.2], TAN, [px, hh * 0.45, hd * 0.37], [0.8, 0, 0], 0.48);
		k.block(head, [hw * 0.11, hh * 0.5, hd * 0.18], TAN_DEEP, [px, hh * 0.26, -hd * 0.48], [-0.25, 0, 0], 0.48);
	}
	k.fierce(head, { y: 0.0, spread: hw * 0.27, face: hd / 2 + 0.005, w: 0.11, h: 0.095, pupil: "#cc1c34", brow: DARK, slant: 0.38 });
	if (stage === 2) {
		// The yellow lips
		k.block(head, [hw * 0.62, 0.075, 0.07], "#fbe66c", [0, -hh * 0.27, hd / 2 + 0.045], [0, 0, 0], 0.48);
		for (const side of [-1, 1]) k.block(head, [0.08, 0.11, 0.06], "#fbe66c", [side * hw * 0.34, -hh * 0.21, hd / 2 + 0.025], [0, 0, side * 0.5]);
		k.mark(head, [hw * 0.4, 0.018, 0.02], "#8a6a20", [0, -hh * 0.27, hd / 2 + 0.085]);
	} else {
		k.mark(head, [hw * 0.36, 0.025, 0.02], DARK, [0, -hh * 0.27, hd / 2 + 0.055]);
	}
	const a = o.arm;
	const veins = (arm, side, x, y) => {
		for (const i of [-1, 0, 1]) k.mark(arm, [0.034, 0.034, 0.02], VEIN, [side * (x + i * 0.045), y - i * 0.05, a * 0.62 + 0.012]);
	};
	// The arms : down, a little out, the fists forward
	const reach = o.reach;
	const arms = [-1, 1].map((side) => {
		const arm = k.group(torso, [side * (o.w / 2), o.h * (stage === 2 ? 0.13 : 0.24), 0.01]);
		k.ball(arm, [a * 0.75, a * 0.72, a * 0.75], skin, [side * 0.03, 0, 0]);
		const elbow = [side * reach, -reach * 0.8, 0];
		const hand = [side * (reach + 0.04), -reach * 1.65, 0.08];
		k.limb(arm, [side * 0.03, 0, 0], elbow, a * 1.05, skin, a * 1.1);
		k.limb(arm, elbow, hand, a, skin);
		k.block(arm, [a * 1.35, a * 1.2, a * 1.35], skin, hand);
		if (stage === 1) veins(arm, side, reach * 0.55, -reach * 0.45);
		return arm;
	});
	// The other two arms : raised, flexed
	const raised = stage !== 2 ? [] : [-1, 1].map((side) => {
		const arm = k.group(torso, [side * (o.w / 2 - 0.03), o.h * 0.4, -0.09]);
		const elbow = [side * 0.31, 0.05, -0.02];
		const hand = [side * 0.33, 0.37, 0.03];
		k.limb(arm, [0, 0, 0], elbow, a * 1.1, skin);
		k.ball(arm, [a * 0.8, a * 0.8, a * 0.8], skin, elbow);
		k.limb(arm, elbow, hand, a * 0.9, skin);
		k.block(arm, [a * 1.45, a * 1.3, a * 1.35], skin, hand);
		k.mark(arm, [a * 1.0, 0.022, 0.02], deep, [hand[0], hand[1], hand[2] + a * 0.68]);
		return arm;
	});
	const tail = stage === 0 ? k.group(torso, [0, -o.h * 0.3, -0.12]) : null;
	if (tail) {
		k.limb(tail, [0, 0, 0], [0.03, -0.05, -0.15], 0.1, skin);
		k.limb(tail, [0.03, -0.05, -0.15], [0.07, 0.03, -0.27], 0.07, skin);
	}
	return scene(S, root, o.name, o.unit, options, (step) => {
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = s * 0.1;
			foot.position.y = Math.max(0, s) * 0.045;
		});
		arms.forEach((arm, i) => { arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.45; });
		raised.forEach((arm, i) => { arm.rotation.z = (i === 0 ? 1 : -1) * step * 0.18; });
		body.position.y = step === 0 ? 0 : 0.035;
		torso.rotation.y = step * 0.14;
		head.rotation.z = -step * 0.05;
		if (tail) tail.rotation.y = step * 0.35;
	}, o.big);
}

export const machop = (THREE, S, options) => fighter(THREE, S, options, { name: "machop", stage: 0, skin: "#5894e4", deep: "#3c6cbc", unit: 42, legs: 0.1, hips: 0.12, w: 0.32, h: 0.28, arm: 0.1, reach: 0.12, head: [0.46, 0.37, 0.4], big: { y: 0.45, span: 1.4 } });
export const machoke = (THREE, S, options) => fighter(THREE, S, options, { name: "machoke", stage: 1, skin: "#948ce4", deep: "#6c64b8", unit: 42, legs: 0.17, hips: 0.17, w: 0.52, h: 0.4, arm: 0.15, reach: 0.19, head: [0.44, 0.35, 0.4], big: { y: 0.55, span: 1.7 } });
export const machamp = (THREE, S, options) => fighter(THREE, S, options, { name: "machamp", stage: 2, skin: "#8890e0", deep: "#6064b0", unit: 40.5, legs: 0.22, hips: 0.2, w: 0.56, h: 0.46, arm: 0.14, reach: 0.18, head: [0.46, 0.37, 0.41], big: { y: 0.65, span: 2 } });
