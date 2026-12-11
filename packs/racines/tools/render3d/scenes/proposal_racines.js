// A design proposal of a land with its own tileset : les Racines, a jungle valley over the ruins of an old culture of
// carved stone (stepped temples, plazas paved with meanders, stelae), overgrown : giant trees on buttress roots, lianas
// over the stones, ferns, palms, big leaves, red flowers, moss ; a waterfall off a terrace into a pool, a channel lined
// with stone ; a village house of the same culture (stone base, oval walls, steep thatch). Renders only (no tile yet).
// Views (as scenes/proposal.js) : the map (the camera of the game, 16 x 12 blocks), a diorama (3/4, the same place),
// plates (the paving, the plants, the water, the buildings).
//   node tools/render3d/render.mjs proposal_racines --option brush=1 --out build/design/racines
import { mergeGeometries } from "three/addons/utils/BufferGeometryUtils.js";
import { tuft } from "/scenes/grass.js";
import { build as hero } from "/scenes/hero.js";

const OBLIQUE = 0.8;

// The palette of the land : jungle greens, ochre stone and its moss, a blue violet water
const C = {
	ground: "#5aa62e", groundDeep: "#3f8a2a", dirt: "#b8824a",
	leaves: ["#9ad438", "#3f9a2c", "#226c36"], palm: ["#b8e04a", "#5cb036", "#2c7a30"], fern: ["#8ccf3a", "#3f9a30"],
	stone: "#dcbc84", stoneLight: "#efd6a0", stoneDeep: "#b08a58", joint: "#8e7048", carve: "#f4e2b4",
	moss: "#6aae34", mossDeep: "#3f862c", trunk: "#8c7a62", bark: "#6a5a48", liana: "#4f7a2a",
	water: "#4a5cc8", waterLight: "#8fa6f2", fall: "#a8c8f4", foam: "#ffffff",
	plaster: "#ecd4a4", band: "#c8563c", thatch: ["#e8c46a", "#c89c48", "#8e6a2c"], opening: "#3a2a1e",
	flowers: ["#e8463c", "#f08a2c", "#ffc83a"],
};

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const rand = S.random(41);
	const mat = (color, o = {}) => S.toon(color, o);
	const mesh = (geometry, color, o = {}) => new THREE.Mesh(geometry, mat(color, o));
	const add = (parent, m, x = 0, y = 0, z = 0) => { m.position.set(x, y, z); parent.add(m); return m; };
	const plain = (m) => { m.userData.noInk = true; return m; };
	// A rounded box between two corners
	const block = (parent, [x0, y0, z0], [x1, y1, z1], color, round = 0.12, o = {}) => add(parent, S.box(x1 - x0, y1 - y0, z1 - z0, color, round, { steps: 3, ...o }), (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2);

	// ------------------------------------------------------------------ grounds and flat shapes
	const flat = (parent, shape, material, y = 0.004) => {
		material.side = THREE.DoubleSide;
		const m = new THREE.Mesh(new THREE.ShapeGeometry(shape, 24), material);
		m.rotation.x = Math.PI / 2;
		m.position.y = y;
		m.userData.noInk = true;
		m.userData.noShadow = true;
		parent.add(m);
		return m;
	};
	const poly = (points) => new THREE.Shape(points.map(([x, z]) => new THREE.Vector2(x, z)));
	const ellipse = (cx, cz, rx, rz, wobble = 0.1, n = 32) => poly(Array.from({ length: n }, (_, i) => {
		const a = (i / n) * Math.PI * 2;
		const r = 1 + wobble * Math.sin(a * 3 + cx) + wobble * 0.5 * Math.cos(a * 5 + cz);
		return [cx + Math.cos(a) * rx * r, cz + Math.sin(a) * rz * r];
	}));
	const ground = (parent, w, d, color) => {
		const m = new THREE.Mesh(new THREE.PlaneGeometry(w, d), mat(color, { pattern: "grass" }));
		m.rotation.x = -Math.PI / 2;
		m.userData.noInk = true;
		m.userData.noShadow = true;
		parent.add(m);
		return m;
	};

	// ------------------------------------------------------------------ carved stone
	// A meander (the running key) : "n" cells along u, a cell "cell" wide, its lines "wd" wide, raised "depth" ; in the
	// plane u (x), v (y), the relief towards +z ; a line along each edge of the band
	const KEY = [[0.12, 0], [0.12, 0.84], [0.86, 0.84], [0.86, 0.22], [0.38, 0.22], [0.38, 0.6], [0.62, 0.6]];
	const fretGeometry = (n, cell = 0.5, wd = 0.07, depth = 0.04) => {
		const parts = [];
		const segment = ([u1, v1], [u2, v2]) => {
			const g = new THREE.BoxGeometry(Math.abs(u2 - u1) + wd, Math.abs(v2 - v1) + wd, depth);
			g.translate((u1 + u2) / 2, (v1 + v2) / 2, depth / 2);
			parts.push(g);
		};
		const inner = cell * 0.78, pad = cell * 0.11;
		for (let i = 0; i < n; i++) {
			const pts = KEY.map(([u, v]) => [i * cell + u * cell, pad + v * inner]);
			for (let k = 0; k + 1 < pts.length; k++) segment(pts[k], pts[k + 1]);
		}
		segment([0, 0.02], [n * cell, 0.02]);
		segment([0, cell - 0.02], [n * cell, cell - 0.02]);
		return mergeGeometries(parts);
	};
	// A band of meanders on a vertical face (facing +z), its bottom left corner at (x, y, z)
	const fretWall = (parent, x, y, z, n, cell = 0.4, color = C.carve) => {
		const m = add(parent, mesh(fretGeometry(n, cell, cell * 0.13, 0.035), color, { steps: 3 }), x, y, z);
		S.ink(m, 0.4);
		return m;
	};
	// A band of meanders on the ground, along x (from x, its far edge at z) or along z ("alongZ" : from z, its left edge at x)
	const fretGround = (parent, x, z, n, cell = 0.5, alongZ = false, y = 0.06) => {
		const g = new THREE.Group();
		const back = add(g, S.box(n * cell, 0.06, cell, C.stoneDeep, 0.08, { steps: 3 }), n * cell / 2, -0.03, -cell / 2);
		back.userData.noInk = true;
		const m = add(g, mesh(fretGeometry(n, cell), C.carve, { steps: 3 }), 0, 0, 0);
		m.rotation.x = -Math.PI / 2;
		S.ink(m, 0.35);
		g.position.set(x, y, z);
		if (alongZ) g.rotation.y = Math.PI / 2;
		parent.add(g);
		return g;
	};
	// Paving : square slabs (two tones) over their joints, a few missing (the grass through), moss on some
	const paving = (parent, x0, z0, x1, z1, size = 0.5, holes = 0.06) => {
		flat(parent, poly([[x0, z0], [x1, z0], [x1, z1], [x0, z1]]), mat(C.joint), 0.005);
		const tones = [[], []];
		for (let x = x0; x < x1 - 0.01; x += size) {
			for (let z = z0; z < z1 - 0.01; z += size) {
				if (rand() < holes) { if (rand() < 0.6) grassTuft(parent, x + size / 2, z + size / 2, 0.4); continue; }
				const g = new THREE.BoxGeometry(Math.min(size, x1 - x) - 0.05, 0.06, Math.min(size, z1 - z) - 0.05);
				g.translate(x + Math.min(size, x1 - x) / 2, 0.03, z + Math.min(size, z1 - z) / 2);
				tones[rand() < 0.35 ? 1 : 0].push(g);
			}
		}
		tones.forEach((list, i) => { if (list.length) parent.add(plain(mesh(mergeGeometries(list), i ? C.stoneLight : C.stone, { steps: 3 }))); });
		for (let i = 0; i < (x1 - x0) * (z1 - z0) * 0.12; i++) {
			flat(parent, ellipse(x0 + rand() * (x1 - x0), z0 + rand() * (z1 - z0), 0.2 + rand() * 0.3, 0.12 + rand() * 0.15, 0.25, 12), mat(C.moss, { pattern: "grass" }), 0.065);
		}
	};
	// Moss on a stone : soft flattened clumps
	const moss = (parent, x, y, z, r = 0.16) => {
		const m = S.clump(r, rand() < 0.5 ? C.moss : C.mossDeep, rand, 0);
		m.scale.set(1.3, 0.45, 1);
		add(parent, m, x, y, z);
	};
	// A wall of carved blocks between x0 and x1 (its front at z), "courses" rows of blocks "ch" high, a band of
	// meanders along its top
	const wall = (parent, x0, x1, z, courses = 1, ch = 0.4, depth = 0.4, frieze = true) => {
		for (let r = 0; r < courses; r++) {
			let x = x0 - (r % 2) * 0.3;
			while (x < x1 - 0.05) {
				const w = Math.min(0.55 + rand() * 0.25, x1 - Math.max(x, x0));
				const a = Math.max(x, x0);
				block(parent, [a + 0.02, r * ch, z - depth], [a + w - 0.02, (r + 1) * ch - 0.02, z], rand() < 0.3 ? C.stoneLight : C.stone, 0.1, { facets: false });
				x = a + w;
			}
		}
		const top = courses * ch;
		if (frieze) {
			block(parent, [x0 - 0.04, top, z - depth - 0.04], [x1 + 0.04, top + 0.3, z + 0.04], C.stoneDeep, 0.08);
			const n = Math.floor((x1 - x0) / 0.3);
			fretWall(parent, x0 + (x1 - x0 - n * 0.3) / 2, top + 0.0, z + 0.04, n, 0.3);
		}
		for (let i = 0; i < (x1 - x0) * 0.8; i++) moss(parent, x0 + rand() * (x1 - x0), top + (frieze ? 0.3 : 0), z - depth / 2, 0.12 + rand() * 0.08);
		return top + (frieze ? 0.3 : 0);
	};
	// A stela : a tall carved slab (a figure of glyphs in low relief), a round altar stone before it
	const stela = (parent, x, z, h = 1.4) => {
		block(parent, [x - 0.38, 0, z - 0.25], [x + 0.38, 0.16, z + 0.25], C.stoneDeep, 0.15);
		block(parent, [x - 0.28, 0.16, z - 0.14], [x + 0.28, 0.16 + h, z + 0.14], C.stone, 0.1);
		// The glyphs : rows of small cartouches, a head at the top
		for (let r = 0; r < 4; r++) {
			for (const s of [-1, 1]) {
				const g = block(parent, [x + s * 0.12 - 0.09, 0.3 + r * 0.24, z + 0.14], [x + s * 0.12 + 0.09, 0.48 + r * 0.24, z + 0.17], C.carve, 0.3);
				S.ink(g, 0.4);
			}
		}
		add(parent, S.blob(0.16, 0.18, 0.04, C.carve), x, 0.16 + h - 0.22, z + 0.15);
		add(parent, mesh(new THREE.CylinderGeometry(0.28, 0.3, 0.22, 14), C.stoneLight, { steps: 3 }), x, 0.11, z + 0.55);
		moss(parent, x - 0.1, 0.16 + h, z, 0.14);
		liana(parent, [[x + 0.26, 0.16 + h, z + 0.1], [x + 0.32, 1.0, z + 0.2], [x + 0.2, 0.4, z + 0.18], [x + 0.3, 0.05, z + 0.3]]);
	};

	// ------------------------------------------------------------------ plants
	const grassTuft = (parent, x, z, s = 1) => {
		const t = tuft(THREE, S, rand, 7);
		t.scale.setScalar(s);
		add(parent, t, x, 0, z);
	};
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
	const palm = (parent, x, z, h = 2.6, lean = 0.35) => {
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
		crown(g, base.x, base.y, base.z, 9, 1.3, 0.22, C.palm, 0.5, 1.0);
		for (let i = 0; i < 3; i++) add(g, S.blob(0.08, 0.08, 0.08, "#8a6a2a"), base.x + Math.cos(i * 2) * 0.1, base.y - 0.1, base.z + Math.sin(i * 2) * 0.1);
		shade(g, 0, 0, 0.6, 0.3);
		add(parent, g, x, 0, z);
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
		if (options.kit) return; // (the structures of the game : the ground of the world under them)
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
	// The stepped temple : tiers of carved stone, a stair up its front between two ramps, a shrine on top under a
	// roof comb, meanders on the tiers, moss and plants on the ledges, lianas down its face
	const temple = (parent, cx, cz, w = 5.2, d = 4.4, tiers = 4, th = 0.62, inset = 0.55) => {
		const g = new THREE.Group();
		for (let i = 0; i < tiers; i++) {
			const tw = w - 2 * inset * i, td = d - 2 * inset * i;
			block(g, [-tw / 2, i * th, -td / 2], [tw / 2, (i + 1) * th - 0.08, td / 2], C.stone, 0.06);
			block(g, [-tw / 2 - 0.04, (i + 1) * th - 0.1, -td / 2 - 0.04], [tw / 2 + 0.04, (i + 1) * th, td / 2 + 0.04], C.stoneLight, 0.1);
			// A meander on each side of the stair
			const n = Math.floor((tw / 2 - 0.9) / 0.32);
			if (n > 0) for (const s of [-1, 1]) fretWall(g, s < 0 ? -tw / 2 + 0.12 : 0.78, i * th + 0.16, td / 2, n, 0.32);
			// Moss and small plants on the ledge
			for (let k = 0; k < 4; k++) {
				const lx = (rand() - 0.5) * (tw - 0.4);
				if (Math.abs(lx) < 0.9) continue;
				if (rand() < 0.5) moss(g, lx, (i + 1) * th, td / 2 - 0.2, 0.18);
				else fern(g, lx, td / 2 - 0.3, 0.6).position.y = (i + 1) * th;
			}
		}
		const top = tiers * th, front = d / 2 - inset * (tiers - 1), start = d / 2 + 0.35;
		const steps = 12, run = start - front, sh = top / steps, sd = run / steps;
		for (let k = 0; k < steps; k++) block(g, [-0.62, 0, start - (k + 1) * sd], [0.62, (k + 1) * sh, start - k * sd], k % 2 ? C.stoneLight : C.stone, 0.08);
		const length = Math.hypot(run, top);
		for (const s of [-1, 1]) {
			const ramp = S.box(0.24, 0.2, length, C.stoneDeep, 0.2, { steps: 3 });
			ramp.rotation.x = Math.atan2(top, run);
			add(g, ramp, s * 0.74, top / 2 + 0.1, (start + front) / 2);
		}
		// The shrine
		const sd2 = d - 2 * inset * (tiers - 1);
		block(g, [-0.75, top, -sd2 / 2 + 0.1], [0.75, top + 0.85, sd2 / 2 - 0.15], C.stoneLight, 0.06);
		block(g, [-0.22, top, sd2 / 2 - 0.16], [0.22, top + 0.58, sd2 / 2 - 0.13], C.opening, 0.1, { flat: true });
		block(g, [-0.85, top + 0.85, -sd2 / 2], [0.85, top + 1.0, sd2 / 2 - 0.05], C.stoneDeep, 0.1);
		fretWall(g, -0.8, top + 0.65, sd2 / 2 - 0.13, 5, 0.32 * 1.0 - 0.0);
		block(g, [-0.55, top + 1.0, -0.12], [0.55, top + 1.7, 0.02], C.stone, 0.08);
		for (const s of [-0.3, 0, 0.3]) block(g, [s - 0.08, top + 1.2, 0.02], [s + 0.08, top + 1.45, 0.04], C.opening, 0.2, { flat: true });
		moss(g, -0.4, top + 1.0, 0.2, 0.2);
		moss(g, 0.5, top + 1.7, -0.05, 0.12);
		// Lianas down the face, from the shrine and the upper corners
		for (const s of [-1, 1]) {
			const x0 = s * (w / 2 - inset * (tiers - 1));
			liana(g, [[x0, top, front], [x0 + s * 0.2, top - th, front + inset + 0.1], [x0 + s * 0.35, th * 1.5, front + inset * 2.2], [x0 + s * 0.4, th * 0.5, d / 2 + 0.1]]);
		}
		liana(g, [[0.7, top + 0.95, sd2 / 2 - 0.1], [0.8, top + 0.3, sd2 / 2 + 0.1], [1.0, top - 0.6, front + 0.5]]);
		g.position.set(cx, 0, cz);
		parent.add(g);
		return g;
	};
	// A village house : a platform of stone, oval walls of plaster with a red band, a steep thatch in rows, a ridge
	const house = (parent, x, z) => {
		const g = new THREE.Group();
		block(g, [-1.5, 0, -1.1], [1.5, 0.3, 1.1], C.stone, 0.08);
		for (let k = 0; k < 3; k++) block(g, [-0.4, 0, 1.1 + k * 0.12], [0.4, 0.3 - k * 0.1, 1.22 + k * 0.12], C.stoneLight, 0.15);
		const walls = mesh(new THREE.CylinderGeometry(1, 1, 0.9, 24), C.plaster, { pattern: "plaster" });
		walls.scale.set(1.15, 1, 0.75);
		add(g, walls, 0, 0.75, 0);
		const band = mesh(new THREE.CylinderGeometry(1.01, 1.01, 0.12, 24), C.band, { steps: 3 });
		band.scale.set(1.15, 1, 0.75);
		add(g, band, 0, 0.5, 0);
		block(g, [-0.24, 0.3, 0.66], [0.24, 1.05, 0.76], C.opening, 0.1, { flat: true });
		fretWall(g, -0.5, 1.02, 0.74, 3, 0.33);
		for (let r = 0; r < 4; r++) {
			const radius = 1.45 - r * 0.32, height = 0.7;
			const layer = mesh(new THREE.ConeGeometry(radius, height, 20, 1, true), C.thatch[r % 2 ? 1 : 0], { steps: 3, side: THREE.DoubleSide });
			layer.scale.set(1.15, 1, 0.8);
			add(g, layer, 0, 1.45 + r * 0.38, 0);
		}
		block(g, [-0.3, 2.55, -0.08], [0.3, 2.68, 0.08], C.thatch[2], 0.4);
		shade(g, 0.1, 0.2, 1.9, 1.4);
		g.position.set(x, 0, z);
		parent.add(g);
		return g;
	};
	// A terrace of carved stone (x0 .. x1, z0 .. z1, h high) : its walls of blocks, grass on top
	const terrace = (parent, x0, z0, x1, z1, h) => {
		plain(block(parent, [x0, 0, z0], [x1 - 0.05, h - 0.05, z1 - 0.05], C.stoneDeep, 0.02));
		const top = add(parent, mesh(new THREE.BoxGeometry(x1 - x0, 0.08, z1 - z0), C.ground, { pattern: "grass" }), (x0 + x1) / 2, h - 0.04, (z0 + z1) / 2);
		top.userData.noInk = true;
		wall(parent, x0, x1, z1 + 0.02, 2, (h - 0.18) / 2, 0.25, false);
		block(parent, [x0, h - 0.18, z1 - 0.2], [x1, h, z1 + 0.06], C.stoneLight, 0.15);
		// Its side (facing +x) : blocks
		for (let z = z0; z < z1; z += 0.7) block(parent, [x1 - 0.2, 0, z + 0.02], [x1 + 0.02, h - 0.04, Math.min(z + 0.68, z1)], rand() < 0.3 ? C.stoneLight : C.stone, 0.08);
	};
	// Water : flat, its light band, white ripples
	const water = (parent, shape, y = 0.012) => {
		flat(parent, shape, mat(C.water), y);
		const pts = shape.getPoints(32);
		const cx = pts.reduce((a, p) => a + p.x, 0) / pts.length, cz = pts.reduce((a, p) => a + p.y, 0) / pts.length;
		flat(parent, new THREE.Shape(pts.map((p) => new THREE.Vector2(cx + (p.x - cx) * 0.55 - 0.1, cz + (p.y - cz) * 0.4 - 0.08))), mat(C.waterLight, { flat: true }), y + 0.002);
	};
	const ripples = (parent, x, z, rx, rz, n, y = 0.02) => {
		for (let i = 0; i < n; i++) {
			const r = plain(mesh(new THREE.TorusGeometry(0.1 + rand() * 0.08, 0.012, 4, 16, Math.PI * 0.8), "#ffffff", { flat: true }));
			r.rotation.x = -Math.PI / 2;
			add(parent, r, x + (rand() - 0.5) * rx, y, z + (rand() - 0.5) * rz);
		}
	};
	// A waterfall off a ledge : the falling sheet (front at z, top at y), white streaks, foam at its foot
	const waterfall = (parent, x, z, y, w = 0.7) => {
		const sheet = add(parent, S.box(w, y, 0.08, C.fall, 0.2, { steps: 3 }), x, y / 2, z);
		sheet.userData.noShadow = true;
		for (let i = 0; i < 6; i++) {
			const sx = x - w / 2 + 0.08 + rand() * (w - 0.16), len = y * (0.4 + rand() * 0.5);
			plain(add(parent, S.box(0.035, len, 0.02, "#ffffff", 0.4, { flat: true }), sx, y - len / 2 - rand() * 0.1, z + 0.05));
		}
		for (let i = 0; i < 7; i++) add(parent, S.clump(0.12 + rand() * 0.08, "#ffffff", rand, 0), x - w / 2 + rand() * w, 0.05, z + 0.12 + rand() * 0.25);
	};
	// A pool rimmed with stones
	const pool = (parent, cx, cz, rx, rz) => {
		water(parent, ellipse(cx, cz, rx, rz, 0.05));
		ripples(parent, cx, cz + rz * 0.2, rx, rz * 0.8, 5);
		const n = Math.round((rx + rz) * 6);
		for (let i = 0; i < n; i++) {
			const a = (i / n) * Math.PI * 2;
			if (a > 4.2 && a < 5.2) continue;
			const b = S.box(0.34, 0.16, 0.24, rand() < 0.3 ? C.stoneLight : C.stone, 0.25, { steps: 3 });
			b.rotation.y = -a;
			add(parent, b, cx + Math.cos(a) * (rx + 0.12), 0.08, cz + Math.sin(a) * (rz + 0.12));
			if (rand() < 0.3) moss(parent, cx + Math.cos(a) * (rx + 0.12), 0.16, cz + Math.sin(a) * (rz + 0.12), 0.1);
		}
	};
	// A channel lined with stone along the points (x, z), "w" wide
	const channel = (parent, points, w = 0.6, y = 0) => {
		for (let i = 0; i + 1 < points.length; i++) {
			const [ax, az] = points[i], [bx, bz] = points[i + 1];
			const len = Math.hypot(bx - ax, bz - az), angle = Math.atan2(bx - ax, bz - az);
			const g = new THREE.Group();
			g.position.set((ax + bx) / 2, y, (az + bz) / 2);
			g.rotation.y = angle;
			const wm = add(g, plain(S.box(w, 0.02, len + w * 0.5, C.water, 0.1, { flat: true })), 0, 0.012, 0);
			wm.userData.noShadow = true;
			plain(add(g, S.box(w * 0.3, 0.022, len, C.waterLight, 0.3, { flat: true }), -w * 0.1, 0.015, 0));
			for (const s of [-1, 1]) {
				for (let k = 0; k < len / 0.5; k++) add(g, S.box(0.16, 0.14, Math.min(0.48, len - k * 0.5), k % 2 ? C.stone : C.stoneLight, 0.2, { steps: 3 }), s * (w / 2 + 0.08), 0.07, -len / 2 + k * 0.5 + 0.25);
			}
			parent.add(g);
		}
	};
	// Steps down a terrace : from its edge at zTop (h high), towards +z, two cheeks of stone
	const stairs = (parent, x0, x1, zTop, h, n) => {
		for (let k = 0; k < n; k++) block(parent, [x0, 0, zTop + k * 0.24], [x1, h * (n - k) / n, zTop + (k + 1) * 0.24], k % 2 ? C.stoneLight : C.stone, 0.1);
		for (const x of [x0 - 0.14, x1]) block(parent, [x, 0, zTop - 0.05], [x + 0.14, h * 0.6, zTop + n * 0.24], C.stoneDeep, 0.15);
		moss(parent, x0 - 0.07, h * 0.6, zTop + 0.3, 0.12);
	};
	// A fallen carved block, mossy
	const fallen = (parent, x, z, r = 0) => {
		const b = add(parent, S.box(0.7, 0.4, 0.45, C.stone, 0.12, { steps: 3 }), x, 0.16, z);
		b.rotation.set(0.15, r, 0.1);
		fretWall(b, -0.3, -0.12, 0.23, 2, 0.3);
		moss(parent, x, 0.38, z, 0.16);
	};

	// (The pieces of the land, for the structures of the game : scenes/structures.js)
	if (options.kit) return { kit: { C, add, mesh, block, plain, flat, poly, ellipse, fretWall, fretGround, paving, moss, wall, stela, liana, crown, palm, fern, bigLeaf, flowers, grassTuft, shade, giant, temple, house, pool, channel, stairs, fallen } };

	// ------------------------------------------------------------------ the place (the map, the diorama) : 16 x 12 blocks
	const place = new THREE.Group();
	root.add(place);
	ground(place, 70, 50, C.ground);
	// The shade of the canopy : deeper patches of green
	for (let i = 0; i < 26; i++) flat(place, ellipse(-9 + rand() * 18, -7 + rand() * 14, 0.5 + rand() * 1.2, 0.3 + rand() * 0.6, 0.2, 16), mat(C.groundDeep, { pattern: "grass" }), 0.002);
	// The plaza before the temple : meanders round it, slabs inside, a path down to the front
	temple(place, -1.4, -3.6);
	paving(place, -3.7, -1.1, 1.1, 2.1);
	fretGround(place, -4.2, 2.6, 12, 0.5);
	fretGround(place, -4.2, 2.1, 7, 0.5, true);
	fretGround(place, 1.1, 2.1, 7, 0.5, true);
	flat(place, poly([[-0.9, 2.5], [0.9, 2.5], [1.1, 4.2], [0.7, 6.6], [-0.9, 6.6], [-1.2, 4.0]]), mat(C.dirt, { pattern: "dirt" }), 0.004);
	paving(place, -0.6, 2.6, 0.6, 6.6, 0.6, 0.2);
	wall(place, -4.2, -1.0, 3.3, 1, 0.38, 0.4);
	wall(place, 0.95, 1.8, 3.3, 1, 0.38, 0.4);
	stela(place, -3.3, -0.5);
	stela(place, 2.4, 0.1);
	// The terrace on the left, its stream falling into the pool, the channel down to the front
	terrace(place, -9, -7, -4.7, 0.4, 1.0);
	channel(place, [[-6.5, -3.2], [-6.5, 0.4]], 0.62, 0.98);
	stairs(place, -8.7, -7.8, 0.4, 1.0, 5);
	waterfall(place, -6.5, 0.5, 1.0);
	pool(place, -6.4, 1.6, 1.15, 0.7);
	channel(place, [[-5.6, 2.1], [-5.0, 3.6], [-4.9, 6.8]], 0.55);
	ripples(place, -5.0, 4.6, 0.2, 2.0, 4);
	// The village house on the right, a giant tree behind it, ruins in the undergrowth
	house(place, 5.2, -2.3);
	giant(place, 3.0, -5.9, 4.8);
	giant(place, 6.9, 2.7, 4.4);
	giant(place, -7.4, -4.6, 4.6, 1.0);
	palm(place, 4.1, 4.9, 2.8);
	palm(place, -2.9, 5.2, 2.4);
	palm(place, 7.6, -4.8, 2.6);
	{
		const up = new THREE.Group();
		up.position.y = 1.0;
		place.add(up);
		palm(up, -5.5, -2.2, 2.2);
	}
	fallen(place, 3.6, 1.6, 0.4);
	fallen(place, 4.5, 0.6, -0.3);
	fallen(place, -2.6, 4.6, 1.2);
	// The undergrowth : ferns, big leaves, flowers, tufts, away from the stones and the water
	const free = (x, z) => !(x > -4.5 && x < 2.2 && z > -6.3 && z < 3.5) && !(x > -1.3 && x < 1.3 && z > 3.3) && !(x > 3.4 && x < 7.0 && z > -3.6 && z < -0.8)
		&& !(x < -4.4 && z < 0.7) && !(x > -7.8 && x < -4.3 && z > 0.6) && !(x > 3.2 && x < 4.9 && z > 0.2 && z < 2.1) && !(x < -7.4 && z > 0.2 && z < 2.0);
	for (let i = 0; i < 150; i++) {
		const x = -8.5 + rand() * 17, z = -6.5 + rand() * 13.5;
		if (!free(x, z)) continue;
		const k = rand();
		if (k < 0.3) fern(place, x, z, 0.8 + rand() * 0.5);
		else if (k < 0.55) bigLeaf(place, x, z, 0.8 + rand() * 0.5);
		else if (k < 0.68) flowers(place, x, z);
		else grassTuft(place, x, z, 0.8 + rand() * 0.6);
	}
	// On the terrace
	for (let i = 0; i < 14; i++) {
		const x = -8.6 + rand() * 3.7, z = -6.6 + rand() * 6.8;
		if (Math.abs(x + 6.5) < 0.6) continue;
		const p = new THREE.Group();
		p.position.y = 1.0;
		place.add(p);
		const k = rand();
		if (k < 0.4) fern(p, x, z, 0.8);
		else if (k < 0.75) bigLeaf(p, x, z, 0.8);
		else flowers(p, x, z);
	}
	liana(place, [[-4.75, 1.0, -1.0], [-4.6, 0.6, -0.4], [-4.55, 0.2, 0.1]]);
	liana(place, [[-7.6, 1.0, 0.42], [-7.5, 0.55, 0.55], [-7.65, 0.1, 0.6]]);
	const h = hero(THREE, S);
	h.pose({ row: 2, column: 1 });
	add(place, h.root, 0.0, 0.06, 3.9);

	// ------------------------------------------------------------------ the plates, far away
	const plates = new THREE.Group();
	plates.position.set(100, 0, 0);
	root.add(plates);
	const plate = (x, z, w, d) => {
		const g = new THREE.Group();
		g.position.set(x, 0, z);
		ground(g, w + 6, d + 6, C.ground);
		plates.add(g);
		return g;
	};
	{
		// The paving : slabs, a band of meanders each way, a broken corner, a stela, a wall
		const g = plate(0, 0, 9, 4);
		paving(g, -4.2, -1.6, -1.2, 1.4);
		fretGround(g, -1.0, 0.4, 5, 0.5);
		fretGround(g, -1.0, 1.4, 2, 0.5, true);
		stela(g, 2.6, -0.4);
		wall(g, 1.3, 4.3, 1.6, 1, 0.38, 0.4);
	}
	{
		// The plants : a palm, ferns, big leaves, flowers, moss on a block, a liana on a post
		const g = plate(0, 6, 10, 4);
		palm(g, -3.6, 0.6, 2.4);
		fern(g, -1.8, 0.4);
		bigLeaf(g, -0.4, 0.4, 1.1);
		flowers(g, 1.0, 0.4);
		grassTuft(g, 2.0, 0.6);
		fallen(g, 3.0, 0.4);
		block(g, [3.9, 0, 0], [4.3, 1.4, 0.4], C.stone, 0.1);
		liana(g, [[4.0, 1.4, 0.42], [4.3, 0.9, 0.5], [4.1, 0.3, 0.46], [4.25, 0.02, 0.6]]);
	}
	{
		// The water : a terrace, its waterfall, the pool, a channel
		const g = plate(0, 12, 8, 6);
		terrace(g, -4, -3, 0.4, -1.0, 1.0);
		channel(g, [[-1.8, -2.8], [-1.8, -1.0]], 0.62, 0.98);
		waterfall(g, -1.8, -0.9, 1.0);
		pool(g, -1.7, 0.2, 1.1, 0.65);
		channel(g, [[-0.8, 0.6], [1.5, 1.2], [3.6, 1.2]], 0.55);
	}
	{
		// The buildings : the house, a giant tree
		const g = plate(0, 20, 12, 7);
		house(g, -3.0, 0.5);
		giant(g, 2.6, 0.8, 4.4);
	}

	S.ink(root);

	const views = [
		{ name: "map", size: [16 * 48, 12 * 48], oblique: OBLIQUE, target: [-0.4, -1.2], key: false, background: C.ground, ink: 1.6, wash: 0.5, supersample: 3, shadows: 16, shadowCenter: [0, 0, 0] },
		{ name: "diorama", size: [960, 600], perspective: true, fov: 34, target: [-0.6, 0.8, 0.0], elevation: 34, yaw: 24, distance: 21, background: "#f0dfb8", ink: 1.7, wash: 0.5, supersample: 3, shadows: 16, shadowCenter: [0, 0, 0] },
	];
	const plateView = (name, cx, cz, w, hgt) => views.push({ name, size: [w, hgt], oblique: OBLIQUE, target: [100 + cx, cz], key: false, background: C.ground, ink: 1.5, wash: 0.45, supersample: 3, shadows: 10, shadowCenter: [100 + cx, 0, cz] });
	plateView("plate_paving", 0, -0.6, 9 * 48, 5 * 48);
	plateView("plate_plants", 0, 5.4, 10 * 48, 5 * 48);
	plateView("plate_water", 0, 11.4, 8 * 48, 6 * 48);
	plateView("plate_buildings", 0, 18.4, 12 * 48, 8 * 48);
	return { root, views };
}
