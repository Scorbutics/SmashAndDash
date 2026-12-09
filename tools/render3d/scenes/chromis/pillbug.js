// The line of Pastillon (2031 Pastillon, 2032 Pastillard) : a pill bug whose plates are the pans of a box of watercolours, each
// a cake of colour in its white tray ; its head grey, two antennae, little legs under it. The second a big one, its pans
// cracked and worn hollow by the brushes. It scuttles. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { tray, head, leg, crack, pans: [colours] }, k, worn }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildPillbug(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const n = C.pans.length;
	const plates = [];
	const step0 = 0.085 * k;
	for (let i = 0; i < n; i++) {
		const z = (i - (n - 1) / 2) * step0;
		// (The arch : the middle plates the highest, the widest)
		const u = 1 - Math.abs(i - (n - 1) / 2) / ((n - 1) / 2 + 0.5);
		const pw = (0.24 + u * 0.08) * k, ph = (0.07 + u * 0.05) * k;
		const plate = new THREE.Group();
		plate.position.set(0, 0.06 * k + ph * 0.6, -z);
		body.add(plate);
		plate.add(S.blob(pw / 2, ph, step0 * 0.62, C.tray));
		const pan = S.blob(pw * 0.38, ph * 0.5, step0 * 0.42, C.pans[i]);
		pan.position.y = ph * 0.62;
		plate.add(pan);
		if (spec.worn) {
			// A hollow worn in the cake, a crack across it
			const hollow = S.blob(pw * 0.18, ph * 0.12, step0 * 0.2, C.tray, { flat: true });
			hollow.position.y = ph * 1.08;
			hollow.userData.noInk = true;
			plate.add(hollow);
			if (i % 2 === 0) {
				const crack = S.box(pw * 0.5, 0.006, 0.01, C.crack, 0.3, { flat: true });
				crack.position.set(0.02, ph * 1.0, 0.01);
				crack.rotation.y = 0.5;
				crack.userData.noInk = true;
				plate.add(crack);
			}
		}
		plates.push(plate);
	}
	// The head : under the front plate, grey, its eyes, its antennae
	const head = new THREE.Group();
	head.position.set(0, 0.09 * k, ((n - 1) / 2) * step0 + 0.07 * k);
	body.add(head);
	head.add(S.box(0.18 * k, 0.12 * k, 0.1 * k, C.head, 0.45));
	S.eyes(THREE, head, { y: 0.0, spread: 0.045 * k, face: 0.05 * k + 0.003, size: 0.7 * k, blush: "#e8a0a0" });
	for (const side of [-1, 1]) {
		stroke(THREE, S, head, { points: [[side * 0.04 * k, 0.05 * k, 0.03 * k], [side * 0.1 * k, 0.1 * k, 0.1 * k], [side * 0.15 * k, 0.08 * k, 0.17 * k]], width: 0.016 * k, thick: 0.016 * k, color: C.leg, taper: 0.6 });
	}
	// The legs : seven pairs, short
	const legs = [];
	for (let i = 0; i < 7; i++) {
		for (const side of [-1, 1]) {
			const leg = S.box(0.025 * k, 0.06 * k, 0.025 * k, C.leg, 0.4);
			leg.position.set(side * 0.1 * k, 0.03 * k, (i - 3) * step0 * 0.75);
			body.add(leg);
			legs.push(leg);
		}
	}
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs.forEach((leg, i) => { leg.rotation.x = ((Math.floor(i / 2) + i) % 2 ? step : -step) * 0.4; });
			plates.forEach((p, i) => { p.position.y = p.position.y; p.rotation.x = Math.sin(i + step) * 0.02 * Math.abs(step); });
			head.rotation.y = step * 0.1;
		},
	};
}
