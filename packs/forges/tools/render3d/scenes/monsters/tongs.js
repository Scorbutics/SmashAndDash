// The line of Tenaillon (3306 Tenaillon, 3307 Tenaillard) : the tongs of the Forges, stood on their reins. The reins its two long
// legs, hooked at their ends, its feet ; the rivet where they cross its round iron face ; the short jaws above it its two horns,
// that clack. The second a farrier's pair : leather wrapped on its thighs, a ring at its knees, a bar glowing in its jaws over its
// head. It walks scissoring, a stilt at a time.
// Kept apart from the tools of the base (drawing, not gripping) and from any crab or claw of a beast : a tool of iron, its face the
// rivet, its jaws above it.
// (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { iron, dark, rivet, leather, hot, glow }, kind: "tongs" | "farrier", k (its size) }
import { turn, step as stepOf, stroke } from "/scenes/chromis/parts.js";

export function buildTongs(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const big = spec.kind === "farrier";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legLength = (big ? 0.32 : 0.17) * k;
	const headW = (big ? 0.3 : 0.26) * k, headH = (big ? 0.25 : 0.22) * k, headD = (big ? 0.2 : 0.18) * k;
	const hipY = legLength + 0.02 * k;
	// The legs : each a rein from the hip down to its hooked foot, a group turning at the hip
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.03 * k, hipY, 0);
		body.add(leg);
		const foot = [side * 0.07 * k, -legLength, 0];
		stroke(THREE, S, leg, { points: [[0, 0, 0], [side * 0.04 * k, -legLength * 0.5, 0], foot], width: (big ? 0.06 : 0.05) * k, thick: (big ? 0.05 : 0.045) * k, color: C.iron, tip: C.dark, taper: 0.8 });
		const hook = S.box((big ? 0.07 : 0.06) * k, 0.035 * k, (big ? 0.1 : 0.085) * k, C.dark, 0.4);
		hook.position.set(foot[0], foot[1] + 0.018 * k, 0.025 * k);
		leg.add(hook);
		if (big) {
			// Its leather grips on the thighs, the ring at the knees
			const grip = S.box(0.08 * k, 0.1 * k, 0.07 * k, C.leather, 0.45);
			grip.position.set(side * 0.015 * k, -0.08 * k, 0);
			leg.add(grip);
			const ring = S.box(0.085 * k, 0.025 * k, 0.075 * k, C.rivet, 0.3);
			ring.position.set(side * 0.03 * k, -0.17 * k, 0);
			leg.add(ring);
		}
		legs.push(leg);
	}
	// The face : the rivet where the reins cross, round and riveted
	const head = new THREE.Group();
	head.position.y = hipY + headH / 2 - 0.02 * k;
	body.add(head);
	head.add(S.box(headW, headH, headD, C.iron, 0.45));
	for (const side of [-1, 1]) {
		const boss = S.part(new THREE.CylinderGeometry(0.035 * k, 0.035 * k, 0.03 * k, 8, 1), C.rivet);
		boss.rotation.z = Math.PI / 2;
		boss.position.set(side * headW / 2, 0, 0);
		head.add(boss);
	}
	// The jaws above : two horns curving in, their tips meeting
	const jaws = [];
	const jawH = (big ? 0.16 : 0.12) * k;
	for (const side of [-1, 1]) {
		const jaw = new THREE.Group();
		jaw.position.set(side * headW * 0.2, headH * 0.42, 0);
		head.add(jaw);
		stroke(THREE, S, jaw, { points: [[0, 0, 0], [side * 0.075 * k, jawH * 0.45, 0], [side * 0.05 * k, jawH * 0.85, 0], [side * 0.012 * k, jawH, 0]], width: (big ? 0.085 : 0.075) * k, thick: (big ? 0.07 : 0.06) * k, color: C.iron, tip: C.dark, taper: 0.85 });
		// Its tip, a tooth turned in
		const tooth = S.box(0.04 * k, 0.04 * k, (big ? 0.07 : 0.06) * k, C.dark, 0.35);
		tooth.position.set(side * 0.012 * k, jawH, 0);
		jaw.add(tooth);
		jaws.push(jaw);
	}
	if (big) {
		// The bar it carries in its jaws, red hot
		const bar = S.box(0.28 * k, 0.045 * k, 0.05 * k, C.hot, 0.5);
		bar.position.set(0, headH * 0.38 + jawH * 0.92, 0);
		bar.userData.noInk = true;
		head.add(bar);
		const glow = S.box(0.12 * k, 0.047 * k, 0.052 * k, C.glow, 0.5);
		glow.position.set(0.03 * k, headH * 0.38 + jawH * 0.92, 0);
		glow.userData.noInk = true;
		head.add(glow);
	}
	const spread = (big ? 0.075 : 0.065) * k, eye = (big ? 0.95 : 0.85) * k;
	S.eyes(THREE, head, { y: -0.015 * k, spread, face: headD / 2 - 0.005 * k, size: eye, blush: null });
	// (Its cheeks closer in than the helper puts them : the face is rounded at its edges)
	for (const side of [-1, 1]) {
		const cheek = S.box(0.06 * eye, 0.028 * eye, 0.02, "#e88a5a", 0.45, { flat: true });
		cheek.position.set(side * (spread + 0.02 * k), -0.015 * k - 0.075 * eye, headD / 2 - 0.006 * k);
		cheek.userData.noInk = true;
		head.add(cheek);
	}
	S.ink(root);
	const headY = head.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			// (It scissors : a stilt forward, the other back ; its head bobs, its jaws clack)
			legs[0].rotation.x = step * 0.35;
			legs[1].rotation.x = -step * 0.35;
			head.position.y = headY + Math.abs(step) * 0.012 * k;
			head.rotation.z = step * 0.05;
			for (const [i, jaw] of jaws.entries()) jaw.rotation.z = (i ? -1 : 1) * Math.abs(step) * 0.15;
		},
	};
}
