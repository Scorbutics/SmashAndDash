// The line of Épongeon (2022 Épongeon, 2023 Spongiaire) : a sea sponge, the kind the painters dab their washes with. The first
// a soft round sponge on little legs, ochre, its pores dark ; the second a big sponge of lumps on a foot of wet sand, the
// colours it soaked up in patches on it, dripping. They shuffle. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { sponge, pore, feet, sand, soaked: [colours] }, lumps: [[x, y, z, r]], k, pores }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildSponge(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const rand = S.random(spec.seed ?? 22);
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const f = S.blob(0.06 * k, 0.04 * k, 0.07 * k, C.feet);
		f.position.set(side * 0.12 * k, 0.04 * k, 0.03);
		body.add(f);
		feet.push(f);
	}
	if (C.sand) {
		const sand = S.blob(0.3 * k, 0.06 * k, 0.28 * k, C.sand);
		sand.position.y = 0.06 * k;
		body.add(sand);
	}
	const hull = new THREE.Group();
	body.add(hull);
	let top = 0;
	spec.lumps.forEach(([x, y, z, r], i) => {
		const lump = S.box(r * 2 * k, r * 1.8 * k, r * 1.9 * k, C.sponge, 0.48);
		lump.position.set(x * k, y * k, z * k);
		hull.add(lump);
		top = Math.max(top, (y + r) * k);
		// Its pores : dark dents on the faces that show
		for (let p = 0; p < spec.pores; p++) {
			const a = rand() * Math.PI * 2, b = (rand() - 0.3) * 1.2;
			const pr = (0.014 + rand() * 0.014) * k;
			const pore = S.blob(pr, pr, pr * 0.5, C.pore, { flat: true });
			const nx = Math.sin(a) * Math.cos(b), ny = Math.sin(b), nz = Math.cos(a) * Math.cos(b);
			// (Not on the face)
			if (i === 0 && nz > 0.55 && Math.abs(nx) < 0.6 && ny > -0.4 && ny < 0.5) continue;
			pore.position.set(x * k + nx * r * k * 0.98, y * k + ny * r * 0.9 * k, z * k + nz * r * 0.95 * k);
			pore.lookAt(pore.position.clone().add(new THREE.Vector3(nx, ny, nz)));
			pore.userData.noInk = true;
			hull.add(pore);
		}
	});
	// The colours soaked up : patches, a drip from each
	(C.soaked ?? []).forEach((color, i) => {
		const [x, y, z, r] = spec.lumps[(i + 1) % spec.lumps.length];
		const a = 0.9 + i * 2.2;
		const px = x * k + Math.sin(a) * r * k * 0.8, pz = z * k + Math.cos(a) * r * k * 0.8, py = y * k + r * 0.3 * k;
		const patch = S.blob(r * 0.45 * k, r * 0.4 * k, r * 0.45 * k, color);
		patch.position.set(px, py, pz);
		hull.add(patch);
		stroke(THREE, S, hull, { points: [[px, py - r * 0.2 * k, pz], [px * 1.08, py - r * 0.7 * k, pz * 1.08], [px * 1.1, py - r * 1.2 * k, pz * 1.1]], width: 0.04 * k, thick: 0.02 * k, color, taper: 0.6 });
	});
	const [fx, fy, fz, fr] = spec.lumps[0];
	S.eyes(THREE, hull, { y: fy * k + 0.01, spread: 0.07 * k, face: fz * k + fr * 0.95 * k + 0.004, size: 0.85 * k, blush: "#f0a080" });
	const arms = [];
	for (const side of spec.arms ? [-1, 1] : []) {
		const arm = S.box(0.08 * k, 0.1 * k, 0.08 * k, C.sponge, 0.45);
		arm.position.set(side * (fr + 0.04) * k + fx * k, fy * k - 0.02, fz * k + 0.02);
		hull.add(arm);
		arms.push(arm);
	}
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.z = 0.03 + step * 0.03 * k;
			feet[1].position.z = 0.03 - step * 0.03 * k;
			// (It squishes as it goes)
			hull.scale.set(1 + Math.abs(step) * 0.04, 1 - Math.abs(step) * 0.05, 1);
			for (const [i, a] of arms.entries()) a.rotation.x = (i ? step : -step) * 0.3;
		},
	};
}
