// The line of Girouet (3308 Girouet, 3309 Girouard) : the weathercocks the smiths of the Forges hammer for their roofs. The first a
// chick of wrought iron : its body and head of dark iron, its comb and beak gilded, catching the first light ; its tail a flat vane,
// an arrow's feathers cut in it, that turns to the wind. The second a cockerel standing on its arrow (a rod under its belly, gilded
// point before it, feathers behind) : its tail three scrolls of iron curling up, the cross of the winds round its legs (four arms,
// a plate at the end of each) ; its comb a crown of gold.
// Kept apart from the birds of the base (Fusinet's line, of charcoal and feathers ; Cervolant, a kite) : iron cut flat, it turns more
// than it flies ; never armour on a bird of prey.
// (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { iron, dark, gold, shine, plate }, kind: "chick" | "cock", k (its size) }
import { turn, step as stepOf, stroke, curve } from "/scenes/chromis/parts.js";

export function buildVane(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const big = spec.kind === "cock";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	const legH = (big ? 0.2 : 0.09) * k;
	// The legs : thin iron, a foot of three toes
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * (big ? 0.06 : 0.045) * k, legH, 0);
		body.add(leg);
		const shin = S.box((big ? 0.035 : 0.03) * k, legH, (big ? 0.035 : 0.03) * k, C.dark, 0.3);
		shin.position.y = -legH / 2;
		leg.add(shin);
		const foot = S.box((big ? 0.07 : 0.05) * k, 0.025 * k, (big ? 0.09 : 0.07) * k, C.dark, 0.3);
		foot.position.set(0, -legH + 0.012 * k, 0.02 * k);
		leg.add(foot);
		legs.push(leg);
	}
	// The body : a breast of iron, the head before and above it
	const bw = (big ? 0.2 : 0.16) * k, bh = (big ? 0.2 : 0.15) * k, bd = (big ? 0.26 : 0.18) * k;
	const torso = new THREE.Group();
	torso.position.y = legH + bh / 2 - 0.01 * k;
	body.add(torso);
	torso.add(S.box(bw, bh, bd, C.iron, 0.45));
	// Its wings, flat plates on its sides, gilded at their edge
	for (const side of [-1, 1]) {
		const wing = S.box(0.025 * k, bh * 0.7, bd * 0.7, C.dark, 0.35);
		wing.position.set(side * (bw / 2 + 0.01 * k), 0, -0.01 * k);
		torso.add(wing);
		const edge = S.box(0.027 * k, 0.025 * k, bd * 0.6, C.gold, 0.3);
		edge.position.set(side * (bw / 2 + 0.012 * k), -bh * 0.33, -0.015 * k);
		torso.add(edge);
	}
	const hw = (big ? 0.19 : 0.16) * k, hh = (big ? 0.18 : 0.15) * k, hd = (big ? 0.16 : 0.14) * k;
	const head = new THREE.Group();
	head.position.set(0, bh / 2 + hh / 2 - 0.02 * k, bd / 2 - hd / 2 + 0.02 * k);
	torso.add(head);
	head.add(S.box(hw, hh, hd, C.iron, 0.45));
	const beak = S.box(0.05 * k, 0.04 * k, 0.06 * k, C.gold, 0.35);
	beak.position.set(0, -hh * 0.12, hd / 2 + 0.025 * k);
	head.add(beak);
	// Its comb : gilded teeth along the top of its head (a crown on the cockerel)
	const teeth = big ? 4 : 3;
	for (let i = 0; i < teeth; i++) {
		const t = S.box(0.04 * k, (big ? 0.07 : 0.05) * k * (i === 1 || i === 2 ? 1.2 : 1), 0.04 * k, C.gold, 0.35);
		t.position.set(0, hh / 2 + 0.02 * k, (i - (teeth - 1) / 2) * 0.04 * k);
		head.add(t);
	}
	const shine = S.box(0.02 * k, 0.025 * k, 0.025 * k, C.shine, 0.3);
	shine.position.set(0.012 * k, hh / 2 + (big ? 0.06 : 0.045) * k, 0);
	shine.userData.noInk = true;
	head.add(shine);
	if (big) {
		const wattle = S.box(0.04 * k, 0.06 * k, 0.03 * k, C.gold, 0.4);
		wattle.position.set(0, -hh * 0.45, hd / 2 + 0.005 * k);
		head.add(wattle);
	}
	// The tail : it turns to the wind
	const tail = new THREE.Group();
	tail.position.set(0, bh * 0.1, -bd / 2);
	torso.add(tail);
	if (big) {
		// Three scrolls of iron curling up and back, gilded at their tips
		// (Sickles : up first, then arching back and down)
		for (const [x, up, len] of [[-0.045, 1.4, 0.26], [-0.02, 1.8, 0.33], [0, 2.2, 0.38], [0.02, 1.8, 0.33], [0.045, 1.4, 0.26]]) {
			stroke(THREE, S, tail, { points: curve([x * k, 0, 0], [x * 2, up, -1], -0.42, len * k, 7), width: 0.045 * k, thick: 0.03 * k, color: C.dark, tip: C.gold, taper: 0.6 });
		}
	} else {
		// A flat vane, an arrow's feathers cut in it
		const vane = S.box(0.025 * k, 0.15 * k, 0.12 * k, C.dark, 0.3);
		vane.position.set(0, 0.06 * k, -0.05 * k);
		vane.rotation.x = -0.35;
		tail.add(vane);
		for (const y of [0.02, 0.08]) {
			const notch = S.box(0.027 * k, 0.02 * k, 0.1 * k, C.gold, 0.25);
			notch.position.set(0, y * k + 0.02 * k, -0.06 * k);
			notch.rotation.x = -0.35;
			tail.add(notch);
		}
	}
	let rose = null;
	if (big) {
		// The arrow under its belly : its gilded point before it, its feathers behind
		const arrow = new THREE.Group();
		arrow.position.y = legH + 0.005 * k;
		body.add(arrow);
		const rod = S.box(0.025 * k, 0.025 * k, 0.56 * k, C.dark, 0.3);
		arrow.add(rod);
		const point = S.part(new THREE.ConeGeometry(0.04 * k, 0.08 * k, 4), C.gold);
		point.rotation.x = Math.PI / 2;
		point.position.z = 0.3 * k;
		arrow.add(point);
		const fletch = S.box(0.02 * k, 0.08 * k, 0.08 * k, C.gold, 0.3);
		fletch.position.z = -0.27 * k;
		arrow.add(fletch);
		// The cross of the winds round its legs : four arms, a plate at each end
		rose = new THREE.Group();
		rose.position.y = legH * 0.35;
		body.add(rose);
		for (let i = 0; i < 4; i++) {
			const a = i * Math.PI / 2 + Math.PI / 4;
			const arm = S.box(0.02 * k, 0.02 * k, 0.2 * k, C.dark, 0.3);
			arm.position.set(Math.sin(a) * 0.1 * k, 0, Math.cos(a) * 0.1 * k);
			arm.rotation.y = a;
			rose.add(arm);
			const plate = S.box(0.05 * k, 0.05 * k, 0.015 * k, C.plate, 0.3);
			plate.position.set(Math.sin(a) * 0.21 * k, 0, Math.cos(a) * 0.21 * k);
			plate.rotation.y = a;
			rose.add(plate);
		}
	}
	S.eyes(THREE, head, { y: -0.005 * k, spread: (big ? 0.055 : 0.045) * k, face: hd / 2 + 0.003, size: (big ? 0.85 : 0.75) * k, blush: null });
	S.ink(root);
	const torsoY = torso.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			// (A strut : the legs, the breast bobbing, the tail turning a little to the wind, the cross turning)
			legs[0].rotation.x = step * 0.45;
			legs[1].rotation.x = -step * 0.45;
			torso.position.y = torsoY + Math.abs(step) * 0.012 * k;
			head.rotation.x = -Math.abs(step) * 0.08;
			tail.rotation.y = step * 0.25;
			if (rose) rose.rotation.y = step * 0.3;
		},
	};
}
