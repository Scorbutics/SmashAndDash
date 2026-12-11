// The plants of the jungle (the land of the Racines, its look : tools/worldgen/looks) : palms, giant trees on buttress roots,
// ferns, big leaves, heliconias, lianas ; shared by the scenes of the tiles (tiles.js : shapes.tree, shapes.pine of a look) and
// the proposals (proposal_racines.js). kit(THREE, S, C, seed) : C its colours (leaves, palm, fern, trunk, bark, liana,
// groundDeep, flowers : light, base, deep)
export function kit(THREE, S, C, seed = 41) {
	const rand = S.random(seed);
	const mat = (color, o = {}) => S.toon(color, o);
	const mesh = (geometry, color, o = {}) => new THREE.Mesh(geometry, mat(color, o));
	const add = (parent, m, x = 0, y = 0, z = 0) => { m.position.set(x, y, z); parent.add(m); return m; };
	const plain = (m) => { m.userData.noInk = true; return m; };
	// A liana : a hanging vine through the points, small leaves along it
	function liana(parent, points, leaves = true) {
		const curve = new THREE.CatmullRomCurve3(points.map((p) => new THREE.Vector3(...p)));
		add(parent, mesh(new THREE.TubeGeometry(curve, 20, 0.028, 5), C.liana, { steps: 3 }));
		if (!leaves) return;
		const n = Math.floor(curve.getLength() / 0.22);
		for (let i = 1; i < n; i++) {
			const p = curve.getPointAt(i / n);
			const leaf = S.blob(0.09, 0.025, 0.055, rand() < 0.5 ? C.leaves[1] : C.leaves[0], { facets: true });
			leaf.rotation.set(rand() - 0.5, rand() * 6, rand() * 0.8 - 0.4);
			add(parent, leaf, p.x + (rand() - 0.5) * 0.08, p.y, p.z + 0.04);
		}
	}
	// A frond (a palm, a fern) : leaflets along an arching rib, along +x
	const frondGeometry = (length, width, arch = 0.45, droop = 0.9, leaflets = 12) => {
		const positions = [];
		const at = (t) => new THREE.Vector3(length * t, length * (arch * t - droop * t * t), 0);
		for (let i = 0; i < leaflets; i++) {
			const t = (i + 0.5) / leaflets;
			const p = at(t), q = at(t + 0.6 / leaflets);
			const w = width * Math.sin(Math.PI * (0.15 + t * 0.85));
			for (const side of [-1, 1]) {
				const tip = p.clone().add(new THREE.Vector3(length * 0.05, -w * 0.45, side * w));
				positions.push(p.x, p.y, p.z, q.x, q.y, q.z, tip.x, tip.y, tip.z);
			}
		}
		const g = new THREE.BufferGeometry();
		g.setAttribute("position", new THREE.Float32BufferAttribute(positions, 3));
		g.computeVertexNormals();
		return g;
	};
	const crown = (parent, x, y, z, count, length, width, tones, arch = 0.45, droop = 0.9) => {
		const g = new THREE.Group();
		for (let i = 0; i < count; i++) {
			const f = new THREE.Mesh(frondGeometry(length * (0.85 + rand() * 0.3), width, arch, droop), mat(tones[i % tones.length], { facets: true, side: THREE.DoubleSide }));
			f.rotation.y = (i / count) * Math.PI * 2 + rand() * 0.4;
			f.rotation.z = (rand() - 0.3) * 0.3;
			g.add(f);
		}
		S.ink(g, 0.5);
		add(parent, g, x, y, z);
		return g;
	};
	const palm = (parent, x, z, h = 2.6, lean = 0.35, spread = 1.3) => {
		const g = new THREE.Group();
		const a = rand() * 6;
		let base = new THREE.Vector3(0, 0, 0);
		for (let i = 0; i < 7; i++) {
			const t = (i + 1) / 7;
			const top = new THREE.Vector3(Math.cos(a) * lean * t * t * h * 0.4, t * h, Math.sin(a) * lean * t * t * h * 0.4);
			const dir = top.clone().sub(base);
			const piece = mesh(new THREE.CylinderGeometry(0.09 - i * 0.004, 0.11 - i * 0.004, dir.length() * 1.02, 8), i % 2 ? C.trunk : C.bark, { steps: 3 });
			piece.position.copy(base.clone().add(top).multiplyScalar(0.5));
			piece.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), dir.normalize());
			g.add(piece);
			base = top;
		}
		crown(g, base.x, base.y, base.z, 9, spread, 0.22 * spread / 1.3, C.palm, 0.5, 1.0);
		for (let i = 0; i < 3; i++) add(g, S.blob(0.08, 0.08, 0.08, "#8a6a2a"), base.x + Math.cos(i * 2) * 0.1, base.y - 0.1, base.z + Math.sin(i * 2) * 0.1);
		shade(g, 0, 0, 0.6, 0.3);
		add(parent, g, x, 0, z);
		return g;
	};
	const fern = (parent, x, z, s = 1) => crown(parent, x, 0.05, z, 8, 0.7 * s, 0.13 * s, C.fern, 0.9, 1.1);
	// A big-leaf plant : broad oval leaves on stems, tilted out
	const bigLeaf = (parent, x, z, s = 1) => {
		const g = new THREE.Group();
		const count = 4 + Math.floor(rand() * 3);
		for (let i = 0; i < count; i++) {
			const a = (i / count) * Math.PI * 2 + rand() * 0.5;
			const r = (0.3 + rand() * 0.2) * s;
			const stem = mesh(new THREE.CylinderGeometry(0.015, 0.02, r * 1.6, 5), C.leaves[2], { steps: 3 });
			stem.position.set(Math.cos(a) * r * 0.4, r * 0.75, Math.sin(a) * r * 0.4);
			stem.rotation.set(Math.sin(a) * 0.5, 0, -Math.cos(a) * 0.5);
			g.add(stem);
			const leaf = S.blob(r, 0.03, r * 0.6, rand() < 0.4 ? C.leaves[0] : C.leaves[1], { facets: true });
			leaf.position.set(Math.cos(a) * r * 1.1, r * 1.45, Math.sin(a) * r * 1.1);
			leaf.rotation.set(Math.sin(a) * 0.6, -a, -Math.cos(a) * 0.6);
			g.add(leaf);
			// Its vein
			const vein = plain(S.box(r * 1.6, 0.012, 0.02, C.leaves[2], 0.3, { flat: true }));
			vein.position.set(0, 0.03, 0);
			leaf.add(vein);
		}
		S.ink(g, 0.7);
		add(parent, g, x, 0, z);
	};
	// Red and orange flowers (heliconias : beaks up a stem) among their leaves
	const flowers = (parent, x, z) => {
		const g = new THREE.Group();
		for (let i = 0; i < 3; i++) {
			const sx = (rand() - 0.5) * 0.4, sz = (rand() - 0.5) * 0.3, h = 0.5 + rand() * 0.3;
			add(g, mesh(new THREE.CylinderGeometry(0.015, 0.02, h, 5), C.leaves[2], { steps: 3 }), sx, h / 2, sz);
			const color = C.flowers[Math.floor(rand() * 3)];
			for (let k = 0; k < 4; k++) {
				const beak = mesh(new THREE.ConeGeometry(0.04, 0.16, 5), color, { steps: 3 });
				beak.rotation.z = (k % 2 ? 1 : -1) * 1.1;
				add(g, beak, sx + (k % 2 ? 0.06 : -0.06), h - 0.05 - k * 0.09, sz);
			}
			const leaf = S.blob(0.22, 0.02, 0.08, C.leaves[1], { facets: true });
			leaf.rotation.set(0, rand() * 6, 0.5);
			add(g, leaf, sx, 0.25, sz);
		}
		S.ink(g, 0.6);
		add(parent, g, x, 0, z);
	};
	// A soft shadow on the ground
	function shade(parent, x, z, rx, rz) {
		const s = plain(S.part(new THREE.CircleGeometry(1, 24), C.groundDeep, { flat: true }));
		s.rotation.x = -Math.PI / 2;
		s.scale.set(rx, rz, 1);
		s.userData.noShadow = true;
		add(parent, s, x, 0.003, z);
	}
	// A giant tree : a pale trunk on buttress roots (fins), boughs, a wide layered canopy (deep under, bright on top),
	// lianas hanging from it
	const giant = (parent, x, z, h = 4.6, y0 = 0) => {
		const g = new THREE.Group();
		add(g, mesh(new THREE.CylinderGeometry(0.3, 0.42, h * 0.78, 11), C.trunk, { steps: 3 }), 0, h * 0.39, 0);
		const fins = 6;
		for (let i = 0; i < fins; i++) {
			const reach = 0.9 + rand() * 0.5, high = 1.0 + rand() * 0.6;
			const shape = new THREE.Shape();
			shape.moveTo(0.2, 0);
			shape.lineTo(reach, 0);
			shape.quadraticCurveTo(0.42, 0.18, 0.26, high);
			shape.closePath();
			const fin = mesh(new THREE.ExtrudeGeometry(shape, { depth: 0.12, bevelEnabled: false }), i % 2 ? C.trunk : C.bark, { steps: 3 });
			fin.geometry.translate(0, 0, -0.06);
			fin.rotation.y = (i / fins) * Math.PI * 2 + rand() * 0.4;
			g.add(fin);
		}
		const ends = [];
		for (let b = 0; b < 5; b++) {
			const a = (b / 5) * Math.PI * 2 + rand();
			const from = new THREE.Vector3(0, h * (0.62 + rand() * 0.14), 0);
			const dir = new THREE.Vector3(Math.cos(a), 0.55, Math.sin(a) * 0.8).normalize();
			const length = 1.2 + rand() * 0.5;
			const bough = mesh(new THREE.CylinderGeometry(0.07, 0.15, length, 7), C.trunk, { steps: 3 });
			bough.position.copy(from.clone().addScaledVector(dir, length / 2));
			bough.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), dir);
			g.add(bough);
			ends.push(from.clone().addScaledVector(dir, length));
		}
		ends.push(new THREE.Vector3(0, h * 0.85, 0));
		for (const end of ends) {
			for (let k = 0; k < 5; k++) {
				const r = 0.5 + rand() * 0.35;
				const up = rand();
				const color = up > 0.72 ? C.leaves[0] : (up > 0.3 ? C.leaves[1] : C.leaves[2]);
				const c = S.clump(r, color, rand, 1);
				c.scale.set(1.15, 0.8, 1.1);
				c.position.set(end.x + (rand() - 0.5) * 1.1, end.y + (up - 0.35) * 0.8, end.z + (rand() - 0.5) * 1.0);
				c.rotation.set(rand() * 3, rand() * 3, rand() * 3);
				g.add(c);
			}
		}
		S.ink(g);
		for (let i = 0; i < 5; i++) {
			const e = ends[i];
			const drop = 1.2 + rand() * (h * 0.5);
			liana(g, [[e.x * 0.8, e.y - 0.3, e.z * 0.8], [e.x * 0.85 + 0.1, e.y - drop * 0.5, e.z * 0.85 + 0.15], [e.x * 0.8, e.y - drop, e.z * 0.8 + 0.1]]);
		}
		shade(g, 0.2, 0.2, 2.2, 1.4);
		add(parent, g, x, y0, z);
		g.rotation.y = rand() * 6;
		return g;
	};

	// ------------------------------------------------------------------ the buildings
	return { palm, giant, fern, bigLeaf, flowers, crown, liana, shade, rand };
}
