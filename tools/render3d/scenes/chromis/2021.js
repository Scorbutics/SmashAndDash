// Glacette (Lumière) : a drop of clear glaze, almost colourless, floating ; a small rainbow where the light passes through
// it, a halo of light under it, two tiny hands. It drifts
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { drop: "#eef4f6", shine: "#ffffff", halo: "#fff2b8", rainbow: ["#f08a8a", "#f4c46a", "#f0ee8a", "#8ad8a0", "#8ab4f0", "#b48ae8"] };
	const root = new THREE.Group();
	const floater = new THREE.Group();
	floater.position.y = 0.2;
	root.add(floater);
	// The drop : round below, drawn to a point above, curled at its tip
	const drop = S.blob(0.18, 0.17, 0.17, C.drop);
	drop.position.y = 0.17;
	floater.add(drop);
	stroke(THREE, S, floater, { points: [[0, 0.22, 0], [0, 0.34, -0.01], [0, 0.42, -0.04], [0, 0.47, -0.09]], width: 0.24, thick: 0.22, color: C.drop, tip: C.drop, taper: 0.1 });
	// The light through it : a rainbow on its front, its bands side by side
	C.rainbow.forEach((color, i) => {
		const band = S.box(0.022, 0.09, 0.01, color, 0.3, { flat: true });
		const x = (i - 2.5) * 0.022;
		band.position.set(x + 0.02, 0.09, 0.168 - Math.abs(x) * 0.25);
		band.rotation.z = 0.35;
		band.userData.noInk = true;
		floater.add(band);
	});
	const shine = S.box(0.035, 0.06, 0.01, C.shine, 0.4, { flat: true });
	shine.position.set(-0.09, 0.28, 0.13);
	shine.rotation.z = 0.3;
	shine.userData.noInk = true;
	floater.add(shine);
	S.eyes(THREE, floater, { y: 0.18, spread: 0.065, face: 0.175, size: 0.8, blush: "#f4b8c8" });
	const hands = [];
	for (const side of [-1, 1]) {
		const h = S.blob(0.04, 0.035, 0.035, C.drop);
		h.position.set(side * 0.19, 0.13, 0.04);
		floater.add(h);
		hands.push(h);
	}
	// The halo of light under it, on the ground
	const halo = S.blob(0.17, 0.012, 0.17, C.halo, { flat: true });
	halo.position.y = 0.012;
	halo.userData.noInk = true;
	root.add(halo);
	S.ink(root);
	return {
		root,
		views: sheet(S, "glacette", 40, options, { span: 1.1, y: 0.4 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			floater.position.y = 0.2 + step * 0.03;
			floater.rotation.z = step * 0.06;
			for (const [i, h] of hands.entries()) h.position.y = 0.13 + (i ? step : -step) * 0.02;
		},
	};
}
