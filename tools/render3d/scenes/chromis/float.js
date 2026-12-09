// The line of Flottin (2027 Flottin, 2028 Phareau) : the float of a fishing line that became a lighthouse. The first a quill
// float, a spindle of cork, its tip yellow, a quill out of each end, little fins ; it bobs. The second a small lighthouse standing in
// the sea on its rock, banded red and white, its lamp aglow under its roof, the foam round its foot. (Not a scene : the
// pipeline renders the numbered ones.)
import { turn, step as stepOf, stroke } from "./parts.js";

// spec : { colors: { top, bottom, quill, fin, band } }
export function buildFloat(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const hull = new THREE.Group();
	hull.position.y = 0.2;
	root.add(hull);
	// A quill float : a spindle of cork, taller than wide, its tip painted, a quill out of its top and its bottom
	const body = S.blob(0.13, 0.19, 0.13, C.bottom);
	hull.add(body);
	const tip = S.blob(0.085, 0.09, 0.085, C.top);
	tip.position.y = 0.14;
	hull.add(tip);
	stroke(THREE, S, hull, { points: [[0, 0.2, 0], [0, 0.27, 0], [0, 0.33, -0.01]], width: 0.03, thick: 0.03, color: C.top, tip: C.quill, taper: 0.7 });
	stroke(THREE, S, hull, { points: [[0, -0.17, 0], [0, -0.22, 0], [0, -0.25, 0.0]], width: 0.025, thick: 0.025, color: C.quill, taper: 0.6 });
	const fins = [];
	for (const side of [-1, 1]) {
		const fin = S.blob(0.06, 0.02, 0.045, C.fin);
		fin.position.set(side * 0.13, -0.04, 0.0);
		fin.rotation.z = side * 0.4;
		hull.add(fin);
		fins.push(fin);
	}
	S.eyes(THREE, hull, { y: -0.01, spread: 0.055, face: 0.125, size: 0.75, blush: "#f0a0a0" });
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			hull.position.y = 0.2 + step * 0.04;
			hull.rotation.z = step * 0.12;
			for (const [i, f] of fins.entries()) f.rotation.x = (i ? step : -step) * 0.6;
		},
	};
}

// spec : { colors: { rock, foam, white, red, lamp, roof, glass } }
export function buildLighthouse(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const rand = S.random(28);
	// Its rock, the foam round it
	const rocks = [];
	for (const [x, z, r] of [[0, 0, 0.26], [-0.18, 0.1, 0.13], [0.17, -0.08, 0.14], [0.05, 0.2, 0.1]]) {
		const rock = S.clump(r, C.rock, rand, 1);
		rock.position.set(x, r * 0.45, z);
		rock.scale.y = 0.6;
		body.add(rock);
		rocks.push(rock);
	}
	for (let i = 0; i < 8; i++) {
		const a = i * Math.PI / 4;
		const foam = S.blob(0.07, 0.03, 0.05, C.foam);
		foam.position.set(Math.sin(a) * 0.3, 0.03, Math.cos(a) * 0.3);
		foam.rotation.y = a;
		body.add(foam);
	}
	// The tower : bands of white and red, narrowing up
	const tower = new THREE.Group();
	tower.position.y = 0.16;
	body.add(tower);
	const bands = 4;
	for (let i = 0; i < bands; i++) {
		const w = 0.3 - i * 0.03;
		const seg = S.box(w, 0.13, w, i % 2 ? C.red : C.white, 0.3);
		seg.position.y = 0.065 + i * 0.125;
		tower.add(seg);
	}
	const gallery = S.box(0.3, 0.035, 0.3, C.roof, 0.3);
	gallery.position.y = bands * 0.125 + 0.01;
	tower.add(gallery);
	const lamp = S.box(0.17, 0.13, 0.17, C.lamp, 0.3, { flat: true });
	lamp.position.y = bands * 0.125 + 0.09;
	tower.add(lamp);
	for (const [x, z] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) {
		const post = S.box(0.02, 0.13, 0.02, C.roof, 0.3);
		post.position.set(x * 0.085, bands * 0.125 + 0.09, z * 0.085);
		tower.add(post);
	}
	const roof = S.blob(0.13, 0.08, 0.13, C.roof);
	roof.position.y = bands * 0.125 + 0.17;
	tower.add(roof);
	const knob = S.blob(0.025, 0.035, 0.025, C.roof);
	knob.position.y = bands * 0.125 + 0.255;
	tower.add(knob);
	// The beam of the lamp : a stroke of pale light out of it
	const beam = new THREE.Group();
	beam.position.y = bands * 0.125 + 0.09;
	tower.add(beam);
	for (const side of [-1, 1]) {
		const ray = S.box(0.012, 0.012, 0.12, C.glass, 0.4, { flat: true });
		ray.position.set(side * 0.04, 0, 0.16);
		ray.rotation.y = side * 0.35;
		ray.userData.noInk = true;
		beam.add(ray);
	}
	// The face on the white band below the gallery... on the lowest red one : its eyes ; a window as its mouth
	S.eyes(THREE, tower, { y: 0.2, spread: 0.065, face: 0.136, size: 0.85, blush: "#f0a0a0" });
	const door = S.box(0.07, 0.08, 0.02, C.roof, 0.4);
	door.position.set(0, 0.045, 0.151);
	tower.add(door);
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			// It wades : the tower rocks on its rock, the beam sweeps
			const step = stepOf(view);
			tower.rotation.z = step * 0.04;
			body.position.y = Math.abs(step) * 0.015;
			beam.rotation.y = step * 0.6;
		},
	};
}
