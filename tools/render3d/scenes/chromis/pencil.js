// The line of Crayonnet (2029 Crayonnet, 2030 Graphiphasme) : a stick insect whose body is a pencil. Its body the painted wood,
// its head the sharpened end (the bare wood, the lead its nose), its tail the eraser in its band of tin ; six legs of thin
// pencil lines, two antennae. The second a long pencil on tall legs, the lines it draws trailing behind it. It walks on its
// thin legs. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { paint, wood, lead, tin, eraser, leg }, length, width, legs, lines }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildPencil(THREE, S, spec) {
	const C = spec.colors;
	const L = spec.length, w = spec.width, H = spec.legs;
	const root = new THREE.Group();
	const body = new THREE.Group();
	body.position.y = H;
	root.add(body);
	// The painted wood, its six faces : a long box, a darker stripe on its side
	body.add(S.box(w, w, L, C.paint, 0.25));
	for (const side of [-1, 1]) {
		const facet = S.box(0.01, w * 0.3, L * 0.98, C.facet ?? C.paint, 0.3, { flat: true });
		facet.position.set(side * w / 2, w * 0.18, 0);
		facet.userData.noInk = true;
		body.add(facet);
	}
	// The sharpened end : bare wood to the lead
	const head = new THREE.Group();
	head.position.z = L / 2;
	body.add(head);
	stroke(THREE, S, head, { points: [[0, 0, -0.01], [0, 0, w * 0.8], [0, 0, w * 1.5]], width: w * 0.95, thick: w * 0.95, color: C.wood, tip: C.wood, taper: 0.3 });
	const lead = S.blob(w * 0.16, w * 0.16, w * 0.3, C.lead);
	lead.position.z = w * 1.6;
	head.add(lead);
	S.eyes(THREE, head, { y: w * 0.1, spread: w * 0.3, face: w * 0.55, size: Math.min(0.75, w * 5), blush: null });
	for (const side of [-1, 1]) {
		stroke(THREE, S, head, { points: [[side * w * 0.2, w * 0.4, w * 0.2], [side * w * 0.6, w * 1.4, w * 0.5], [side * w * 1.1, w * 2.0, w * 0.3]], width: 0.015, thick: 0.015, color: C.leg, taper: 0.6 });
	}
	// The tail : the band of tin, the eraser
	const tin = S.box(w * 1.06, w * 1.06, w * 0.5, C.tin, 0.3);
	tin.position.z = -L / 2 - w * 0.2;
	body.add(tin);
	const eraser = S.box(w * 0.96, w * 0.96, w * 0.55, C.eraser, 0.4);
	eraser.position.z = -L / 2 - w * 0.7;
	body.add(eraser);
	// Six legs : thin lines, out, up at the knee, down to the ground
	const legs = [];
	for (const z of [L * 0.3, 0, -L * 0.3]) {
		for (const side of [-1, 1]) {
			const leg = new THREE.Group();
			leg.position.set(side * w / 2, 0, z);
			body.add(leg);
			stroke(THREE, S, leg, { points: [[0, 0, 0], [side * H * 0.7, H * 0.35, 0], [side * H * 0.95, -H * 0.98, z * 0.08]], width: 0.018, thick: 0.018, color: C.leg, taper: 0.7 });
			legs.push({ leg, side, z });
		}
	}
	// The lines it draws, trailing on the ground behind it
	for (const [x, l] of spec.lines ?? []) {
		const line = S.box(0.012, 0.004, l, C.lead, 0.3, { flat: true });
		line.position.set(x, 0.003, -L / 2 - l / 2 - 0.05);
		line.userData.noInk = true;
		root.add(line);
	}
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs.forEach(({ leg, side, z }, i) => { leg.rotation.y = ((i % 2) ^ (z > 0 ? 1 : 0) ? step : -step) * 0.3; });
			body.position.y = H + Math.abs(step) * 0.01;
			head.rotation.y = step * 0.08;
		},
	};
}
