// The line of Cinabrin (2068 Cinabrin, 2069 Sceaulin, 2070 Sigillaire) : a seal of carved stone, its square foot inked with
// cinnabar paste. The first a small stamp that hops, a knob for a head, two little horns ; the second a tall seal whose handle
// became a beast crouched on it, a curl of tail. (The third walks : 2070.js.) (Not a scene : the pipeline renders the numbered
// ones.)
//   spec : { colors: { stone, dark, paste, horn, mark }, k, beast }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildSeal(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// The foot : square, its face red with paste
	const paste = S.box(0.24 * k, 0.03 * k, 0.24 * k, C.paste, 0.2);
	paste.position.y = 0.015 * k;
	body.add(paste);
	const foot = S.box(0.24 * k, 0.08 * k, 0.24 * k, C.stone, 0.2);
	foot.position.y = 0.07 * k;
	body.add(foot);
	// The pillar
	const pillar = S.box(0.18 * k, (spec.beast ? 0.16 : 0.2) * k, 0.18 * k, C.stone, 0.25);
	pillar.position.y = (spec.beast ? 0.19 : 0.21) * k;
	body.add(pillar);
	const ring = S.box(0.2 * k, 0.025 * k, 0.2 * k, C.dark, 0.3);
	ring.position.y = 0.115 * k;
	body.add(ring);
	let head;
	if (!spec.beast) {
		// A knob for a head, the face on the pillar
		head = S.blob(0.1 * k, 0.07 * k, 0.1 * k, C.stone);
		head.position.y = 0.33 * k;
		body.add(head);
		S.eyes(THREE, body, { y: 0.22 * k, spread: 0.045 * k, face: 0.091 * k, size: 0.7 * k, blush: "#f09080" });
		for (const side of [-1, 1]) {
			const horn = S.part(new THREE.ConeGeometry(0.018 * k, 0.06 * k, 6), C.horn);
			horn.position.set(side * 0.05 * k, 0.4 * k, -0.01 * k);
			horn.rotation.z = -side * 0.4;
			body.add(horn);
		}
		stroke(THREE, S, body, { points: [[0, 0.17 * k, -0.09 * k], [0, 0.15 * k, -0.15 * k], [0, 0.2 * k, -0.19 * k], [0, 0.25 * k, -0.16 * k]], width: 0.035 * k, thick: 0.035 * k, color: C.stone, tip: C.paste, taper: 0.4 });
	} else {
		// The beast crouched on the handle : its body, its paws over the edge, its head with horns and a curl of mane
		head = new THREE.Group();
		head.position.y = 0.27 * k;
		body.add(head);
		head.add(S.box(0.2 * k, 0.1 * k, 0.22 * k, C.stone, 0.4));
		for (const side of [-1, 1]) {
			const paw = S.box(0.05 * k, 0.04 * k, 0.05 * k, C.stone, 0.4);
			paw.position.set(side * 0.06 * k, -0.04 * k, 0.11 * k);
			head.add(paw);
		}
		const face = new THREE.Group();
		face.position.set(0, 0.11 * k, 0.07 * k);
		head.add(face);
		face.add(S.box(0.16 * k, 0.13 * k, 0.13 * k, C.stone, 0.4));
		const snout = S.box(0.09 * k, 0.05 * k, 0.05 * k, C.dark, 0.4);
		snout.position.set(0, -0.035 * k, 0.07 * k);
		face.add(snout);
		S.eyes(THREE, face, { y: 0.015 * k, spread: 0.04 * k, face: 0.066 * k, size: 0.65 * k, blush: "#f09080" });
		for (const side of [-1, 1]) {
			const horn = S.part(new THREE.ConeGeometry(0.02 * k, 0.08 * k, 6), C.horn);
			horn.position.set(side * 0.05 * k, 0.09 * k, -0.03 * k);
			horn.rotation.x = -0.4;
			horn.rotation.z = -side * 0.3;
			face.add(horn);
			const curl = S.blob(0.035 * k, 0.035 * k, 0.03 * k, C.dark);
			curl.position.set(side * 0.08 * k, -0.01 * k, -0.04 * k);
			face.add(curl);
		}
		stroke(THREE, S, head, { points: [[0, 0.02 * k, -0.11 * k], [0, 0.07 * k, -0.15 * k], [0, 0.13 * k, -0.13 * k], [0, 0.14 * k, -0.08 * k]], width: 0.045 * k, thick: 0.045 * k, color: C.stone, tip: C.dark, taper: 0.4 });
	}
	// The mark on its front : a square seal of gold, a cross in it
	const mark = S.box(0.07 * k, 0.07 * k, 0.006, C.mark, 0.2, { flat: true });
	mark.position.set(0, 0.07 * k, 0.123 * k);
	body.add(mark);
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			body.position.y = Math.abs(step) * 0.06 * k;
			body.rotation.x = -step * 0.06;
		},
	};
}
