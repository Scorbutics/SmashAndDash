// The line of Pousseau (2011 Pousseau, 2012 Bourgeau, 2013 Aquarose) : a living paintbrush. Its body the wooden handle,
// standing, its face on the wood ; a band of tin (the ferrule) round its top ; its head the tuft of bristles, young grass
// green. The first a small round brush, its tuft a pointed lick ; the second a flat brush, its tuft fanned out, buds at the
// tips of the bristles, arms of twigs ; the third a tall old brush, its handle a trunk on roots, its tuft a big round mop
// crowned with watercolour roses whose colour runs down. It hops on its foot. (Not a scene : the pipeline renders the
// numbered ones.)
//   spec : { colors: { wood, grain, tin, bristle, tip, bud, feet }, handle: [w, h, d], tuft: "point" | "fan" | "mop",
//   size (of the tuft), arms, roots, roses: [[colour, wash]] }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildBrush(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const [w, h, d] = spec.handle;
	const foot = 0.05;
	// Its feet : two nubs of wood, or roots spread
	const feet = [];
	if (spec.roots) {
		for (let a = 0; a < 5; a++) {
			const g = new THREE.Group();
			g.rotation.y = a * Math.PI * 2 / 5 + 0.3;
			body.add(g);
			stroke(THREE, S, g, { points: [[0, 0.1, w * 0.3], [0, 0.04, w * 0.55], [0, 0.015, w * 0.8]], width: 0.07, thick: 0.05, color: C.feet, taper: 0.5 });
		}
	} else {
		for (const side of [-1, 1]) {
			const f = S.blob(w * 0.22, foot, w * 0.28, C.feet);
			f.position.set(side * w * 0.22, foot * 0.8, 0.02);
			body.add(f);
			feet.push(f);
		}
	}
	// The handle : a rounded block of wood, wider at its foot, a stripe of its grain
	const handle = new THREE.Group();
	handle.position.y = foot + h / 2;
	body.add(handle);
	handle.add(S.box(w, h, d, C.wood, 0.45));
	for (const [x, l] of [[-w * 0.32, h * 0.3], [w * 0.34, h * 0.22]]) {
		const grain = S.box(0.015, l, 0.015, C.grain, 0.4, { flat: true });
		grain.position.set(x, -h * 0.5 + l / 2 + h * 0.06, d / 2 + 0.002);
		grain.userData.noInk = true;
		handle.add(grain);
	}
	S.eyes(THREE, handle, { y: h * 0.12, spread: w * 0.24, face: d / 2 + 0.005, size: Math.min(1, w * 2.6), blush: "#e8a08a" });
	// The ferrule : a band of tin, its rim pinched
	const ferrule = S.box(w * 0.78, Math.max(0.09, h * 0.26), d * 0.78, C.tin, 0.3);
	ferrule.position.y = h / 2 + Math.max(0.09, h * 0.26) / 2 - 0.01;
	handle.add(ferrule);
	const rim = S.box(w * 0.82, 0.022, d * 0.82, C.grain, 0.3);
	rim.position.y = h / 2 + 0.005;
	handle.add(rim);
	// The arms
	const arms = [];
	for (const side of spec.arms ? [-1, 1] : []) {
		const arm = new THREE.Group();
		arm.position.set(side * w / 2, -h * 0.05, 0);
		handle.add(arm);
		arms.push(arm);
		stroke(THREE, S, arm, { points: [[0, 0, 0], [side * 0.08, -0.02, 0.02], [side * 0.15, 0.03, 0.04]], width: 0.04, thick: 0.035, color: C.grain, taper: 0.5 });
		if (spec.arms === "leaf") {
			const leaf = S.blob(0.05, 0.02, 0.08, C.bristle);
			leaf.position.set(side * 0.17, 0.04, 0.05);
			leaf.rotation.z = side * 0.4;
			arm.add(leaf);
		}
	}
	// The tuft of bristles, out of the ferrule
	const tuft = new THREE.Group();
	tuft.position.y = h / 2 + Math.max(0.09, h * 0.26) - 0.02;
	handle.add(tuft);
	const s = spec.size;
	if (spec.tuft === "point") {
		// A round brush : the bristles gathered to a point, a lick bent back at the tip
		stroke(THREE, S, tuft, { points: [[0, 0, 0], [0, s * 0.35, 0], [0, s * 0.7, -s * 0.04], [0, s * 0.95, -s * 0.16], [0, s * 1.05, -s * 0.32]], width: w * 0.8, thick: d * 0.75, color: C.bristle, tip: C.tip, taper: 0.12 });
	} else if (spec.tuft === "fan") {
		// A fan : the bristles spread in a half circle, each a stroke, a bud at its tip
		const n = 7;
		for (let i = 0; i < n; i++) {
			const a = (i / (n - 1) - 0.5) * 1.9;
			const tip = [Math.sin(a) * s, Math.cos(a) * s, -0.02];
			stroke(THREE, S, tuft, { points: [[Math.sin(a) * 0.02, 0, 0], [Math.sin(a) * s * 0.5, Math.cos(a) * s * 0.5, 0], tip], width: 0.07, thick: 0.05, color: C.bristle, tip: C.tip, taper: 0.4 });
			if (i % 2 === 0) {
				const bud = S.blob(0.035, 0.04, 0.035, C.bud);
				bud.position.set(...tip);
				tuft.add(bud);
			}
		}
	} else {
		// A mop : a dome of bristles, the roses on it, their colour running down the bristles
		const dome = S.blob(s, s * 0.75, s * 0.9, C.bristle);
		dome.position.y = s * 0.45;
		tuft.add(dome);
		for (let i = 0; i < 10; i++) {
			const a = i * Math.PI * 2 / 10;
			stroke(THREE, S, tuft, { points: [[Math.sin(a) * s * 0.85, s * 0.25, Math.cos(a) * s * 0.75], [Math.sin(a) * s * 1.02, s * 0.0, Math.cos(a) * s * 0.9], [Math.sin(a) * s * 0.98, -s * 0.12, Math.cos(a) * s * 0.86]], width: 0.06, thick: 0.03, color: C.bristle, tip: C.tip, taper: 0.5 });
		}
		const spots = [[0, 1.12, 0], [0.55, 0.92, 0.35], [-0.55, 0.92, 0.3], [0.1, 0.85, -0.6], [-0.5, 0.78, -0.4], [0.62, 0.7, -0.25]];
		spots.forEach(([x, y, z], i) => {
			const [color, wash] = spec.roses[i % spec.roses.length];
			const rose = new THREE.Group();
			rose.position.set(x * s, y * s, z * s);
			tuft.add(rose);
			rose.add(S.blob(0.09, 0.06, 0.09, wash));
			const heart = S.blob(0.055, 0.05, 0.055, color);
			heart.position.y = 0.025;
			rose.add(heart);
			// (The colour running down)
			if (i % 2 === 1) stroke(THREE, S, tuft, { points: [[x * s * 1.05, y * s - 0.04, z * s * 1.05], [x * s * 1.15, y * s - 0.16, z * s * 1.15], [x * s * 1.17, y * s - 0.3, z * s * 1.17]], width: 0.04, thick: 0.02, color: wash, tip: color, taper: 0.6 });
		});
	}
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			// The hop : the whole brush springs, its tuft swings behind
			const step = stepOf(view);
			handle.position.y = foot + h / 2 + Math.abs(step) * 0.035;
			tuft.rotation.x = -Math.abs(step) * 0.12;
			for (const [i, f] of feet.entries()) f.position.z = 0.02 + (i ? step : -step) * 0.03;
			for (const [i, a] of arms.entries()) a.rotation.x = (i ? step : -step) * 0.3;
			body.rotation.z = step * 0.04;
		},
	};
}
