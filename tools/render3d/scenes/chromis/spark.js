// The line of Crépitin (2006 Crépitin, 2007 Crépitonnerre) : the static of the storms. The first a round puff, paper white,
// bristling with sparks (yellow zigzags, ink at their tips) ; the second a small storm cloud on legs (puffs of grey blue), its
// horns and its tail zigzags. It bounces. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { body, puff, feet, spark }, body: [r, y], puffs: [[x, y, z, r]], sparks: [{ at, direction, size, width }],
//   feet, eyes, arms }
import { turn, step as stepOf, spark } from "./parts.js";

export function buildSpark(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const [r, y] = spec.body;

	const feet = [];
	for (const side of [-1, 1]) {
		const foot = S.blob(spec.feet * 1.1, spec.feet * 0.7, spec.feet * 1.3, C.feet);
		foot.position.set(side * r * 0.38, spec.feet * 0.6, 0.03);
		body.add(foot);
		feet.push(foot);
	}
	const puff = new THREE.Group();
	puff.position.y = y;
	body.add(puff);
	puff.add(S.blob(r, r * 0.92, r * 0.95, C.body));
	for (const [px, py, pz, pr] of spec.puffs ?? []) {
		const p = S.blob(pr, pr * 0.9, pr, C.puff ?? C.body);
		p.position.set(px, py, pz);
		puff.add(p);
	}
	const sparks = new THREE.Group();
	puff.add(sparks);
	for (const s of spec.sparks) spark(THREE, S, sparks, { ...s, color: C.spark });
	const arms = [];
	for (const side of spec.arms ? [-1, 1] : []) {
		const arm = S.blob(0.06, 0.1, 0.06, C.puff ?? C.body);
		arm.position.set(side * r * 0.95, -r * 0.1, 0.05);
		arm.rotation.z = side * 0.5;
		puff.add(arm);
		arms.push(arm);
	}
	const e = spec.eyes ?? {};
	S.eyes(THREE, puff, { y: e.y ?? 0.02, spread: e.spread ?? r * 0.4, face: r * 0.93, size: e.size ?? 1.0, blush: e.blush ?? null });
	S.ink(root);

	return {
		root,
		pose(view) {
			turn(S, root, view);
			// The bounce : up off its feet, squashed as it lands ; its sparks crackle (they turn)
			const step = stepOf(view);
			const up = step === 0 ? 0 : (step > 0 ? 0.06 : 0.02);
			puff.position.y = y + up;
			puff.scale.set(1 + (step < 0 ? 0.05 : 0), 1 - (step < 0 ? 0.06 : 0), 1);
			feet[0].position.z = 0.03 + step * 0.03;
			feet[1].position.z = 0.03 - step * 0.03;
			sparks.rotation.y = step * 0.15;
			for (const [i, arm] of arms.entries()) arm.rotation.x = (i === 0 ? 1 : -1) * step * 0.4;
		},
	};
}
