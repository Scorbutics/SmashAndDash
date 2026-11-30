// The parts the scenes of the lines of Abo, Sabelette, Nidoran, Taupiqueur, Osselait, Rhinocorne, Onix, Minidraco and
// Kangourex share : placed blocks, painted accents, eyes with their colour, spikes, tapered bodies along a curve
import { sheet, turn, step as stepOf } from "./common.js";

export const v = (THREE, p) => new THREE.Vector3(p[0], p[1], p[2]);

// A group at a place in a parent
export function group(THREE, parent, at = [0, 0, 0], rot = [0, 0, 0]) {
	const g = new THREE.Group();
	g.position.set(...at);
	g.rotation.set(...rot);
	parent.add(g);
	return g;
}

// A soft block placed
export function block(S, parent, size, color, at, rot = [0, 0, 0], round = 0.42, options = {}) {
	const mesh = S.box(size[0], size[1], size[2], color, round, options);
	mesh.position.set(...at);
	mesh.rotation.set(...rot);
	parent.add(mesh);
	return mesh;
}

// A painted accent : one tone, no outline
export function paint(S, parent, size, color, at, rot = [0, 0, 0], round = 0.45) {
	const mesh = block(S, parent, size, color, at, rot, round, { flat: true });
	mesh.userData.noInk = true;
	return mesh;
}

// An ellipsoid placed
export function ball(S, parent, radii, color, at, rot = [0, 0, 0]) {
	const mesh = S.blob(radii[0], radii[1], radii[2], color);
	mesh.position.set(...at);
	mesh.rotation.set(...rot);
	parent.add(mesh);
	return mesh;
}

// A painted oval : one tone, no outline, thin
export function oval(S, parent, radii, color, at, rot = [0, 0, 0]) {
	const mesh = S.blob(radii[0], radii[1], radii[2], color, { flat: true });
	mesh.position.set(...at);
	mesh.rotation.set(...rot);
	mesh.userData.noInk = true;
	parent.add(mesh);
	return mesh;
}

// A spike (a pyramid, "sides" its faces) : its base at "at", pointing along "dir"
export function spike(THREE, S, parent, radius, height, color, at, dir, sides = 4, flatten = 1) {
	const geometry = new THREE.ConeGeometry(radius, height, sides, 1);
	geometry.rotateY(Math.PI / sides);
	geometry.scale(1, 1, flatten);
	geometry.translate(0, height / 2, 0);
	const mesh = S.part(geometry, color, { facets: sides < 6 });
	mesh.position.set(...at);
	mesh.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), v(THREE, dir).normalize());
	parent.add(mesh);
	return mesh;
}

// An eye : the dark (or coloured) block, its pupil, a white glint ; "yaw" turned to the side of the head (seen in profile)
export function eye(THREE, S, parent, at, { w = 0.08, h = 0.11, color = S.PAL.black, pupil = null, white = null, yaw = 0, tilt = 0 } = {}) {
	const g = group(THREE, parent, at, [0, yaw, tilt]);
	if (white) paint(S, g, [w * 1.5, h * 1.12, 0.03], white, [0, 0, -0.008]);
	paint(S, g, [w, h, 0.035], color, [0, 0, 0]);
	if (pupil) paint(S, g, [w * 0.5, h * 0.65, 0.02], pupil, [0, -h * 0.05, 0.014]);
	paint(S, g, [w * 0.38, h * 0.3, 0.016], "#ffffff", [-w * 0.18, h * 0.23, 0.025]);
	return g;
}

// A body along a curve, its radius "radius(t)" (0 the start, 1 the end), "squash" its height over its width ; rounded ends
export function taper(THREE, S, parent, points, radius, color, { segments = 64, sides = 14, offset = null, options = {} } = {}) {
	const curve = Array.isArray(points) ? new THREE.CatmullRomCurve3(points.map((p) => v(THREE, p)), false, "centripetal") : points;
	const frames = curve.computeFrenetFrames(segments, false);
	const position = [];
	const index = [];
	for (let i = 0; i <= segments; i++) {
		const t = i / segments;
		const at = curve.getPointAt(t);
		if (offset) at.add(offset(t, curve));
		const r = radius(t);
		for (let j = 0; j <= sides; j++) {
			const a = j / sides * Math.PI * 2;
			const n = frames.normals[i].clone().multiplyScalar(Math.cos(a)).addScaledVector(frames.binormals[i], Math.sin(a));
			const p = at.clone().addScaledVector(n, r);
			position.push(p.x, p.y, p.z);
		}
	}
	for (let i = 0; i < segments; i++) {
		for (let j = 0; j < sides; j++) {
			const a = i * (sides + 1) + j, b = a + sides + 1;
			index.push(a, a + 1, b, b, a + 1, b + 1);
		}
	}
	const geometry = new THREE.BufferGeometry();
	geometry.setAttribute("position", new THREE.Float32BufferAttribute(position, 3));
	geometry.setIndex(index);
	geometry.computeVertexNormals();
	parent.add(S.part(geometry, color, options));
	for (const t of [0, 1]) {
		const r = radius(t) * 0.99;
		const at = curve.getPointAt(t);
		if (offset) at.add(offset(t, curve));
		ball(S, parent, [r, r, r], color, [at.x, at.y, at.z]);
	}
	return curve;
}

// The scene of a built model : its views, its pose (the turn of the row, then "animate" with the step of the column)
export function scene(S, root, options, o, animate) {
	S.ink(root);
	const views = sheet(S, o.name, o.unit, options, o.big);
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			animate(stepOf(view));
		},
	};
}
