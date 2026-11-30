// What the scenes of the bugs, the bats and the birds share : flat shapes (wings, crests, blades) cut out of a plate, and
// blocks joined from a point to the next (necks, bones, ribbons). (Not a scene.)

// A flat shape in the x-y plane (points [x, y]), "depth" thick ; "smooth" : its outline a spline ; options : toon()
export function plate(THREE, S, points, color, { depth = 0.03, smooth = false, ...options } = {}) {
	const shape = new THREE.Shape();
	const at = points.map(([x, y]) => new THREE.Vector2(x, y));
	shape.moveTo(at[0].x, at[0].y);
	if (smooth) shape.splineThru([...at.slice(1), at[0]]);
	else for (const p of at.slice(1)) shape.lineTo(p.x, p.y);
	const geometry = new THREE.ExtrudeGeometry(shape, { depth, bevelEnabled: false, curveSegments: 6 });
	geometry.translate(0, 0, -depth / 2);
	geometry.computeVertexNormals();
	return S.part(geometry, color, options);
}

// A soft block from a to b ([x, y, z]), w x h thick
export function beam(THREE, S, a, b, w, color, h = w, options = {}) {
	const from = new THREE.Vector3(...a), to = new THREE.Vector3(...b);
	const piece = S.box(w, h, from.distanceTo(to) + Math.min(w, h) * 0.6, color, 0.45, options);
	piece.position.copy(from).add(to).multiplyScalar(0.5);
	piece.quaternion.setFromUnitVectors(new THREE.Vector3(0, 0, 1), to.sub(from).normalize());
	return piece;
}

// Beams through the points, their thickness from w0 to w1
export function chain(THREE, S, group, points, w0, color, w1 = w0, options = {}) {
	for (let i = 0; i + 1 < points.length; i++) {
		const w = w0 + (w1 - w0) * (points.length < 3 ? 0 : i / (points.length - 2));
		group.add(beam(THREE, S, points[i], points[i + 1], w, color, w, options));
	}
}

// A small accent without outline
export function accent(S, group, w, h, d, color, x, y, z, rz = 0, ry = 0) {
	const mesh = S.box(w, h, d, color, 0.4, { flat: true });
	mesh.position.set(x, y, z);
	mesh.rotation.set(0, ry, rz);
	mesh.userData.noInk = true;
	group.add(mesh);
	return mesh;
}

// A soft block placed
export function block(S, group, [w, h, d], color, [x, y, z], [rx, ry, rz] = [0, 0, 0], round = 0.42, options = {}) {
	const mesh = S.box(w, h, d, color, round, options);
	mesh.position.set(x, y, z);
	mesh.rotation.set(rx, ry, rz);
	group.add(mesh);
	return mesh;
}

// A cone (a spike, a claw, a stinger) from its base to its point
export function spike(THREE, S, group, base, tip, radius, color, sides = 8, options = {}) {
	const from = new THREE.Vector3(...base), to = new THREE.Vector3(...tip);
	const mesh = S.part(new THREE.ConeGeometry(radius, from.distanceTo(to), sides), color, options);
	mesh.position.copy(from).add(to).multiplyScalar(0.5);
	mesh.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), to.sub(from).normalize());
	group.add(mesh);
	return mesh;
}

// The light tone of the parts of a colour chosen by hand (the warm light of style.js greys the purples and the blues) :
// { colour: its light tone }, before S.ink
export function relight(S, root, tones) {
	const list = Object.entries(tones).map(([base, lit]) => [S.toon(base).uniforms.base.value, lit]);
	root.traverse((mesh) => {
		const base = mesh.material?.uniforms?.base?.value;
		if (!base) return;
		for (const [color, lit] of list) if (base.equals(color)) mesh.material.uniforms.lit.value.set(lit);
	});
}
