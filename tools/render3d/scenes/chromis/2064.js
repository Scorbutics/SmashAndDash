// Frimaire (Givre / Encre) : the legend of the snows, a great hanging scroll that floats unrolled : a winter landscape painted on
// it (pale mountains, pines), its face the moon of the painting ; its rollers of dark wood, icicles along the lower one, snow
// falling from the picture. The master of the frozen lake. It never evolves. It drifts, its scroll swaying
import { sheet, turn, step as stepOf } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { silk: "#4a6a8e", paper: "#eef2f2", mount: "#a8bccc", far: "#cad8e2", pine: "#3a5a5a", moon: "#fbf6e2", roller: "#3a2a22", knob: "#c8d8e4", ice: "#d8f0f8", snow: "#ffffff" };
	const root = new THREE.Group();
	const scroll = new THREE.Group();
	scroll.position.y = 0.62;
	root.add(scroll);
	// The mounting of silk, the painting on it
	scroll.add(S.box(0.56, 0.86, 0.03, C.silk, 0.1));
	const paper = S.box(0.44, 0.66, 0.01, C.paper, 0.05, { flat: true });
	paper.position.z = 0.02;
	scroll.add(paper);
	// The mountains : flat triangles, the far ones paler
	const mountain = (x, y, w, h, color, z) => {
		const shape = new THREE.Shape();
		shape.moveTo(-w / 2, 0); shape.lineTo(0, h); shape.lineTo(w / 2, 0); shape.lineTo(-w / 2, 0);
		const m = S.part(new THREE.ExtrudeGeometry(shape, { depth: 0.006, bevelEnabled: false }), color, { flat: true });
		m.position.set(x, y, z);
		m.userData.noInk = true;
		scroll.add(m);
	};
	mountain(-0.1, -0.2, 0.3, 0.22, C.far, 0.026);
	mountain(0.12, -0.2, 0.26, 0.17, C.far, 0.026);
	mountain(0.0, -0.33, 0.44, 0.16, C.mount, 0.03);
	for (const [x, h] of [[-0.16, 0.1], [-0.12, 0.07], [0.15, 0.09], [0.18, 0.06]]) mountain(x, -0.33, 0.05, h, C.pine, 0.036);
	// The moon : its face
	const moon = S.part(new THREE.CylinderGeometry(0.11, 0.11, 0.008, 28), C.moon, { flat: true });
	moon.rotation.x = Math.PI / 2;
	moon.position.set(0, 0.12, 0.03);
	moon.userData.noInk = true;
	scroll.add(moon);
	S.eyes(THREE, scroll, { y: 0.13, spread: 0.045, face: 0.036, size: 0.65, blush: "#c8d8f0" });
	// The rollers, their knobs ; icicles under the lower one
	for (const y of [0.45, -0.45]) {
		const roller = S.part(new THREE.CylinderGeometry(0.035, 0.035, 0.66, 14), C.roller);
		roller.rotation.z = Math.PI / 2;
		roller.position.y = y;
		scroll.add(roller);
		for (const side of [-1, 1]) {
			const knob = S.blob(0.045, 0.045, 0.045, C.knob);
			knob.position.set(side * 0.35, y, 0);
			scroll.add(knob);
		}
	}
	const icicles = [];
	for (let i = 0; i < 7; i++) {
		const len = 0.08 + ((i * 37) % 5) * 0.025;
		const icicle = S.part(new THREE.ConeGeometry(0.022, len, 8), C.ice);
		icicle.rotation.x = Math.PI;
		icicle.position.set(-0.27 + i * 0.09, -0.48 - len / 2, 0);
		scroll.add(icicle);
		icicles.push(icicle);
	}
	// A cord to hang it, the snow falling from it
	const cord = S.box(0.3, 0.015, 0.015, C.roller, 0.3);
	cord.position.set(0, 0.52, 0);
	cord.rotation.z = 0;
	scroll.add(cord);
	const flakes = [];
	const random = S.random(64);
	for (let i = 0; i < 9; i++) {
		const flake = S.blob(0.018, 0.018, 0.018, C.snow);
		flake.position.set((random() - 0.5) * 0.7, 0.1 + random() * 0.35, 0.08 + random() * 0.15);
		root.add(flake);
		flakes.push(flake);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "frimaire", 40, options, { span: 1.9, y: 0.6 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			scroll.position.y = 0.62 + step * 0.03;
			scroll.rotation.z = step * 0.05;
			flakes.forEach((f, i) => { f.position.y = 0.1 + ((i * 0.04 + (step + 1) * 0.05) % 0.35); });
		},
	};
}
