// Sylvaine (Plante) : a slow snail of the undergrowth, its shell a leaf rolled tight like a scroll of green paper (the
// veins its ink), its soft body sap green, two eyestalks ; it leaves a trail of green wash. It never evolves, rare, in the
// brambles. It glides
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { body: "#a8c878", belly: "#d4e6b0", leaf: "#4e9a3e", leaf2: "#6cb850", vein: "#2c5a22", edge: "#c8e090" };
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// The foot : a long soft slab, its front rising to the head
	const foot = S.box(0.24, 0.1, 0.56, C.body, 0.45);
	foot.position.set(0, 0.05, 0.02);
	body.add(foot);
	const sole = S.box(0.2, 0.02, 0.5, C.belly, 0.4);
	sole.position.set(0, 0.005, 0.02);
	body.add(sole);
	const head = new THREE.Group();
	head.position.set(0, 0.2, 0.25);
	body.add(head);
	head.add(S.box(0.22, 0.24, 0.18, C.body, 0.48));
	S.eyes(THREE, head, { y: -0.01, spread: 0.055, face: 0.091, size: 0.75, blush: "#e8a08a" });
	for (const side of [-1, 1]) {
		stroke(THREE, S, head, { points: [[side * 0.05, 0.1, -0.02], [side * 0.08, 0.2, 0.0], [side * 0.1, 0.28, 0.02]], width: 0.035, thick: 0.03, color: C.body, taper: 0.8 });
		const knob = S.blob(0.028, 0.028, 0.028, C.vein);
		knob.position.set(side * 0.1, 0.29, 0.02);
		head.add(knob);
	}
	// The shell : a leaf rolled on itself (rings of green, smaller to the middle), its edge pale, its veins in ink
	const shell = new THREE.Group();
	shell.position.set(0, 0.28, -0.08);
	body.add(shell);
	const rolls = [[0.2, C.leaf], [0.15, C.leaf2], [0.1, C.leaf], [0.055, C.leaf2]];
	rolls.forEach(([r, color], i) => {
		const ring = S.blob(0.1 - i * 0.012, r, r, color);
		ring.position.set(0.01 * i, -0.2 + r + i * 0.0, 0.03 * i);
		shell.add(ring);
	});
	const edge = S.box(0.03, 0.34, 0.3, C.edge, 0.4);
	edge.position.set(-0.095, -0.03, 0);
	shell.add(edge);
	for (const a of [0.4, 1.4, 2.4, 3.4, 4.4]) {
		const vein = S.box(0.01, 0.012, 0.16, C.vein, 0.4, { flat: true });
		vein.position.set(0.105, -0.03 + Math.sin(a) * 0.1, Math.cos(a) * 0.1);
		vein.rotation.x = a;
		vein.userData.noInk = true;
		shell.add(vein);
	}
	// The stem of the leaf, curled at the top
	stroke(THREE, S, shell, { points: [[0, 0.17, -0.1], [0, 0.24, -0.16], [0, 0.26, -0.24], [0, 0.21, -0.27]], width: 0.03, thick: 0.025, color: C.vein, taper: 0.5 });
	S.ink(root);
	return {
		root,
		views: sheet(S, "sylvaine", 40, options, { span: 1.2, y: 0.32 }),
		pose(view) {
			turn(S, root, view);
			// The glide : the foot stretches, the shell rocks
			const step = stepOf(view);
			foot.scale.z = 1 + step * 0.06;
			head.position.z = 0.25 + step * 0.02;
			shell.rotation.z = step * 0.05;
		},
	};
}
