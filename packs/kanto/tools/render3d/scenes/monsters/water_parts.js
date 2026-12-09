// Small helpers shared by the scenes of the Water Pokemon (and the fossils) : decals, spikes, chains of blocks along a
// curve, the spiral of the line of Poliwag, and the common frame of a scene (the model inked, its sheet, its pose)
import { sheet, turn, step as stepOf } from "./common.js";

// A flat accent (no outline) : a block of one colour
export function decal(S, parent, w, h, d, color, x, y, z, round = 0.45) {
	const mesh = S.box(w, h, d, color, round, { flat: true });
	mesh.position.set(x, y, z);
	mesh.userData.noInk = true;
	parent.add(mesh);
	return mesh;
}

// A soft block placed
export function block(S, parent, w, h, d, color, x, y, z, round = 0.42) {
	const mesh = S.box(w, h, d, color, round);
	mesh.position.set(x, y, z);
	parent.add(mesh);
	return mesh;
}

// A spike : a cone from the point "from", towards "dir" ; "flat" : its thickness (z of the cone) squashed
export function spike(THREE, S, parent, radius, length, color, from, dir, { sides = 6, flat = 1 } = {}) {
	const geometry = new THREE.ConeGeometry(radius, length, sides);
	geometry.translate(0, length / 2, 0);
	const mesh = S.part(geometry, color, { facets: sides < 8 });
	mesh.scale.z = flat;
	mesh.position.set(...from);
	mesh.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), new THREE.Vector3(...dir).normalize());
	parent.add(mesh);
	return mesh;
}

// A body along a curve : overlapping soft blocks, "radius"(t) and "color"(i, t)
export function chain(THREE, S, parent, points, count, radius, color, round = 0.45) {
	const curve = new THREE.CatmullRomCurve3(points.map((p) => new THREE.Vector3(...p)), false, "centripetal");
	const pieces = [];
	for (let i = 0; i <= count; i++) {
		const t = i / count;
		const r = radius(t);
		const piece = S.box(r * 2, Math.max(r * 1.4, curve.getLength() / count * 1.6), r * 2, color(i, t), round);
		piece.position.copy(curve.getPointAt(t));
		piece.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), curve.getTangentAt(t));
		parent.add(piece);
		pieces.push(piece);
	}
	return { curve, pieces };
}

// A smooth body along a curve, its section a soft square (the necks, the tails) : "radius"(t), "color" ; one outline
export function tube(THREE, S, parent, points, radius, color, { rings = 28, sides = 20, soft = 0.7 } = {}) {
	const curve = new THREE.CatmullRomCurve3(points.map((p) => new THREE.Vector3(...p)), false, "centripetal");
	const frames = curve.computeFrenetFrames(rings, false);
	const positions = [];
	const index = [];
	// (the ends rounded : two small rings and a point past each end)
	const stations = [[0, -0.9, 0.05], [0, -0.7, 0.65]];
	for (let i = 0; i <= rings; i++) stations.push([i / rings, 0, 1]);
	stations.push([1, 0.7, 0.65], [1, 0.9, 0.05]);
	for (const [t, past, shrink] of stations) {
		const i = Math.round(t * rings);
		const r = radius(t) * shrink;
		const centre = curve.getPointAt(t).addScaledVector(curve.getTangentAt(t), past * radius(t) * 0.8);
		for (let k = 0; k < sides; k++) {
			const a = k / sides * Math.PI * 2;
			const c = Math.cos(a), s = Math.sin(a);
			const x = Math.sign(c) * Math.abs(c) ** soft * r;
			const y = Math.sign(s) * Math.abs(s) ** soft * r;
			const v = centre.clone().addScaledVector(frames.normals[i], x).addScaledVector(frames.binormals[i], y);
			positions.push(v.x, v.y, v.z);
		}
	}
	for (let j = 0; j + 1 < stations.length; j++) {
		for (let k = 0; k < sides; k++) {
			const a = j * sides + k, b = j * sides + (k + 1) % sides;
			index.push(a, b, a + sides, b, b + sides, a + sides);
		}
	}
	const geometry = new THREE.BufferGeometry();
	geometry.setAttribute("position", new THREE.Float32BufferAttribute(positions, 3));
	geometry.setIndex(index);
	geometry.computeVertexNormals();
	const mesh = S.part(geometry, color);
	parent.add(mesh);
	return { curve, mesh };
}

// A flat shape (a fin, a blade) : the polygon "points" [x, y] in its plane, "depth" thick
export function plate(THREE, S, parent, points, depth, color) {
	const shape = new THREE.Shape(points.map(([x, y]) => new THREE.Vector2(x, y)));
	const geometry = new THREE.ExtrudeGeometry(shape, { depth, bevelEnabled: true, bevelThickness: depth * 0.35, bevelSize: 0.008, bevelSegments: 2 });
	geometry.translate(0, 0, -depth / 2);
	const mesh = S.part(geometry, color, { facets: true });
	parent.add(mesh);
	return mesh;
}

// The white disc of a belly and its black spiral, facing +z, bulging a little
export function spiral(THREE, S, parent, radius, y, z, { turns = 2.3, width = 0.032, white = "#f6f6fa", ink = "#26242c" } = {}) {
	const group = new THREE.Group();
	group.position.set(0, y, z);
	parent.add(group);
	const disc = S.blob(radius, radius * 0.96, 0.07, white, { flat: true });
	group.add(disc);
	const count = 90;
	for (let i = 0; i < count; i++) {
		const t = i / (count - 1);
		const a = t * turns * Math.PI * 2;
		const r = radius * 0.8 * (0.06 + 0.94 * t);
		const x = Math.cos(a) * r;
		const h = Math.sin(a) * r;
		const lift = 0.07 * Math.sqrt(Math.max(0, 1 - (x * x + h * h) / (radius * radius)));
		decal(S, group, width, width, 0.025, ink, x, h, lift + 0.004, 0.5);
	}
	return group;
}

// The frame of a scene : the outlines, the views of the sheet, the pose (the turn of the row, then "walk"(step))
export function scene(S, root, options, { name, unit, big }, walk) {
	S.ink(root);
	return {
		root,
		views: sheet(S, name, unit, options, big),
		pose(view) {
			turn(S, root, view);
			walk(stepOf(view), view);
		},
	};
}
