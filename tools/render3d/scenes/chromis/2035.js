// Vertigris (Venin / Vent) : a weathervane cockerel of copper gone green with verdigris, a flat cut-out shape, thick, spots of
// the copper still showing ; the arrow of the weathervane through its body, its comb and its fanned tail sheets of metal. It
// never evolves. It struts
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { patina: "#5aaa90", dark: "#3a7a66", copper: "#c0743a", comb: "#4a9a7e", beak: "#d8a040", arrow: "#2a2e30", leg: "#3a7a66" };
	const root = new THREE.Group();
	const body = new THREE.Group();
	body.position.y = 0.2;
	root.add(body);
	// A cut-out of sheet copper : flat on its sides, thick
	const t = 0.1;
	const torso = S.box(t, 0.2, 0.3, C.patina, 0.35);
	torso.position.set(0, 0.06, 0);
	body.add(torso);
	const breast = S.blob(t * 0.55, 0.12, 0.1, C.patina);
	breast.position.set(0, 0.04, 0.14);
	body.add(breast);
	const neck = S.box(t, 0.16, 0.1, C.patina, 0.35);
	neck.position.set(0, 0.2, 0.11);
	neck.rotation.x = -0.25;
	body.add(neck);
	const head = new THREE.Group();
	head.position.set(0, 0.3, 0.14);
	body.add(head);
	head.add(S.box(t * 1.1, 0.13, 0.13, C.patina, 0.4));
	const beak = S.box(0.04, 0.035, 0.07, C.beak, 0.35);
	beak.position.set(0, -0.01, 0.09);
	head.add(beak);
	for (let i = 0; i < 3; i++) {
		const comb = S.blob(0.02, 0.04, 0.025, C.comb);
		comb.position.set(0, 0.08 + (i === 1 ? 0.01 : 0), -0.03 + i * 0.035);
		head.add(comb);
	}
	const wattle = S.blob(0.015, 0.03, 0.02, C.comb);
	wattle.position.set(0, -0.07, 0.05);
	head.add(wattle);
	for (const side of [-1, 1]) {
		const eye = S.box(0.01, 0.045, 0.03, "#1b1712", 0.4, { flat: true });
		eye.position.set(side * t * 0.56, 0.015, 0.02);
		eye.userData.noInk = true;
		head.add(eye);
		const glint = S.box(0.012, 0.015, 0.012, "#ffffff", 0.4, { flat: true });
		glint.position.set(side * t * 0.57, 0.03, 0.025);
		glint.userData.noInk = true;
		head.add(glint);
	}
	// The tail : sheets of metal fanned up and back
	const tail = new THREE.Group();
	tail.position.set(0, 0.1, -0.14);
	body.add(tail);
	for (let i = 0; i < 4; i++) {
		const a = -0.3 - i * 0.35;
		stroke(THREE, S, tail, { points: [[0, 0, 0], [0, Math.cos(a) * 0.12 + 0.04, Math.sin(a) * 0.12], [0, Math.cos(a) * 0.22 + 0.06, Math.sin(a) * 0.2 - 0.02]], width: 0.06, thick: t * 0.6, color: i % 2 ? C.dark : C.patina, taper: 0.5 });
	}
	// The copper showing through the verdigris
	for (const [y, z, r] of [[0.1, 0.05, 0.03], [0.0, -0.08, 0.025], [0.14, -0.05, 0.02]]) {
		for (const side of [-1, 1]) {
			const spot = S.blob(0.005, r, r * 1.3, C.copper, { flat: true });
			spot.position.set(side * t * 0.5, y, z);
			spot.userData.noInk = true;
			body.add(spot);
		}
	}
	// The arrow of the weathervane through it, fore and aft
	const arrow = S.box(0.025, 0.025, 0.56, C.arrow, 0.3);
	arrow.position.set(0, -0.05, 0.02);
	body.add(arrow);
	const head2 = S.box(0.025, 0.07, 0.07, C.arrow, 0.3);
	head2.position.set(0, -0.05, 0.31);
	head2.rotation.x = Math.PI / 4;
	body.add(head2);
	const feather = S.box(0.02, 0.1, 0.08, C.arrow, 0.3);
	feather.position.set(0, -0.05, -0.27);
	body.add(feather);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.03, -0.04, 0.0);
		body.add(leg);
		stroke(THREE, S, leg, { points: [[0, 0, 0], [0, -0.08, 0.02], [0, -0.155, 0.0]], width: 0.025, thick: 0.025, color: C.leg, taper: 0.8 });
		const foot = S.box(0.04, 0.015, 0.07, C.leg, 0.3);
		foot.position.set(0, -0.155, 0.02);
		leg.add(foot);
		legs.push(leg);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "vertigris", 40, options, { span: 1.4, y: 0.32 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs[0].rotation.x = step * 0.4;
			legs[1].rotation.x = -step * 0.4;
			head.position.z = 0.14 + Math.abs(step) * 0.02;
			body.position.y = 0.2 + Math.abs(step) * 0.01;
		},
	};
}
