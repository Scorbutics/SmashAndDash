// Patinette (Givre / Eau) : an ice skate, its boot of white leather laced up, its face on the boot, its blade of steel under
// it ; it glides on the frozen lake, a trail of frost behind it. It never evolves
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { boot: "#f4f2ee", sole: "#8a6a4a", blade: "#c4ccd4", lace: "#5a8ac8", frost: "#e4f2fa", cuff: "#9cc4e0" };
	const root = new THREE.Group();
	const skate = new THREE.Group();
	root.add(skate);
	// The blade : a long thin runner, its curled toe, two posts up to the sole
	const blade = S.box(0.025, 0.03, 0.42, C.blade, 0.3);
	blade.position.set(0, 0.015, 0.02);
	skate.add(blade);
	stroke(THREE, S, skate, { points: [[0, 0.02, 0.22], [0, 0.05, 0.26], [0, 0.08, 0.25]], width: 0.025, thick: 0.025, color: C.blade, taper: 0.8 });
	for (const z of [0.15, -0.12]) {
		const post = S.box(0.025, 0.05, 0.03, C.blade, 0.3);
		post.position.set(0, 0.05, z);
		skate.add(post);
	}
	// The boot : a sole, the foot forward, the shaft up at the back, a cuff of fur
	const sole = S.box(0.16, 0.03, 0.36, C.sole, 0.35);
	sole.position.set(0, 0.09, 0.01);
	skate.add(sole);
	const foot = S.box(0.16, 0.13, 0.24, C.boot, 0.45);
	foot.position.set(0, 0.17, 0.06);
	skate.add(foot);
	const shaft = S.box(0.16, 0.26, 0.16, C.boot, 0.42);
	shaft.position.set(0, 0.25, -0.08);
	skate.add(shaft);
	const cuff = S.box(0.17, 0.05, 0.17, C.cuff, 0.45);
	cuff.position.set(0, 0.39, -0.08);
	skate.add(cuff);
	// The laces : crosses up the front
	for (let i = 0; i < 4; i++) {
		for (const s of [-1, 1]) {
			const lace = S.box(0.07, 0.008, 0.008, C.lace, 0.3, { flat: true });
			lace.position.set(0, 0.2 + i * 0.045, 0.0 + (i < 1 ? 0.11 : 0.0) + 0.002);
			lace.rotation.z = s * 0.5;
			lace.userData.noInk = true;
			if (i >= 1) lace.position.z = 0.002;
			skate.add(lace);
		}
	}
	S.eyes(THREE, skate, { y: 0.17, spread: 0.045, face: 0.181, size: 0.7, blush: "#f4b0c0" });
	// A trail of frost behind it
	for (const [x, l] of [[-0.02, 0.2], [0.03, 0.14]]) {
		const trail = S.box(0.012, 0.004, l, C.frost, 0.3, { flat: true });
		trail.position.set(x, 0.002, -0.2 - l / 2);
		trail.userData.noInk = true;
		root.add(trail);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "patinette", 40, options, { span: 1.1, y: 0.26 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			skate.rotation.z = step * 0.12;
			skate.position.x = step * 0.02;
		},
	};
}
