// The line of Fusinet (2001 Fusinet, 2002 Fusaigle, 2003 Sanguaigle) : a bird drawn in charcoal. A round body, the pale
// belly, a dark cap down to its eyes (no mark behind them), a short black beak, wings of hatched charcoal (their bars), and
// its sign : the tail, a single brush stroke that sweeps back and curls up (more strokes as it grows, its crest too) ; the last
// one takes the red chalk (sanguine). It hops, flapping. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { body, belly, cap, wing, bar, beak, feet, stroke, tip }, body: [w, h, d, y], head: [w, h, d, y, z],
//   leg, wing: [h, d, y], bars, tails: [{ points, width, color, tip }], crest: [{ points, width, color, tip }], flap, eyes,
//   spread : the wings held open a little (the big one) }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildSparrow(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const [bw, bh, bd, by] = spec.body;

	// The feet : thin, dark, three toes
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		const leg = S.box(0.05, spec.leg, 0.05, C.feet, 0.4);
		leg.position.y = spec.leg / 2;
		foot.add(leg);
		for (const angle of [-0.5, 0, 0.5]) {
			const toe = S.box(0.035, 0.035, 0.11, C.feet, 0.4);
			toe.position.set(Math.sin(angle) * 0.035, 0.018, 0.035 + Math.cos(angle) * 0.02);
			toe.rotation.y = angle;
			foot.add(toe);
		}
		foot.position.set(side * bw * 0.2, 0, 0.0);
		body.add(foot);
		feet.push(foot);
	}
	// The body : round, the pale belly low on it
	const torso = new THREE.Group();
	torso.position.y = by;
	body.add(torso);
	torso.add(S.blob(bw / 2, bh / 2, bd / 2, C.body));
	const belly = S.blob(bw * 0.34, bh * 0.34, bd * 0.2, C.belly);
	belly.position.set(0, -bh * 0.1, bd * 0.36);
	torso.add(belly);
	// The wings : hatched (dark bars across them), folded down its sides
	const [wh, wd, wy] = spec.wing;
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		// (A soft leaf of a wing along the body, its tip back)
		const blade = S.blob(0.035, wh / 2, wd / 2, C.wing);
		blade.position.set(side * 0.005, -wh / 2 + 0.05, -0.04);
		blade.rotation.x = 0.35;
		wing.add(blade);
		// (Its hatching : thin strokes of charcoal across it)
		for (let k = 0; k < (spec.bars ?? 3); k++) {
			const bar = S.box(0.012, 0.016, wd * 0.62, C.bar, 0.3, { flat: true });
			bar.position.set(side * 0.034, -0.04 - k * wh * 0.22, -0.05 - k * 0.02);
			bar.rotation.x = 0.35;
			bar.userData.noInk = true;
			wing.add(bar);
		}
		wing.position.set(side * (bw / 2 - 0.035), wy, 0);
		body.add(wing);
		wings.push(wing);
	}
	// The tail : its strokes, from the back of the body
	const tail = new THREE.Group();
	tail.position.set(0, by + bh * 0.05, -bd * 0.38);
	for (const t of spec.tails) stroke(THREE, S, tail, { ...t, thick: t.thick ?? t.width * 0.3 });
	body.add(tail);
	// The head : round, the cap of the colour of the stroke down to the eyes, the short beak
	const [hw, hh, hd, hy, hz] = spec.head;
	const head = new THREE.Group();
	head.position.set(0, hy, hz);
	body.add(head);
	head.add(S.blob(hw / 2, hh / 2, hd / 2, C.body));
	const cap = S.blob(hw * 0.47, hh * 0.24, hd * 0.47, C.cap);
	cap.position.set(0, hh * 0.3, -hd * 0.06);
	head.add(cap);
	const cheeks = S.blob(hw * 0.4, hh * 0.24, hd * 0.12, C.belly);
	cheeks.position.set(0, -hh * 0.16, hd * 0.4);
	head.add(cheeks);
	const e = spec.eyes ?? {};
	const eyeY = e.y ?? 0.0;
	S.eyes(THREE, head, { y: eyeY, spread: e.spread ?? hw * 0.24, face: hd / 2 - 0.01, size: e.size ?? 0.85, blush: null });
	const beak = S.box(0.07, 0.05, 0.09, C.beak, 0.4);
	beak.position.set(0, eyeY - 0.08, hd / 2 + 0.02);
	beak.rotation.x = 0.25;
	head.add(beak);
	const crest = new THREE.Group();
	crest.position.set(0, hh * 0.42, -hd * 0.05);
	for (const c of spec.crest ?? []) stroke(THREE, S, crest, { ...c, thick: c.width * 0.5 });
	head.add(crest);
	S.ink(root);

	const spread = spec.spread ?? 0;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			const hop = step === 0 ? 0 : 1;
			feet[0].position.z = step * 0.045;
			feet[1].position.z = -step * 0.045;
			torso.scale.set(1 + hop * 0.04, 1 - hop * 0.05, 1);
			for (const [i, wing] of wings.entries()) {
				const side = i === 0 ? -1 : 1;
				wing.rotation.z = side * (spread + hop * (spec.flap ?? 1.0) * (step > 0 ? 1 : 0.7));
				wing.rotation.x = -hop * 0.15;
			}
			tail.rotation.x = -hop * 0.18;
			head.position.y = spec.head[3] - hop * 0.02;
			head.rotation.z = -step * 0.05;
		},
	};
}
