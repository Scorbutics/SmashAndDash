// The line of Tabliot (3312 Tabliot, 3313 Tabliard) : the leather aprons of the smiths of the sunken forge, that still go on working
// with no one inside them. The first a small apron, puffed out as if worn : its bib its face, the loop of its neck strap over it, its
// two waist strings its arms ; its hem frays into smoke ; it floats. The second the great apron of a master smith, scorched, its
// straps crossed, its pocket full of tools (the handles of a hammer and of tongs) ; its hem smoulders, the smoke under it.
// Kept apart from the ghosts of the base (Ombrelle, a shadow under a leaf ; Repentin, a figure under dabs of paint) : an empty
// garment of leather, never a figure ; and from any candle or lamp : the fire smoulders in its hem, from the forge, never a flame it carries.
// (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { leather, dark, strap, smoke, ember, glow, tool }, kind: "apron" | "master", k (its size) }
import { turn, step as stepOf, stroke, curve } from "/scenes/chromis/parts.js";

export function buildApron(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const big = spec.kind === "master";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const lift = (big ? 0.12 : 0.08) * k;
	body.position.y = lift;
	// The skirt : wider, a little flared, puffed as if worn ; the bib above, narrower
	const sw = (big ? 0.36 : 0.26) * k, sh = (big ? 0.26 : 0.17) * k, sd = (big ? 0.16 : 0.12) * k;
	// (An open panel, the front half of a flared tube : hollow behind, dark inside, no one in it)
	const panel = (top, bottom, h, color, side, scale) => {
		const m = S.part(new THREE.CylinderGeometry(top * scale, bottom * scale, h, 10, 1, true, -Math.PI * 0.55, Math.PI * 1.1), color);
		m.material.side = side;
		m.scale.z = sd / sw * 1.6;
		return m;
	};
	const skirt = panel(sw * 0.46, sw * 0.56, sh, C.leather, THREE.FrontSide, 1);
	skirt.position.y = sh / 2;
	body.add(skirt);
	const inside = panel(sw * 0.46, sw * 0.56, sh, C.dark, THREE.BackSide, 0.985);
	inside.position.y = sh / 2;
	inside.userData.noInk = true;
	body.add(inside);
	const bw = (big ? 0.26 : 0.2) * k, bh = (big ? 0.24 : 0.18) * k, bd = (big ? 0.05 : 0.04) * k;
	const bib = S.box(bw, bh, bd, C.leather, 0.35);
	bib.position.set(0, sh + bh / 2 - 0.02 * k, sd * 0.45);
	bib.rotation.x = -0.12;
	body.add(bib);
	// The hem : a dark band, then the smoke it frays into
	const hem = panel(sw * 0.565, sw * 0.57, 0.03 * k, C.dark, THREE.DoubleSide, 1);
	hem.position.y = 0.015 * k;
	body.add(hem);
	const wisps = new THREE.Group();
	body.add(wisps);
	const n = big ? 6 : 4;
	for (let i = 0; i < n; i++) {
		const a = (i + 0.5) / n * Math.PI * 2;
		const x = Math.sin(a) * sw * 0.42, z = Math.cos(a) * sd * 0.7;
		stroke(THREE, S, wisps, { points: curve([x, 0.01 * k, z], [x * 0.5, -1, z * 0.5], 0.35, lift * 0.9, 4), width: 0.05 * k, thick: 0.03 * k, color: C.smoke, tip: C.smoke, taper: 0.3 });
	}
	// The neck strap : from the corners of the bib, low and back round a neck that is not there
	const neckY = sh + bh - 0.03 * k, bz = sd * 0.45;
	stroke(THREE, S, body, { points: [[-bw * 0.42, neckY, bz], [-bw * 0.36, neckY + 0.04 * k, bz - 0.04 * k], [-bw * 0.16, neckY + 0.06 * k, bz - 0.1 * k], [0, neckY + 0.065 * k, bz - 0.12 * k], [bw * 0.16, neckY + 0.06 * k, bz - 0.1 * k], [bw * 0.36, neckY + 0.04 * k, bz - 0.04 * k], [bw * 0.42, neckY, bz]], width: 0.035 * k, thick: 0.022 * k, color: C.strap, tip: C.strap, taper: 1 });
	// The waist strings, its arms : from the sides of its waist, a knot at their end
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * sw * 0.47, sh - 0.01 * k, sd * 0.2);
		body.add(arm);
		const len = (big ? 0.2 : 0.13) * k;
		stroke(THREE, S, arm, { points: [[0, 0, 0], [side * len * 0.4, -len * 0.25, 0.02 * k], [side * len * 0.65, -len * 0.7, 0.03 * k], [side * len * 0.7, -len, 0.03 * k]], width: 0.03 * k, thick: 0.02 * k, color: C.strap, tip: C.strap, taper: 0.9 });
		const knot = S.box(0.045 * k, 0.045 * k, 0.04 * k, C.strap, 0.5);
		knot.position.set(side * len * 0.7, -len, 0.03 * k);
		arm.add(knot);
		arms.push(arm);
	}
	// The pocket on the skirt ; the master's full of tools
	const pocket = S.box(sw * 0.5, sh * 0.42, 0.02 * k, C.dark, 0.4);
	pocket.position.set(0, sh * 0.42, sd * 0.78);
	body.add(pocket);
	if (big) {
		for (const [x, h, tilt] of [[-0.04, 0.13, 0.25], [0.05, 0.11, -0.2]]) {
			const handle = S.box(0.025 * k, h * k, 0.025 * k, C.tool, 0.4);
			handle.position.set(x * k, sh * 0.55 + h * k * 0.4, sd * 0.8);
			handle.rotation.z = tilt;
			body.add(handle);
		}
		const head = S.box(0.08 * k, 0.035 * k, 0.04 * k, C.dark, 0.3);
		head.position.set(-0.04 * k - 0.13 * k * 0.4 * Math.sin(0.25), sh * 0.55 + 0.13 * k * 0.9, sd * 0.8);
		head.rotation.z = 0.25;
		body.add(head);
		// Its straps crossed on the bib, its scorches
		for (const side of [-1, 1]) {
			const strap = S.box(0.03 * k, bh * 1.1, 0.012, C.strap, 0.2);
			strap.position.set(0, sh + bh / 2 - 0.02 * k, bz + bd / 2 + 0.004 * k);
			strap.rotation.z = side * 0.55;
			body.add(strap);
		}
		// Its hem smoulders : a glowing edge, sparks of it, scorches above it
		const smoulder = panel(sw * 0.575, sw * 0.58, 0.022 * k, C.ember, THREE.DoubleSide, 1);
		smoulder.position.y = 0.032 * k;
		smoulder.userData.noInk = true;
		body.add(smoulder);
		for (const [u, y] of [[-0.8, 0.05], [-0.3, 0.04], [0.5, 0.05], [0.85, 0.04]]) {
			const a = u * Math.PI * 0.5;
			const spark = S.box(0.03 * k, 0.02 * k, 0.01, C.glow, 0.3, { flat: true });
			spark.position.set(Math.sin(a) * sw * 0.57, y * k, Math.cos(a) * sd * 0.92 + 0.008 * k);
			spark.rotation.y = a;
			spark.userData.noInk = true;
			body.add(spark);
		}
		for (const [u, y, w] of [[-0.75, 0.12, 0.07], [0.65, 0.1, 0.06], [0.85, 0.18, 0.04]]) {
			const a = u * Math.PI * 0.5;
			const scorch = S.box(w * k, 0.05 * k, 0.01, C.dark, 0.5, { flat: true });
			scorch.position.set(Math.sin(a) * sw * 0.53, y * k, Math.cos(a) * sd * 0.88 + 0.004 * k);
			scorch.rotation.y = a;
			scorch.userData.noInk = true;
			body.add(scorch);
		}
	} else {
		const handle = S.box(0.022 * k, 0.08 * k, 0.022 * k, C.tool, 0.4);
		handle.position.set(0.03 * k, sh * 0.6, sd * 0.8);
		handle.rotation.z = -0.25;
		body.add(handle);
	}
	// Its face on the bib : the eyes of the forge, an ember glow under them
	const face = new THREE.Group();
	face.position.set(0, sh + bh * 0.48, bz);
	body.add(face);
	S.eyes(THREE, face, { y: 0, spread: (big ? 0.065 : 0.05) * k, face: bd / 2 + 0.003, size: (big ? 0.9 : 0.75) * k, blush: null });
	for (const side of [-1, 1]) {
		const ember = S.box(0.03 * k, 0.012 * k, 0.012, C.ember, 0.2, { flat: true });
		ember.position.set(side * (big ? 0.065 : 0.05) * k, -0.065 * (big ? 0.9 : 0.75) * k, bd / 2 + 0.005);
		ember.userData.noInk = true;
		face.add(ember);
	}
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			// (It floats : rising and sinking, the strings swaying, the smoke trailing)
			body.position.y = lift + step * 0.012 * k;
			body.rotation.z = step * 0.05;
			for (const [i, arm] of arms.entries()) arm.rotation.z = (i ? 1 : -1) * step * 0.25;
			wisps.rotation.y = step * 0.3;
		},
	};
}
