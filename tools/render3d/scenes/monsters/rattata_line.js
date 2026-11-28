// The rats of the line of Rattata (19 Rattata, 20 Rattatac), in the manner of Cube World : a soft block of a body on four
// stubby legs, a big head ahead of it, big eyes low on the face, the cream muzzle with its two big teeth, round ears, the
// whiskers, the tail. The species give their colours and their parts (scenes 19.js, 20.js)
import { sheet, turn, step as stepOf } from "./common.js";

// "o" : { name, unit, big, fur, furDeep, cream, earInner, eye, scale : the body, tail : "curl" | "long", whiskers :
// { length, count, color, thick }, teeth : height, ears : "round" | "jagged", tuft : the fur on the cheeks }
export function buildRat(THREE, S, options, o) {
	const P = S.PAL;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const k = o.scale ?? 1;

	// The legs : stubby, cream toes ; the diagonal pairs move together
	const legs = [];
	for (const [side, front] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = new THREE.Group();
		const block = S.box(0.11 * k, 0.12 * k, 0.13 * k, o.furDeep, 0.42);
		block.position.y = 0.06 * k;
		leg.add(block);
		const toe = S.box(0.1 * k, 0.05 * k, 0.05 * k, o.cream, 0.4);
		toe.position.set(0, 0.025 * k, 0.065 * k);
		leg.add(toe);
		leg.userData.base = [side * 0.13 * k, 0, (front > 0 ? 0.08 : -0.2) * k];
		leg.position.set(...leg.userData.base);
		body.add(leg);
		legs.push(leg);
	}
	const torso = S.box(0.38 * k, 0.28 * k, 0.46 * k, o.fur, 0.42);
	torso.position.set(0, 0.24 * k, -0.06 * k);
	body.add(torso);
	// The cream belly showing at the chest, under the head
	const chest = S.box(0.26 * k, 0.16 * k, 0.1 * k, o.cream, 0.45);
	chest.position.set(0, 0.17 * k, 0.15 * k);
	body.add(chest);
	if (o.backStripe) {
		// (a darker saddle on the back)
		const saddle = S.box(0.24 * k, 0.03 * k, 0.26 * k, o.furDeep, 0.4, { flat: true });
		saddle.position.set(0, 0.38 * k, -0.1 * k);
		saddle.userData.noInk = true;
		body.add(saddle);
	}

	// The head : big, ahead of the body
	const head = new THREE.Group();
	head.position.set(0, 0.44 * k, 0.17 * k);
	body.add(head);
	const hw = 0.5 * k, hh = 0.42 * k, hd = 0.42 * k;
	head.add(S.box(hw, hh, hd, o.fur, 0.38));
	const face = hd / 2;
	// The cheeks of fur (Rattatac : tufts out at the sides)
	if (o.tuft) {
		for (const side of [-1, 1]) {
			const tuft = S.box(0.12 * k, 0.16 * k, 0.18 * k, o.cream, 0.45);
			tuft.position.set(side * hw * 0.5, -0.07 * k, 0.02 * k);
			tuft.rotation.z = side * 0.5;
			head.add(tuft);
		}
	}
	// The muzzle, the pink nose, the two big teeth
	const muzzle = S.box(0.26 * k, 0.15 * k, 0.12 * k, o.cream, 0.45);
	muzzle.position.set(0, -0.12 * k, face + 0.02 * k);
	head.add(muzzle);
	const nose = S.box(0.06 * k, 0.04 * k, 0.03 * k, "#e2707e", 0.45, { flat: true });
	nose.position.set(0, -0.07 * k, face + 0.085 * k);
	nose.userData.noInk = true;
	head.add(nose);
	const teeth = S.box(0.1 * k, o.teeth * k, 0.04 * k, P.white, 0.3);
	teeth.position.set(0, -0.19 * k - o.teeth * k * 0.5 + 0.03 * k, face + 0.04 * k);
	head.add(teeth);
	const gap = S.box(0.012 * k, o.teeth * k * 0.8, 0.02 * k, "#8a7a6a", 0.2, { flat: true });
	gap.position.set(0, teeth.position.y - o.teeth * k * 0.1, face + 0.062 * k);
	gap.userData.noInk = true;
	head.add(gap);
	// The eyes : big, low and wide (red for Rattata)
	const ey = 0.02 * k, spread = 0.13 * k;
	for (const side of [-1, 1]) {
		const eye = S.box(0.1 * k, 0.13 * k, 0.04, o.eye, 0.45, { flat: true });
		eye.position.set(side * spread, ey, face);
		eye.userData.noInk = true;
		head.add(eye);
		const pupil = S.box(0.05 * k, 0.08 * k, 0.02, P.black, 0.45, { flat: true });
		pupil.position.set(side * spread + side * 0.012 * k, ey - 0.01 * k, face + 0.012);
		pupil.userData.noInk = true;
		if (o.eye !== P.black) head.add(pupil);
		const glint = S.box(0.035 * k, 0.045 * k, 0.02, "#ffffff", 0.45, { flat: true });
		glint.position.set(side * spread - 0.02 * k, ey + 0.035 * k, face + 0.024);
		glint.userData.noInk = true;
		head.add(glint);
	}
	// The whiskers : out of the muzzle, fanned
	const w = o.whiskers;
	for (const side of [-1, 1]) {
		for (let i = 0; i < w.count; i++) {
			const t = w.count === 1 ? 0 : i / (w.count - 1) - 0.5;
			const pivot = new THREE.Group();
			const whisker = S.box(w.length * k, w.thick * k, w.thick * k, w.color, 0.5, w.ink ? {} : { flat: true });
			whisker.position.x = side * w.length * k * 0.5;
			whisker.userData.noInk = !w.ink;
			pivot.add(whisker);
			pivot.position.set(side * 0.1 * k, -0.11 * k, face + 0.05 * k);
			pivot.rotation.z = side * (t * 0.6 + (w.droop ?? 0));
			pivot.rotation.y = side * 0.35;
			head.add(pivot);
		}
	}
	// The ears : round (Rattata) or jagged (Rattatac), cream inside, out and back
	for (const side of [-1, 1]) {
		const ear = new THREE.Group();
		if (o.ears === "jagged") {
			for (const [x, y, s] of [[0, 0.06, 1], [0.05, 0.13, 0.7]]) {
				const lobe = S.box(0.15 * k * s, 0.15 * k * s, 0.06 * k, o.fur, 0.4);
				lobe.position.set(side * x * k, y * k, 0);
				lobe.rotation.z = Math.PI / 4;
				ear.add(lobe);
			}
			const inner = S.box(0.08 * k, 0.08 * k, 0.02 * k, o.earInner, 0.4, { flat: true });
			inner.position.set(0, 0.06 * k, 0.034 * k);
			inner.rotation.z = Math.PI / 4;
			inner.userData.noInk = true;
			ear.add(inner);
		} else {
			const outer = S.box(0.2 * k, 0.22 * k, 0.06 * k, o.fur, 0.48);
			outer.position.y = 0.09 * k;
			ear.add(outer);
			const inner = S.box(0.12 * k, 0.14 * k, 0.02 * k, o.earInner, 0.45, { flat: true });
			inner.position.set(0, 0.085 * k, 0.034 * k);
			inner.userData.noInk = true;
			ear.add(inner);
		}
		ear.position.set(side * 0.19 * k, 0.19 * k, -0.04 * k);
		ear.rotation.z = -side * 0.45;
		ear.rotation.x = -0.15;
		head.add(ear);
	}

	// The tail : a tube along a curve, out of the back
	const tail = new THREE.Group();
	tail.position.set(0, 0.22 * k, -0.27 * k);
	body.add(tail);
	const points = o.tail === "curl"
		// (up behind the back, curled at its end : the spiral of Rattata)
		? [[0, 0, 0], [0, 0.06, -0.12], [0, 0.22, -0.2], [0, 0.4, -0.18], [0, 0.5, -0.08], [0, 0.48, 0.02], [0, 0.4, 0.03], [0, 0.35, -0.04], [0, 0.38, -0.11], [0, 0.44, -0.1]]
		// (long and thin, out behind, its end lifted)
		: [[0, 0, 0], [0, 0.02, -0.12], [0, 0.08, -0.24], [0, 0.2, -0.32], [0, 0.34, -0.34], [0, 0.42, -0.3]];
	const curve = new THREE.CatmullRomCurve3(points.map(([x, y, z]) => new THREE.Vector3(x * k, y * k, z * k)));
	const tube = S.part(new THREE.TubeGeometry(curve, 48, o.tailRadius * k, 8, false), o.tailColor ?? o.fur);
	tail.add(tube);
	const cap = S.blob(o.tailRadius * k, o.tailRadius * k, o.tailRadius * k, o.tailColor ?? o.fur);
	cap.position.copy(curve.getPoint(1));
	tail.add(cap);
	S.ink(root);

	const views = sheet(S, o.name, o.unit, options, o.big);
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// The trot : the diagonal legs together (front left with back right), a small bounce, the tail sways
			const step = stepOf(view);
			for (let i = 0; i < 4; i++) {
				const [x, y, z] = legs[i].userData.base;
				const phase = i === 0 || i === 3 ? 1 : -1;
				legs[i].position.set(x, y + (step * phase > 0 ? 0.03 * k : 0), z + step * phase * 0.06 * k);
			}
			body.position.y = step === 0 ? 0 : 0.03 * k;
			head.rotation.z = -step * 0.05;
			tail.rotation.y = step * 0.25;
		},
	};
}
