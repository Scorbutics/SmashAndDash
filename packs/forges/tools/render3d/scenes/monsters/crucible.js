// The line of Creuseton (3301 Creuseton, 3302 Louchard, 3303 Coulefer) : the metal the Forges pour. The first a small crucible of cast
// iron, a tall cup narrowing to its foot, on four stubby legs ; its lip pinched into a spout, its nose ; its two lugs, its ears ; a pool
// of molten metal in its mouth, smooth and bright, no flame. The second a ladle : its bowl the body, its long iron handle behind, a third
// leg it leans on ; the metal brims in the bowl. The third a great crucible hung in its yoke, the trunnions its shoulders, the chains its
// arms ; it tilts and pours a thread of metal from its spout. They trot, heavy. Kept apart from the kiln of Braisillon (a round pot of
// terracotta on two feet, flames in its top) and from any slug of lava : the metal stays in its vessel, a mirror, never a fire.
// (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { iron, rim, soot, metal, glow, legs, chain }, kind: "crucible" | "ladle" | "great", k (its size) }
import { turn, step as stepOf, stroke } from "/scenes/chromis/parts.js";

export function buildCrucible(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const hull = new THREE.Group();
	body.add(hull);
	const legs = [];
	const swing = [];
	const cup = (top, bottom, h, color) => S.part(new THREE.CylinderGeometry(top, bottom, h, 10, 1), color);
	// The pool of molten metal : a flat disc, bright, its glow ringed lighter
	const pool = (group, y, r) => {
		const disc = S.part(new THREE.CylinderGeometry(r, r, 0.02, 12, 1), C.metal, { flat: true });
		disc.position.y = y;
		disc.userData.noInk = true;
		group.add(disc);
		const shine = S.part(new THREE.CylinderGeometry(r * 0.45, r * 0.45, 0.022, 10, 1), C.glow, { flat: true });
		shine.position.set(-r * 0.25, y + 0.002, -r * 0.15);
		shine.userData.noInk = true;
		group.add(shine);
	};
	const leg = (x, z, w, h) => {
		const l = S.box(w, h, w * 1.1, C.legs, 0.4);
		l.position.set(x, h / 2, z);
		body.add(l);
		legs.push(l);
		return l;
	};
	let faceZ, faceY, spread, eyeSize;
	if (spec.kind === "crucible") {
		// A tall cup narrowing to its foot, on four short legs
		const h = 0.36 * k, top = 0.17 * k, bottom = 0.11 * k, legH = 0.07 * k;
		for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
			leg(x * 0.08 * k, z * 0.06 * k, 0.07 * k, legH);
		}
		hull.position.y = legH + h / 2;
		hull.add(cup(top, bottom, h, C.iron));
		// Its rim, thicker, sooted ; the spout in front, pinched ; the lugs on its sides
		const rim = S.part(new THREE.CylinderGeometry(top * 1.08, top * 1.04, 0.04 * k, 10, 1), C.rim);
		rim.position.y = h / 2 - 0.01 * k;
		hull.add(rim);
		const spout = S.box(0.1 * k, 0.05 * k, 0.12 * k, C.rim, 0.35);
		spout.position.set(0, h / 2 + 0.01 * k, top + 0.04 * k);
		spout.rotation.x = -0.5;
		hull.add(spout);
		for (const side of [-1, 1]) {
			const lug = S.box(0.05 * k, 0.07 * k, 0.04 * k, C.rim, 0.45);
			lug.position.set(side * (top + 0.015 * k), h * 0.3, 0);
			hull.add(lug);
			swing.push(lug);
		}
		// The soot low on its body
		const soot = S.part(new THREE.CylinderGeometry(bottom * 1.06, bottom * 1.02, h * 0.28, 10, 1), C.soot);
		soot.position.y = -h * 0.36;
		hull.add(soot);
		pool(hull, h / 2 + 0.016 * k, top * 0.9);
		faceZ = (top + bottom) / 2 + 0.005; faceY = 0.01 * k; spread = 0.065 * k; eyeSize = 0.8 * k;
	} else if (spec.kind === "ladle") {
		// The bowl : a round iron body on two legs, its long handle behind down to the ground, a third leg
		const r = 0.2 * k, legH = 0.1 * k;
		for (const side of [-1, 1]) {
			leg(side * 0.1 * k, 0.04 * k, 0.08 * k, legH);
		}
		hull.position.y = legH + r * 0.75;
		const bowl = cup(r, r * 0.72, r * 0.8, C.iron);
		bowl.position.y = r * 0.2;
		hull.add(bowl);
		const bottom = S.blob(r * 0.72, r * 0.45, r * 0.72, C.iron);
		bottom.position.y = -r * 0.2;
		hull.add(bottom);
		const rim = S.part(new THREE.CylinderGeometry(r * 1.06, r * 1.02, 0.045 * k, 12, 1), C.rim);
		rim.position.y = r * 0.6;
		hull.add(rim);
		pool(hull, r * 0.6 + 0.03 * k, r * 0.92);
		// Two spouts, one on each side of its mouth : the whiskers of a ladle
		for (const side of [-1, 1]) {
			const spout = S.box(0.06 * k, 0.035 * k, 0.07 * k, C.rim, 0.35);
			spout.position.set(side * r * 1.02, r * 0.62, r * 0.25);
			spout.rotation.y = side * 0.6;
			spout.rotation.z = -side * 0.3;
			hull.add(spout);
		}
		const soot = S.blob(r * 0.6, r * 0.25, r * 0.6, C.soot);
		soot.position.y = -r * 0.5;
		hull.add(soot);
		// The handle : a long bar from its back to the ground, its end a flat foot it leans on
		stroke(THREE, S, hull, { points: [[0, r * 0.45, -r * 0.95], [0, r * 0.3, -r * 1.4], [0, -r * 0.3, -r * 1.8], [0, -r * 0.95, -r * 2.0]], width: 0.07 * k, thick: 0.05 * k, color: C.iron, tip: C.soot, taper: 0.8 });
		const foot = S.box(0.1 * k, 0.03 * k, 0.12 * k, C.legs, 0.4);
		foot.position.set(0, -r * 0.75 - legH + 0.015 * k, -r * 2.0);
		hull.add(foot);
		faceZ = r * 0.95; faceY = r * 0.05; spread = 0.08 * k; eyeSize = 0.9 * k;
	} else {
		// The great crucible : tall, on four heavy legs, hung in its yoke ; the trunnions its shoulders, the chains its arms ; it pours
		const h = 0.6 * k, top = 0.26 * k, bottom = 0.17 * k, legH = 0.14 * k;
		for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
			leg(x * 0.14 * k, z * 0.11 * k, 0.11 * k, legH);
		}
		hull.position.y = legH + h / 2;
		hull.rotation.x = 0.12;
		hull.add(cup(top, bottom, h, C.iron));
		const rim = S.part(new THREE.CylinderGeometry(top * 1.07, top * 1.03, 0.05 * k, 12, 1), C.rim);
		rim.position.y = h / 2 - 0.01 * k;
		hull.add(rim);
		// The bands of iron round it
		for (const y of [-0.22, 0.08]) {
			const t = 0.5 + y / h * k;
			const band = S.part(new THREE.CylinderGeometry(bottom + (top - bottom) * (t + 0.03), bottom + (top - bottom) * (t - 0.03), 0.03 * k, 12, 1), C.soot);
			band.position.y = y * k;
			hull.add(band);
		}
		const spout = S.box(0.13 * k, 0.06 * k, 0.17 * k, C.rim, 0.35);
		spout.position.set(0, h / 2 + 0.01 * k, top + 0.06 * k);
		spout.rotation.x = -0.5;
		hull.add(spout);
		// The metal it pours, from its spout down to a puddle in front of it
		stroke(THREE, S, hull, { points: [[0, h / 2 + 0.03 * k, top + 0.13 * k], [0, h / 2 - 0.02 * k, top + 0.2 * k], [0, h * 0.1, top + 0.24 * k], [0, -h / 2 - legH * 0.6, top + 0.25 * k]], width: 0.075 * k, thick: 0.06 * k, color: C.glow, tip: C.metal, taper: 0.85 });
		const puddle = S.part(new THREE.CylinderGeometry(0.11 * k, 0.12 * k, 0.02, 12, 1), C.metal, { flat: true });
		puddle.position.set(0, -h / 2 - legH + 0.01, top + 0.25 * k);
		puddle.rotation.x = -hull.rotation.x;
		puddle.userData.noInk = true;
		hull.add(puddle);
		// The bail : an arch of iron over its mouth, from one trunnion to the other
		stroke(THREE, S, hull, { points: [[-top * 1.0, h * 0.15, 0], [-top * 0.95, h * 0.55, 0], [-top * 0.6, h * 0.82, 0], [0, h * 0.9, 0], [top * 0.6, h * 0.82, 0], [top * 0.95, h * 0.55, 0], [top * 1.0, h * 0.15, 0]], width: 0.05 * k, thick: 0.045 * k, color: C.rim, tip: C.rim, taper: 1 });
		pool(hull, h / 2 + 0.02 * k, top * 0.9);
		// The trunnions, its shoulders ; the chains down from them, its arms, a hook at their end
		for (const side of [-1, 1]) {
			const trunnion = S.box(0.08 * k, 0.08 * k, 0.08 * k, C.rim, 0.45);
			trunnion.position.set(side * (top * 0.92 + 0.04 * k), h * 0.15, 0);
			hull.add(trunnion);
			const arm = new THREE.Group();
			arm.position.set(side * (top * 0.92 + 0.09 * k), h * 0.15, 0);
			hull.add(arm);
			for (let i = 0; i < 4; i++) {
				const link = S.box(0.045 * k, 0.07 * k, 0.025 * k, C.chain, 0.5);
				link.position.y = -0.06 * k * (i + 0.5);
				link.rotation.y = i % 2 ? Math.PI / 2 : 0;
				arm.add(link);
			}
			const hook = S.box(0.07 * k, 0.04 * k, 0.05 * k, C.chain, 0.4);
			hook.position.set(side * 0.015 * k, -0.27 * k, 0.02 * k);
			arm.add(hook);
			swing.push(arm);
		}
		faceZ = (top + bottom) / 2 + 0.01 * k; faceY = 0.06 * k; spread = 0.09 * k; eyeSize = 1.05 * k;
	}
	S.eyes(THREE, hull, { y: faceY, spread, face: faceZ, size: eyeSize, blush: "#f08a50" });
	S.ink(root);
	const hullY = hull.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			// (A trot : the legs across from each other go together)
			for (const [i, l] of legs.entries()) {
				l.rotation.x = ((i === 0 || i === 3) ? step : -step) * 0.4;
			}
			hull.rotation.z = step * 0.05;
			hull.position.y = hullY + Math.abs(step) * 0.012 * k;
			for (const [i, s] of swing.entries()) s.rotation.x = (i ? step : -step) * 0.3;
		},
	};
}
