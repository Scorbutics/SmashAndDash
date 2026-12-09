// Compassier (Essaim / Force) : a beetle, glossy deep blue, whose horns are the two legs of a drawing compass on its hinge, a
// needle and a lead ; six strong legs. It walks heavily
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { shell: "#2a3a6a", gloss: "#6a80b8", under: "#1e2440", metal: "#c0c4cc", hinge: "#8a8e98", lead: "#3a3a3e", leg: "#1e2440" };
	const root = new THREE.Group();
	const body = new THREE.Group();
	body.position.y = 0.16;
	root.add(body);
	// The wing cases : two halves, the line between them, a gloss
	for (const side of [-1, 1]) {
		const half = S.blob(0.15, 0.13, 0.25, C.shell);
		half.position.set(side * 0.075, 0.04, -0.06);
		body.add(half);
		const gloss = S.box(0.03, 0.01, 0.16, C.gloss, 0.4, { flat: true });
		gloss.position.set(side * 0.1, 0.165, -0.06);
		gloss.userData.noInk = true;
		body.add(gloss);
	}
	const thorax = S.box(0.26, 0.15, 0.14, C.shell, 0.45);
	thorax.position.set(0, 0.02, 0.17);
	body.add(thorax);
	const head = new THREE.Group();
	head.position.set(0, 0.0, 0.28);
	body.add(head);
	head.add(S.box(0.2, 0.14, 0.12, C.under, 0.45));
	S.eyes(THREE, head, { y: 0.0, spread: 0.055, face: 0.062, size: 0.75, blush: null });
	// The compass : standing on the head, its hinge high, its two legs down and forward, a needle and a lead
	const compass = new THREE.Group();
	compass.position.set(0, 0.07, 0.0);
	head.add(compass);
	const top = [0, 0.2, 0.04];
	const hinge = S.blob(0.04, 0.04, 0.04, C.hinge);
	hinge.position.set(...top);
	compass.add(hinge);
	const knob = S.box(0.03, 0.06, 0.03, C.hinge, 0.4);
	knob.position.set(top[0], top[1] + 0.06, top[2]);
	compass.add(knob);
	for (const side of [-1, 1]) {
		stroke(THREE, S, compass, { points: [top, [side * 0.06, 0.1, 0.12], [side * 0.11, 0.0, 0.2]], width: 0.04, thick: 0.035, color: C.metal, taper: 0.6 });
		const point = S.blob(0.016, 0.03, 0.016, side < 0 ? C.metal : C.lead);
		point.position.set(side * 0.115, -0.02, 0.205);
		compass.add(point);
	}
	const legs = [];
	for (const z of [0.15, 0.0, -0.15]) {
		for (const side of [-1, 1]) {
			const leg = new THREE.Group();
			leg.position.set(side * 0.12, -0.02, z);
			body.add(leg);
			stroke(THREE, S, leg, { points: [[0, 0, 0], [side * 0.1, 0.02, 0], [side * 0.15, -0.15, z * 0.2]], width: 0.035, thick: 0.035, color: C.leg, taper: 0.6 });
			legs.push({ leg, side, z });
		}
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "compassier", 40, options, { span: 1.3, y: 0.25 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs.forEach(({ leg }, i) => { leg.rotation.y = (i % 2 ? step : -step) * 0.3; });
			body.position.y = 0.16 + Math.abs(step) * 0.01;
			compass.rotation.y = step * 0.12;
		},
	};
}
