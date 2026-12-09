// Shapes on curved bodies, shared by the scenes of the round species (plants, rocks, sludge, ghosts, balls) : flat
// accents wrapped on a surface (eyes, mouths, spots), extruded polygons (leaves, ears, spikes)

// The projection of a point on an ellipsoid of radii (rx, ry, rz) around "center", "lift" above it
export function ellipsoid(THREE, rx, ry, rz, center = [0, 0, 0]) {
	return (p, lift) => {
		const d = new THREE.Vector3((p.x - center[0]) / rx, (p.y - center[1]) / ry, (p.z - center[2]) / rz).normalize();
		const q = new THREE.Vector3(d.x * rx, d.y * ry, d.z * rz);
		const n = new THREE.Vector3(d.x / rx, d.y / ry, d.z / rz).normalize();
		return q.addScaledVector(n, lift).add(new THREE.Vector3(...center));
	};
}

// The projection on a body of revolution around the y axis : "radius"(y) its radius at a height, "depth" its z over its x
export function revolution(THREE, radius, depth = 1) {
	return (p, lift) => {
		const a = Math.atan2(p.x, p.z / depth);
		const r = radius(p.y);
		return new THREE.Vector3(Math.sin(a) * (r + lift), p.y, Math.cos(a) * (r * depth + lift));
	};
}

// A flat polygon (points [u, v] : u to the right, v up, around the origin) wrapped on a surface ("project") at "at"
// (a point near it : [x, y, z]), seen along its direction "normal" (default : from the y axis through "at", level)
export function decal(THREE, S, parent, project, points, color, at, { lift = 0.008, normal = null, roll = 0 } = {}) {
	const origin = new THREE.Vector3(...at);
	const n = normal ? new THREE.Vector3(...normal).normalize() : new THREE.Vector3(origin.x, 0, origin.z).normalize();
	const right = new THREE.Vector3(0, 1, 0).cross(n);
	if (right.lengthSq() < 1e-6) right.set(1, 0, 0);
	right.normalize();
	const up = n.clone().cross(right);
	const c = Math.cos(roll), s = Math.sin(roll);
	const outline = points.map(([u, v]) => new THREE.Vector2(u * c - v * s, u * s + v * c));
	if (THREE.ShapeUtils.isClockWise(outline)) outline.reverse();
	let triangles = THREE.ShapeUtils.triangulateShape(outline, []).map((t) => t.map((i) => outline[i]));
	for (let k = 0; k < 3; k++) {
		const next = [];
		for (const [a, b, d] of triangles) {
			const ab = a.clone().add(b).multiplyScalar(0.5), bd = b.clone().add(d).multiplyScalar(0.5), da = d.clone().add(a).multiplyScalar(0.5);
			next.push([a, ab, da], [ab, b, bd], [da, bd, d], [ab, bd, da]);
		}
		triangles = next;
	}
	const positions = [];
	for (const t of triangles) {
		for (const v of t) {
			const p = origin.clone().addScaledVector(right, v.x).addScaledVector(up, v.y);
			const q = project(p, lift);
			positions.push(q.x, q.y, q.z);
		}
	}
	const geometry = new THREE.BufferGeometry();
	geometry.setAttribute("position", new THREE.Float32BufferAttribute(positions, 3));
	geometry.computeVertexNormals();
	const mesh = S.part(geometry, color, { flat: true, side: THREE.DoubleSide });
	mesh.userData.noInk = true;
	parent.add(mesh);
	return mesh;
}

// The points of an oval (rx, ry) around (x, y)
export function oval(rx, ry, x = 0, y = 0, n = 18) {
	return Array.from({ length: n }, (_, i) => [x + Math.cos(i / n * Math.PI * 2) * rx, y + Math.sin(i / n * Math.PI * 2) * ry]);
}

// A thick polygon (points [x, y], its thickness along z), curved : its z moved by "curl" times the square of y
export function slab(THREE, S, points, depth, color, { curl = 0, options = {} } = {}) {
	const shape = new THREE.Shape(points.map(([x, y]) => new THREE.Vector2(x, y)));
	let geometry = new THREE.ExtrudeGeometry(shape, { depth, bevelEnabled: true, bevelThickness: depth * 0.35, bevelSize: depth * 0.3, bevelSegments: 2, steps: 1 });
	geometry.translate(0, 0, -depth / 2);
	if (curl) {
		// (Cut finer first : the long triangles of the faces would not bend)
		let p = Array.from(geometry.toNonIndexed().attributes.position.array);
		for (let k = 0; k < 2; k++) {
			const next = [];
			for (let i = 0; i < p.length; i += 9) {
				const a = p.slice(i, i + 3), b = p.slice(i + 3, i + 6), c = p.slice(i + 6, i + 9);
				const mid = (u, v) => u.map((x, j) => (x + v[j]) / 2);
				const ab = mid(a, b), bc = mid(b, c), ca = mid(c, a);
				next.push(...a, ...ab, ...ca, ...ab, ...b, ...bc, ...ca, ...bc, ...c, ...ab, ...bc, ...ca);
			}
			p = next;
		}
		for (let i = 0; i < p.length; i += 3) p[i + 2] += curl * p[i + 1] * p[i + 1];
		geometry = new THREE.BufferGeometry();
		geometry.setAttribute("position", new THREE.Float32BufferAttribute(p, 3));
		geometry.computeVertexNormals();
	}
	return S.part(geometry, color, options);
}

// A leaf standing from its root at the origin : "length" up, "width" across, a midrib on both faces
export function leaf(THREE, S, { length, width, color, rib = null, curl = 0, depth = 0.025, widest = 0.5 }) {
	const w = width / 2;
	const points = [[0, 0], [w * 0.7, length * widest * 0.4], [w, length * widest], [w * 0.7, length * (widest + (1 - widest) * 0.55)], [0, length],
		[-w * 0.7, length * (widest + (1 - widest) * 0.55)], [-w, length * widest], [-w * 0.7, length * widest * 0.4]];
	const group = new THREE.Group();
	group.add(slab(THREE, S, points, depth, color, { curl }));
	if (rib) {
		for (const side of [-1, 1]) {
			for (let i = 0; i < 5; i++) {
				const y = length * (0.12 + i * 0.15);
				const mark = S.box(width * 0.09, length * 0.17, 0.008, rib, 0.4, { flat: true });
				mark.position.set(0, y, curl * y * y + side * (depth * 0.9 + 0.003));
				mark.rotation.x = Math.atan(2 * curl * y);
				mark.userData.noInk = true;
				group.add(mark);
			}
		}
	}
	return group;
}

// A cone from its base at "from" to its tip at "to"
export function spike(THREE, S, from, to, radius, color, sides = 12) {
	const a = new THREE.Vector3(...from), b = new THREE.Vector3(...to);
	const d = b.clone().sub(a);
	const mesh = S.part(new THREE.ConeGeometry(radius, d.length(), sides), color, { facets: false });
	mesh.position.copy(a).addScaledVector(d, 0.5);
	mesh.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), d.normalize());
	return mesh;
}

// A tube along points (a vine, a stem), round at its ends
export function tube(THREE, S, points, radius, color) {
	const curve = new THREE.CatmullRomCurve3(points.map((p) => new THREE.Vector3(...p)));
	const group = new THREE.Group();
	group.add(S.part(new THREE.TubeGeometry(curve, 24, radius, 8), color));
	for (const t of [0, 1]) {
		const cap = S.blob(radius, radius, radius, color);
		cap.position.copy(curve.getPoint(t));
		cap.userData.noInk = true;
		group.add(cap);
	}
	return group;
}

// A part with its lit tone chosen (the warm light of the look greys the blues and the purples)
export function lit(mesh, color) {
	mesh.material.uniforms.lit.value.set(color);
	return mesh;
}
