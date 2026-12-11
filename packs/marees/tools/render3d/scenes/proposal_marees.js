// A design proposal of a land with its own tileset : les Marées, islands in a lagoon : clear turquoise shallows over
// the sand, the deep sea indigo to violet with its rows of stylised waves, foam along the coasts ; a sea cliff with a
// waterfall into the sea and its tide pools ; a village of huts on piles (boardwalks, a jetty, nets drying, a boat) ;
// an arch carved by the tides, coral and shells in the shallows ; dunes with their grass, palms and maritime pines.
// Renders only (no tile yet). Views (as scenes/proposal.js) : the map (the camera of the game, 16 x 12 blocks), a
// diorama (3/4, the same place), plates (the water, the stilt house, the shore).
//   node tools/render3d/render.mjs proposal_marees --option brush=1 --out build/design/marees
import { mergeGeometries } from "three/addons/utils/BufferGeometryUtils.js";
import { tuft } from "/scenes/grass.js";
import { build as hero } from "/scenes/hero.js";

const OBLIQUE = 0.8;

// The palette of the land : turquoise and indigo violet water, sand, weathered wood, white foam
const C = {
	deep: "#4a40b0", deepCrest: "#9c94f0", mid: "#3a78d4", midCrest: "#9cc8ff", shallow: "#3ccac4", shallowPale: "#96e6d8",
	sand: "#f0d89a", sandWet: "#d8bc80", dune: "#b8cc5a", duneGrass: "#c8c46a", foam: "#ffffff",
	rock: "#d4c8b4", rockDeep: "#a89a88", shelf: "#b4a694",
	wood: "#b48a5c", woodPale: "#d8b886", woodDeep: "#7a5a3e", thatch: ["#ecd08a", "#cfa85a", "#94743a"], opening: "#3a2a1e",
	palm: ["#b8e04a", "#5cb036", "#2c7a30"], pine: ["#6aac40", "#3c8a3a", "#265e30"], trunk: "#8c6e52", bark: "#6a5240",
	coral: ["#f27a8c", "#ff9a5a", "#e65a9a"], shell: "#fbe8dc", net: "#5a5a6a", float: "#f0602c", hull: "#9a5f34", stripe: "#e2493a",
	// The sanctuary of the tides : pearl stone carved in curves, aqua bands, gold trims, glowing crystals
	pearl: "#f7f2e8", pearlShade: "#dde3ee", pearlDeep: "#b8c4d8", aqua: "#7fd4e0", aquaDeep: "#3c9cc0", dome: "#c4eef0", rib: "#7cc6d8",
	gold: "#e8bf5c", glow: "#a6fff6", glowCore: "#f0fffd", tile: "#4cb4c4",
};

// The coasts (x, z) : the land (its sand), the dunes on it, the pale sand under the water, the shallows, the middle water
const LAND = [[-10, -8], [3.6, -8], [3.4, -3.2], [2.4, -2.6], [1.0, -2.3], [-0.4, -1.2], [-1.6, -0.2], [-2.6, 0.8], [-4.2, 1.5], [-6.2, 1.7], [-10, 2.3]];
const DUNES = [[-10, -8], [3.3, -8], [3.1, -4.0], [1.6, -3.5], [0, -2.7], [-1.6, -1.5], [-3.2, -0.4], [-5.0, 0.4], [-6.8, 0.6], [-10, 1.0]];
const PALE = [[-10, -8], [3.7, -8], [3.7, -2.8], [2.6, -1.9], [1.2, -1.5], [0.1, -0.3], [-1.0, 0.8], [-2.3, 1.7], [-4.2, 2.4], [-6.4, 2.6], [-10, 3.2]];
const SHALLOW = [[-10, -8], [3.8, -8], [3.8, -3.0], [4.8, -2.6], [5.4, -1.4], [5.4, 1.0], [4.6, 2.8], [2.6, 3.6], [0, 3.8], [-2.4, 3.6], [-4.8, 3.9], [-7, 3.6], [-10, 3.9]];
const MID = [[-10, -8], [4.0, -8], [4.0, -3.0], [5.8, -2.8], [6.5, -1.4], [6.5, 1.6], [5.7, 3.8], [3.2, 4.6], [0, 4.7], [-3, 4.5], [-6, 4.8], [-10, 4.7]];

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const rand = S.random(23);
	const mat = (color, o = {}) => S.toon(color, o);
	const mesh = (geometry, color, o = {}) => new THREE.Mesh(geometry, mat(color, o));
	const add = (parent, m, x = 0, y = 0, z = 0) => { m.position.set(x, y, z); parent.add(m); return m; };
	const plain = (m) => { m.userData.noInk = true; return m; };
	const block = (parent, [x0, y0, z0], [x1, y1, z1], color, round = 0.12, o = {}) => add(parent, S.box(x1 - x0, y1 - y0, z1 - z0, color, round, { steps: 3, ...o }), (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2);

	// ------------------------------------------------------------------ shapes
	const poly = (points) => new THREE.Shape(points.map(([x, z]) => new THREE.Vector2(x, z)));
	const ellipse = (cx, cz, rx, rz, wobble = 0.1, n = 24) => poly(Array.from({ length: n }, (_, i) => {
		const a = (i / n) * Math.PI * 2;
		const r = 1 + wobble * Math.sin(a * 3 + cx) + wobble * 0.5 * Math.cos(a * 5 + cz);
		return [cx + Math.cos(a) * rx * r, cz + Math.sin(a) * rz * r];
	}));
	// A coast smoothed (a closed curve through its points)
	const smooth = (points) => {
		const curve = new THREE.CatmullRomCurve3(points.map(([x, z]) => new THREE.Vector3(x, 0, z)), true, "centripetal");
		// (the last point is the first again : dropped, a closed shape needs it once)
		return curve.getPoints(points.length * 10).slice(0, -1).map((p) => [p.x, p.z]);
	};
	const inside = (points, x, z) => {
		let c = false;
		for (let i = 0, j = points.length - 1; i < points.length; j = i++) {
			const [xi, zi] = points[i], [xj, zj] = points[j];
			if ((zi > z) !== (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) c = !c;
		}
		return c;
	};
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
	// A slab of a shape (its top at h, down to 0)
	const slab = (parent, shape, h, color, o = {}) => {
		const m = mesh(new THREE.ExtrudeGeometry(shape, { depth: h, bevelEnabled: false, curveSegments: 16 }), color, { steps: 3, ...o });
		m.rotation.x = Math.PI / 2;
		m.position.y = h;
		// Its outline from its sides only (the triangles of its top, long slivers, would draw lines across it)
		m.userData.noInk = true;
		const sides = m.geometry.groups.find((g) => g.materialIndex === 1);
		const position = m.geometry.attributes.position;
		const edge = new THREE.BufferGeometry();
		edge.setAttribute("position", new THREE.Float32BufferAttribute(Array.from(position.array.slice(sides.start * 3, (sides.start + sides.count) * 3)), 3));
		edge.computeVertexNormals();
		const outline = new THREE.Mesh(edge, new THREE.MeshBasicMaterial({ visible: false }));
		outline.userData.noShadow = true;
		m.add(outline);
		parent.add(m);
		return m;
	};

	// ------------------------------------------------------------------ water
	// Rows of stylised waves (the crests of the classic seas) where "where(x, z)"
	const waves = (parent, x0, z0, x1, z1, where, color, n = 1) => {
		const light = [], white = [];
		for (let z = z0; z < z1; z += 0.55) {
			for (let x = x0 + (Math.round(z / 0.55) % 2) * 0.45; x < x1; x += 0.9) {
				const px = x + (rand() - 0.5) * 0.3, pz = z + (rand() - 0.5) * 0.15;
				if (!where(px, pz) || rand() > 0.8 * n) continue;
				const r = 0.16 + rand() * 0.08;
				const g = new THREE.TorusGeometry(r, 0.03, 3, 12, Math.PI * 0.75);
				g.rotateZ(Math.PI * 0.125);
				g.rotateX(-Math.PI / 2);
				g.scale(1.3, 1, 0.7);
				g.translate(px, 0, pz);
				light.push(g);
				const tip = new THREE.TorusGeometry(r, 0.018, 3, 8, Math.PI * 0.3);
				tip.rotateZ(Math.PI * 0.45);
				tip.rotateX(-Math.PI / 2);
				tip.scale(1.3, 1, 0.7);
				tip.translate(px, 0.004, pz);
				white.push(tip);
			}
		}
		if (light.length) add(parent, plain(mesh(mergeGeometries(light), color, { flat: true })), 0, 0.016, 0).userData.noShadow = true;
		if (white.length) add(parent, plain(mesh(mergeGeometries(white), C.foam, { flat: true })), 0, 0.017, 0).userData.noShadow = true;
	};
	// Foam along a coast : broken white bands just off it, "offset" out into the water
	const foam = (parent, coast, landShape, offset, size, keep = 1, y = 0.03) => {
		const parts = [];
		// (not along the edges of the picture : the box of the land)
		const xs = landShape.map((p) => p[0]), zs = landShape.map((p) => p[1]);
		const [minX, maxX, minZ] = [Math.min(...xs), Math.max(...xs), Math.min(...zs)];
		for (let i = 0; i < coast.length; i++) {
			const [ax, az] = coast[i], [bx, bz] = coast[(i + 1) % coast.length];
			const len = Math.hypot(bx - ax, bz - az);
			if (len < 1e-3) continue;
			let nx = (bz - az) / len, nz = -(bx - ax) / len;
			const mx = (ax + bx) / 2, mz = (az + bz) / 2;
			if (inside(landShape, mx + nx * 0.05, mz + nz * 0.05)) { nx = -nx; nz = -nz; }
			if (mx < minX + 0.4 || mx > maxX - 0.4 || mz < minZ + 0.4 || rand() > keep) continue;
			const g = new THREE.CircleGeometry(1, 10);
			g.rotateX(-Math.PI / 2);
			g.scale(len * 0.65 + size, 1, size * (0.5 + rand() * 0.6));
			g.rotateY(-Math.atan2(bz - az, bx - ax));
			g.translate(mx + nx * offset, 0, mz + nz * offset);
			parts.push(g);
		}
		if (parts.length) add(parent, plain(mesh(mergeGeometries(parts), C.foam, { flat: true })), 0, y, 0).userData.noShadow = true;
	};
	const ring = (parent, x, z, r, y = 0.03) => {
		const t = plain(mesh(new THREE.TorusGeometry(r, 0.035, 3, 16), C.foam, { flat: true }));
		t.rotation.x = -Math.PI / 2;
		t.scale.set(1, 0.6, 1);
		t.userData.noShadow = true;
		add(parent, t, x, y, z);
	};
	// The sea of a place : deep, middle, shallows, pale sand under the water, the land, its dunes ; the foam and the waves
	const sea = (parent, land, dunes, pale, shallow, mid, x0, z0, x1, z1, landHeight = 0.12) => {
		const plane = plain(mesh(new THREE.PlaneGeometry(x1 - x0 + 30, z1 - z0 + 30), C.deep, { flat: true }));
		plane.rotation.x = -Math.PI / 2;
		plane.userData.noShadow = true;
		add(parent, plane, (x0 + x1) / 2, 0, (z0 + z1) / 2);
		const [L, D, P, Sh, M] = [land, dunes, pale, shallow, mid].map(smooth);
		flat(parent, poly(M), mat(C.mid, { flat: true }), 0.003);
		flat(parent, poly(Sh), mat(C.shallow, { flat: true }), 0.006);
		flat(parent, poly(P), mat(C.shallowPale, { flat: true }), 0.009);
		slab(parent, poly(L), landHeight, C.sand, { pattern: "dirt", scale: 1.5 });
		flat(parent, poly(D), mat(C.dune, { pattern: "grass" }), landHeight + 0.002);
		// The wet sand along the water, the foam : on the beach, then the bands of the shallows and the middle water
		foam(parent, L, L, 0.08, 0.1, 1, landHeight * 0.4);
		foam(parent, L, L, 0.45, 0.07, 0.55);
		foam(parent, P, L, 0.25, 0.06, 0.45);
		foam(parent, M, L, 0.0, 0.05, 0.35, 0.01);
		waves(parent, x0, z0, x1, z1, (x, z) => !inside(M, x, z), C.deepCrest);
		waves(parent, x0, z0, x1, z1, (x, z) => inside(M, x, z) && !inside(Sh, x, z), C.midCrest, 0.6);
		// Glints on the shallows
		for (let i = 0; i < 40; i++) {
			const x = x0 + rand() * (x1 - x0), z = z0 + rand() * (z1 - z0);
			if (!inside(Sh, x, z) || inside(P, x, z)) continue;
			const g = plain(S.box(0.22 + rand() * 0.2, 0.01, 0.03, "#d8fff8", 0.3, { flat: true }));
			g.userData.noShadow = true;
			add(parent, g, x, 0.012, z);
		}
		return { L, D, P, Sh, M };
	};

	// ------------------------------------------------------------------ the shore
	const rock = (parent, r, x, y, z, squash = 0.75, color = C.rock) => {
		const c = S.clump(r, color, rand, 0);
		c.scale.set(1.15, squash, 1);
		c.rotation.y = rand() * 6;
		return add(parent, c, x, y, z);
	};
	// A sea cliff (x0 .. x1, z0 .. z1, h high) : rows of pale rocks on its face, grass on top, foam at its foot
	const cliff = (parent, x0, z0, x1, z1, h) => {
		plain(block(parent, [x0, 0, z0], [x1, h - 0.1, z1 - 0.1], C.rockDeep, 0.02));
		const top = add(parent, mesh(new THREE.BoxGeometry(x1 - x0, 0.16, z1 - z0), C.dune, { pattern: "grass" }), (x0 + x1) / 2, h - 0.04, (z0 + z1) / 2);
		void top;
		add(parent, S.box(x1 - x0 + 0.06, 0.16, 0.22, "#9ab048", 0.45, { steps: 3 }), (x0 + x1) / 2, h - 0.06, z1 + 0.03);
		for (let x = x0 + 0.3; x < x1; x += 0.6) {
			rock(parent, 0.5 + rand() * 0.12, x + (rand() - 0.5) * 0.12, 0.4, z1 - 0.06, 0.9);
			rock(parent, 0.42 + rand() * 0.1, x + 0.3, h * 0.55, z1 - 0.12, 0.85, rand() < 0.5 ? C.rock : "#e2d8c6");
			rock(parent, 0.36, x, h * 0.85, z1 - 0.2, 0.8);
		}
		for (let z = z0 + 0.3; z < z1; z += 0.5) rock(parent, 0.34, x0 - 0.02, 0.3, z, 0.9);
		for (let x = x0; x < x1; x += 0.35) add(parent, S.clump(0.14 + rand() * 0.1, C.foam, rand, 0), x, 0.04, z1 + 0.35 + rand() * 0.2).scale.y = 0.4;
	};
	const waterfall = (parent, x, z, y, w = 0.6) => {
		add(parent, S.box(w, y, 0.08, "#b4d8fa", 0.2, { steps: 3 }), x, y / 2, z).userData.noShadow = true;
		for (let i = 0; i < 6; i++) {
			const sx = x - w / 2 + 0.08 + rand() * (w - 0.16), len = y * (0.4 + rand() * 0.5);
			plain(add(parent, S.box(0.035, len, 0.02, "#ffffff", 0.4, { flat: true }), sx, y - len / 2 - rand() * 0.1, z + 0.05));
		}
		for (let i = 0; i < 8; i++) add(parent, S.clump(0.14 + rand() * 0.08, C.foam, rand, 0), x - w / 2 + rand() * w, 0.05, z + 0.15 + rand() * 0.3);
		ring(parent, x, z + 0.5, 0.6);
		ring(parent, x, z + 0.6, 0.95, 0.025);
	};
	// A shelf of flat rocks at the foot of the cliff, tide pools in it (turquoise, a few anemones)
	const tidePools = (parent, shape, pools) => {
		slab(parent, shape, 0.16, C.shelf, { facets: true });
		for (const [x, z, rx, rz] of pools) {
			flat(parent, ellipse(x, z, rx, rz, 0.12), mat(C.shallow, { flat: true }), 0.165);
			flat(parent, ellipse(x - rx * 0.15, z - rz * 0.1, rx * 0.5, rz * 0.4, 0.1), mat(C.shallowPale, { flat: true }), 0.167);
			for (let i = 0; i < 2; i++) add(parent, S.blob(0.05, 0.04, 0.05, C.coral[i % 3]), x + (rand() - 0.5) * rx, 0.17, z + (rand() - 0.5) * rz);
		}
	};
	// An arch carved by the tides : layered sandstone, rocks and foam at its feet
	const arch = (parent, x, z, span = 1.6, h = 1.5) => {
		const g = new THREE.Group();
		for (let k = 0; k < 3; k++) {
			const t = mesh(new THREE.TorusGeometry(span / 2, 0.3 - k * 0.03, 6, 12, Math.PI), k % 2 ? "#d8a878" : "#c88c62", { facets: true });
			t.scale.set(1, h / (span / 2) * 0.75, 0.9 - k * 0.15);
			t.position.z = (k - 1) * 0.16;
			g.add(t);
		}
		for (const s of [-1, 1]) {
			rock(g, 0.34, s * span / 2, 0.1, 0.05, 0.7, "#c88c62");
			ring(g, s * span / 2, 0.1, 0.45);
		}
		add(parent, g, x, 0, z);
	};
	const coral = (parent, x, z) => {
		const g = new THREE.Group();
		for (let i = 0; i < 6; i++) {
			const color = C.coral[i % 3], a = rand() * 6, h = 0.2 + rand() * 0.2;
			const b = mesh(new THREE.CylinderGeometry(0.025, 0.04, h, 5), color, { steps: 3 });
			b.rotation.set(Math.sin(a) * 0.5, 0, Math.cos(a) * 0.5);
			add(g, b, Math.cos(a) * 0.12, h / 2, Math.sin(a) * 0.12);
			add(g, S.blob(0.05, 0.05, 0.05, color), Math.cos(a) * (0.12 + h * 0.4), h * 0.95, Math.sin(a) * (0.12 + h * 0.4));
		}
		rock(g, 0.16, 0.2, 0.04, -0.1, 0.5, "#e8d6c0");
		add(parent, g, x, 0, z);
	};
	const shell = (parent, x, y, z) => {
		const s = mesh(new THREE.ConeGeometry(0.06, 0.16, 7), rand() < 0.5 ? C.shell : "#f6c8b4", { steps: 3 });
		s.rotation.set(Math.PI / 2, 0, rand() * 6);
		add(parent, s, x, y + 0.05, z);
		const fan = mesh(new THREE.CircleGeometry(0.09, 7, 0, Math.PI), "#f8d8c0", { steps: 3, side: THREE.DoubleSide });
		fan.rotation.x = -1.2;
		add(parent, fan, x + 0.16, y + 0.02, z + 0.08);
	};

	// ------------------------------------------------------------------ plants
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
	const shadow = (parent, x, z, rx, rz, color = C.grassShadow ?? "#9ab048") => {
		const s = plain(S.part(new THREE.CircleGeometry(1, 20), color, { flat: true }));
		s.rotation.x = -Math.PI / 2;
		s.scale.set(rx, rz, 1);
		s.userData.noShadow = true;
		add(parent, s, x, 0.004, z);
	};
	// A trunk along a curve that leans ("lean" towards the angle a), rings of two tones
	const trunk = (g, h, lean, a, r0 = 0.1, n = 7) => {
		let base = new THREE.Vector3();
		for (let i = 0; i < n; i++) {
			const t = (i + 1) / n;
			const top = new THREE.Vector3(Math.cos(a) * lean * t * t * h * 0.4, t * h, Math.sin(a) * lean * t * t * h * 0.4);
			const dir = top.clone().sub(base);
			const piece = mesh(new THREE.CylinderGeometry(r0 * (1 - 0.04 * i) * 0.85, r0 * (1 - 0.04 * i), dir.length() * 1.02, 8), i % 2 ? C.trunk : C.bark, { steps: 3 });
			piece.position.copy(base.clone().add(top).multiplyScalar(0.5));
			piece.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), dir.normalize());
			g.add(piece);
			base = top;
		}
		return base;
	};
	const palm = (parent, x, y, z, h = 2.6, lean = 0.6, shade = true) => {
		const g = new THREE.Group();
		const top = trunk(g, h, lean, rand() * 6, 0.1);
		const crown = new THREE.Group();
		for (let i = 0; i < 9; i++) {
			const f = new THREE.Mesh(frondGeometry(1.25 * (0.85 + rand() * 0.3), 0.22, 0.5, 1.0), mat(C.palm[i % 3], { facets: true, side: THREE.DoubleSide }));
			f.rotation.y = (i / 9) * Math.PI * 2 + rand() * 0.4;
			crown.add(f);
		}
		S.ink(crown, 0.5);
		add(g, crown, top.x, top.y, top.z);
		for (let i = 0; i < 3; i++) add(g, S.blob(0.08, 0.08, 0.08, "#8a6a2a"), top.x + Math.cos(i * 2) * 0.1, top.y - 0.1, top.z + Math.sin(i * 2) * 0.1);
		if (shade) shadow(g, top.x * 0.6, top.z * 0.6 + 0.2, 0.8, 0.35);
		add(parent, g, x, y, z);
	};
	// A maritime pine : a tall leaning trunk, an umbrella of flat dark clumps
	const pine = (parent, x, y, z, h = 3.0) => {
		const g = new THREE.Group();
		const top = trunk(g, h, 0.5, rand() * 6, 0.12, 6);
		for (let k = 0; k < 9; k++) {
			const r = 0.45 + rand() * 0.25, a = rand() * 6, d = rand() * 0.9;
			const c = S.clump(r, C.pine[k % 3 === 0 ? 0 : (k % 3 === 1 ? 1 : 2)], rand, 1);
			c.scale.set(1.3, 0.5, 1.2);
			add(g, c, top.x + Math.cos(a) * d, top.y + (rand() - 0.3) * 0.3, top.z + Math.sin(a) * d * 0.8);
		}
		S.ink(g);
		shadow(g, top.x * 0.6, top.z * 0.6 + 0.3, 1.3, 0.6);
		add(parent, g, x, y, z);
	};
	// Dune grass : the tufts of the game, pale
	const duneGrass = (parent, x, y, z, s = 1) => {
		const t = tuft(THREE, S, rand, 8);
		const tone = rand() < 0.5 ? C.duneGrass : (C.duneGrassDeep ?? "#a8b850");
		t.traverse((c) => { if (c.isMesh && !c.userData.hull) c.material = mat(tone, { facets: true, side: THREE.DoubleSide }); });
		t.scale.set(s, s * 1.2, s);
		add(parent, t, x, y, z);
	};

	// ------------------------------------------------------------------ the village on piles
	const piles = (parent, x, z, y) => {
		add(parent, mesh(new THREE.CylinderGeometry(0.06, 0.07, y + 0.1, 7), C.woodDeep, { steps: 3 }), x, y / 2 - 0.05, z);
		ring(parent, x, z, 0.12, 0.02);
	};
	// A walk of planks along the points (x, z) at the height y, its posts in the water
	const walk = (parent, points, y = 0.45, w = 0.6) => {
		for (let i = 0; i + 1 < points.length; i++) {
			const [ax, az] = points[i], [bx, bz] = points[i + 1];
			const len = Math.hypot(bx - ax, bz - az);
			const g = new THREE.Group();
			g.position.set((ax + bx) / 2, 0, (az + bz) / 2);
			g.rotation.y = Math.atan2(bx - ax, bz - az);
			for (let k = 0; k < len / 0.22; k++) add(g, S.box(w, 0.06, 0.19, k % 3 ? C.woodPale : C.wood, 0.25, { steps: 3, pattern: "planks", scale: 4 }), 0, y, -len / 2 + k * 0.22 + 0.1);
			parent.add(g);
			for (let k = 0; k <= len / 0.9; k++) {
				const t = Math.min(1, k * 0.9 / len);
				for (const s of [-1, 1]) {
					const px = ax + (bx - ax) * t + s * Math.cos(g.rotation.y) * w * 0.45, pz = az + (bz - az) * t - s * Math.sin(g.rotation.y) * w * 0.45;
					piles(parent, px, pz, y);
				}
			}
		}
	};
	// A thatched gable roof over (w along x, d along z), its eaves at y : rows of thatch on each slope, its ridge
	const thatchRoof = (parent, w, d, rise, y) => {
		const g = new THREE.Group();
		const slopeA = Math.atan2(rise, d / 2), length = Math.hypot(rise, d / 2) + 0.2, rows = 4;
		for (const side of [-1, 1]) {
			const half = new THREE.Group();
			half.position.set(0, rise, 0);
			half.rotation.x = side * (Math.PI / 2 - slopeA);
			for (let r = 0; r < rows; r++) {
				const t = S.box(w + 0.4, 0.12, length / rows + 0.08, C.thatch[r === 0 ? 2 : r % 2], 0.4, { steps: 3 });
				t.position.set(0, -r * 0.03, side * ((r + 0.5) * length / rows));
				half.add(t);
			}
			g.add(half);
		}
		const gable = new THREE.Shape([new THREE.Vector2(-d / 2, 0), new THREE.Vector2(d / 2, 0), new THREE.Vector2(0, rise)]);
		const end = mesh(new THREE.ExtrudeGeometry(gable, { depth: w - 0.1, bevelEnabled: false }), C.woodPale, { pattern: "planks", scale: 3 });
		end.rotation.y = Math.PI / 2;
		add(g, end, -(w - 0.1) / 2, 0, 0);
		add(g, S.box(w + 0.5, 0.14, 0.2, C.thatch[2], 0.45, { steps: 3 }), 0, rise + 0.05, 0);
		add(parent, g, 0, y, 0);
	};
	// A hut on piles : its deck, walls of weathered planks, a door, a shuttered window, a thatch
	const hut = (parent, x, z, y = 0.6, w = 1.5, d = 1.1) => {
		const g = new THREE.Group();
		add(g, S.box(w + 0.7, 0.08, d + 0.7, C.woodPale, 0.2, { steps: 3, pattern: "planks", scale: 3 }), 0, y, 0);
		for (const [px, pz] of [[-1, -1], [1, -1], [-1, 1], [1, 1], [0, 1], [0, -1]]) piles(g, px * (w / 2 + 0.28), pz * (d / 2 + 0.28), y);
		add(g, mesh(new THREE.BoxGeometry(w, 0.8, d), C.wood, { pattern: "planks", scale: 2.5 }), 0, y + 0.44, 0);
		block(g, [-0.2, y + 0.04, d / 2], [0.2, y + 0.66, d / 2 + 0.05], C.opening, 0.1, { flat: true });
		for (const s of [-1, 1]) {
			const wx = s * w * 0.32;
			block(g, [wx - 0.14, y + 0.4, d / 2], [wx + 0.14, y + 0.62, d / 2 + 0.04], C.opening, 0.2, { flat: true });
			block(g, [wx - 0.16, y + 0.62, d / 2], [wx + 0.16, y + 0.68, d / 2 + 0.12], C.woodDeep, 0.3);
		}
		// A railing along the front of the deck
		for (let k = -3; k <= 3; k++) if (Math.abs(k) > 0) add(g, S.box(0.05, 0.3, 0.05, C.woodDeep, 0.3, { steps: 3 }), k * (w + 0.6) / 6, y + 0.18, d / 2 + 0.32);
		add(g, S.box(w + 0.6, 0.05, 0.05, C.wood, 0.3, { steps: 3 }), 0, y + 0.33, d / 2 + 0.32);
		thatchRoof(g, w, d, 0.7, y + 0.84);
		add(parent, g, x, 0, z);
		return g;
	};
	// Nets drying on a frame : two poles, a bar, the net (a mesh of cords), its floats
	const nets = (parent, x, y, z, w = 1.0) => {
		const g = new THREE.Group();
		for (const s of [-1, 1]) add(g, S.box(0.06, 0.9, 0.06, C.woodDeep, 0.3, { steps: 3 }), s * w / 2, 0.45, 0);
		add(g, S.box(w + 0.1, 0.05, 0.05, C.wood, 0.3, { steps: 3 }), 0, 0.88, 0);
		const cords = [];
		for (let k = 0; k <= 8; k++) {
			const v = new THREE.BoxGeometry(0.012, 0.7, 0.012);
			v.translate(-w / 2 + 0.05 + k * (w - 0.1) / 8, 0.5, 0.02);
			cords.push(v);
		}
		for (let k = 0; k <= 5; k++) {
			const hz = new THREE.BoxGeometry(w - 0.1, 0.012, 0.012);
			hz.translate(0, 0.17 + k * 0.13 - Math.abs(k - 2.5) * 0.01, 0.02);
			cords.push(hz);
		}
		add(g, plain(mesh(mergeGeometries(cords), C.net, { flat: true })));
		for (let k = 0; k < 5; k++) add(g, S.blob(0.04, 0.04, 0.04, C.float), -w / 2 + 0.1 + k * (w - 0.2) / 4, 0.84, 0.05);
		add(parent, g, x, y, z);
	};
	const boat = (parent, x, z, angle = 0.3) => {
		const g = new THREE.Group();
		const lens = (l, w) => poly(Array.from({ length: 20 }, (_, i) => {
			const a = (i / 20) * Math.PI * 2;
			return [Math.cos(a) * l, Math.sin(a) * w * Math.pow(Math.abs(Math.cos(a * 0.5)), 0.1)];
		}));
		slab(g, lens(0.8, 0.28), 0.22, C.hull, { pattern: "planks", scale: 3 });
		flat(g, lens(0.68, 0.2), mat(C.woodPale, { pattern: "planks", scale: 3 }), 0.23);
		add(g, S.box(1.2, 0.05, 0.03, C.stripe, 0.3, { flat: true }), 0, 0.16, 0.27);
		add(g, S.box(0.08, 0.06, 0.4, C.wood, 0.3, { steps: 3 }), 0.1, 0.24, 0);
		const oar = add(g, S.box(0.9, 0.03, 0.05, C.woodPale, 0.3, { steps: 3 }), -0.1, 0.28, 0.2);
		oar.rotation.y = 0.5;
		g.rotation.y = angle;
		ring(g, 0, 0, 0.9, 0.02);
		add(parent, g, x, 0, z);
	};
	const crate = (parent, x, y, z) => add(parent, S.box(0.32, 0.28, 0.3, C.woodPale, 0.15, { steps: 3, pattern: "planks", scale: 5 }), x, y + 0.14, z);
	const pot = (parent, x, y, z) => add(parent, mesh(new THREE.SphereGeometry(0.15, 10, 8), "#c87a4c", { steps: 3 }), x, y + 0.13, z).scale.set(1, 1.1, 1);

	// ------------------------------------------------------------------ the sanctuary of the tides
	// Pearl stone in curves, aqua bands and gold trims ; the light of crystals and lanterns on the water
	const halo = (parent, x, y, z, r, opacity = 0.32) => {
		const m = new THREE.Mesh(new THREE.CircleGeometry(r, 28), new THREE.MeshBasicMaterial({ color: C.glow, transparent: true, opacity, depthWrite: false }));
		m.rotation.x = -Math.PI / 2;
		m.userData.noInk = true;
		m.userData.noShadow = true;
		return add(parent, m, x, y, z);
	};
	// A cluster of glowing crystals : long facets of aqua, their light on the ground
	const crystal = (parent, x, y, z, s = 1) => {
		const g = new THREE.Group();
		for (let i = 0; i < 5; i++) {
			const h = (0.5 + rand() * 0.45) * s * (i === 0 ? 1.4 : 1);
			const c = mesh(new THREE.OctahedronGeometry(0.1 * s, 0), i % 2 ? C.glow : C.aqua, { facets: true });
			c.scale.set(1, h / (0.2 * s), 0.8);
			const a = (i / 5) * Math.PI * 2 + rand();
			const d = i === 0 ? 0 : 0.12 * s;
			c.rotation.set(Math.sin(a) * 0.35 * (i ? 1 : 0), 0, Math.cos(a) * 0.35 * (i ? 1 : 0));
			add(g, c, Math.cos(a) * d, h * 0.45, Math.sin(a) * d);
		}
		rock(g, 0.16 * s, 0, 0.02, 0, 0.45, C.pearlShade);
		halo(g, 0, 0.02, 0, 0.45 * s, 0.16);
		add(parent, g, x, y, z);
		return g;
	};
	// A lantern : a slender pearl post, a gold cup, a glowing orb
	const lantern = (parent, x, y, z, h = 0.55) => {
		const g = new THREE.Group();
		add(g, mesh(new THREE.CylinderGeometry(0.035, 0.06, h, 8), C.pearl, { steps: 3 }), 0, h / 2, 0);
		const cup = add(g, mesh(new THREE.CylinderGeometry(0.1, 0.04, 0.08, 10), C.gold, { steps: 3 }), 0, h + 0.02, 0);
		void cup;
		add(g, mesh(new THREE.SphereGeometry(0.085, 12, 8), C.glowCore, { flat: true }), 0, h + 0.11, 0);
		add(parent, g, x, y, z);
	};
	// A leaping fish carved in the round (an ornament, a fountain) : the arc of its body, its tail, its fins
	const fish = (parent, x, y, z, s = 1, color = C.gold, turn = 0) => {
		const g = new THREE.Group();
		const body = mesh(new THREE.TorusGeometry(0.32 * s, 0.085 * s, 8, 14, Math.PI * 0.72), color, { steps: 3 });
		body.rotation.z = Math.PI * 0.14;
		g.add(body);
		const at = (a) => [Math.cos(a) * 0.32 * s, Math.sin(a) * 0.32 * s];
		const [hx, hy] = at(Math.PI * 0.14);
		add(g, S.blob(0.11 * s, 0.1 * s, 0.09 * s, color), hx, hy, 0);
		const [tx, ty] = at(Math.PI * 0.86);
		for (const k of [-1, 1]) {
			const fin = mesh(new THREE.ConeGeometry(0.09 * s, 0.32 * s, 4), color === C.gold ? C.aqua : C.gold, { facets: true });
			fin.scale.z = 0.3;
			fin.rotation.z = Math.PI * 0.62 + k * 0.5;
			add(g, fin, tx - 0.08 * s, ty - 0.06 * s, 0);
		}
		const dorsal = mesh(new THREE.ConeGeometry(0.06 * s, 0.22 * s, 4), C.aqua, { facets: true });
		dorsal.scale.z = 0.3;
		dorsal.rotation.z = 0.15;
		add(g, dorsal, 0.02 * s, 0.38 * s, 0);
		g.rotation.y = turn;
		add(parent, g, x, y, z);
		return g;
	};
	// An arch as a fin : a pearl crescent, its aqua band, the spines of a fin along its back, its feet in the foam
	const finArch = (parent, x, z, span = 1.8, h = 1.7, turn = 0, feet = true) => {
		const g = new THREE.Group();
		const sy = h / (span / 2);
		const t = mesh(new THREE.TorusGeometry(span / 2, 0.15, 8, 24, Math.PI), C.pearl, { steps: 3 });
		t.scale.y = sy;
		g.add(t);
		const band = mesh(new THREE.TorusGeometry(span / 2 - 0.1, 0.05, 6, 24, Math.PI), C.aqua, { steps: 3 });
		band.scale.y = sy;
		band.position.z = 0.1;
		g.add(band);
		for (let i = 1; i < 10; i++) {
			const a = (i / 10) * Math.PI;
			const nx = Math.cos(a), ny = Math.sin(a) * sy;
			const n = Math.hypot(nx, ny);
			const len = 0.42 - Math.abs(i - 5) * 0.045;
			const f = mesh(new THREE.ConeGeometry(0.075, len, 4), i % 2 ? C.aqua : C.pearlShade, { facets: true });
			f.scale.z = 0.35;
			f.rotation.z = Math.atan2(ny, nx) - Math.PI / 2 + 0.35;
			add(g, f, nx * (span / 2 + 0.12) + (nx / n) * len * 0.3, ny * (span / 2 + 0.12) / sy * sy + (ny / n) * len * 0.3, -0.03);
		}
		add(g, mesh(new THREE.SphereGeometry(0.1, 12, 8), C.gold, { steps: 3 }), 0, h + 0.12, 0.04);
		for (const k of [-1, 1]) {
			add(g, mesh(new THREE.CylinderGeometry(0.2, 0.26, 0.3, 10), C.pearlShade, { steps: 3 }), k * span / 2, 0.15, 0);
			add(g, mesh(new THREE.TorusGeometry(0.21, 0.03, 4, 16), C.gold, { steps: 3 }), k * span / 2, 0.3, 0).rotation.x = Math.PI / 2;
			if (feet) ring(g, k * span / 2, 0, 0.42);
		}
		g.rotation.y = turn;
		add(parent, g, x, 0, z);
		return g;
	};
	// A scallop dome : ribs of two tones, a rim of round scallops, a gold finial and its fish
	const dome = (parent, r, h, y) => {
		const g = new THREE.Group();
		const ribs = 14;
		const shell = new THREE.Group();
		for (let i = 0; i < ribs; i++) {
			const seg = mesh(new THREE.SphereGeometry(r, 3, 10, (i / ribs) * Math.PI * 2, (Math.PI * 2) / ribs, 0, Math.PI / 2), i % 2 ? C.dome : C.rib, { steps: 3 });
			shell.add(seg);
		}
		shell.scale.y = h / r;
		g.add(shell);
		for (let i = 0; i < ribs; i++) {
			const a = ((i + 0.5) / ribs) * Math.PI * 2;
			add(g, S.blob(0.1, 0.07, 0.1, C.pearl), Math.sin(a) * r * 1.0, -0.02, Math.cos(a) * r * 1.0);
		}
		add(g, mesh(new THREE.TorusGeometry(r * 0.98, 0.05, 4, 32), C.gold, { steps: 3 }), 0, 0.03, 0).rotation.x = Math.PI / 2;
		add(g, mesh(new THREE.ConeGeometry(0.09, 0.3, 8), C.gold, { steps: 3 }), 0, h + 0.12, 0);
		fish(g, 0, h + 0.3, 0, 0.75, C.gold, 0.6);
		add(parent, g, 0, y, 0);
	};
	// The pavilion of the tides on the water : a round deck on pearl columns, slender aqua pillars, the scallop dome
	const pavilion = (parent, x, z, y = 0.5, r = 1.1) => {
		const g = new THREE.Group();
		for (let i = 0; i < 7; i++) {
			const a = (i / 7) * Math.PI * 2;
			add(g, mesh(new THREE.CylinderGeometry(0.1, 0.13, y, 10), C.pearlShade, { steps: 3 }), Math.cos(a) * r * 0.85, y / 2, Math.sin(a) * r * 0.85);
			ring(g, Math.cos(a) * r * 0.85, Math.sin(a) * r * 0.85, 0.16, 0.02);
		}
		add(g, mesh(new THREE.CylinderGeometry(r + 0.18, r + 0.12, 0.16, 32), C.pearl, { steps: 3 }), 0, y, 0);
		add(g, mesh(new THREE.TorusGeometry(r + 0.18, 0.035, 4, 40), C.gold, { steps: 3 }), 0, y + 0.08, 0).rotation.x = Math.PI / 2;
		// The floor : a mosaic of waves (an aqua disc, a pearl star of rays)
		add(g, plain(mesh(new THREE.CircleGeometry(r * 0.8, 32), C.tile, { flat: true })), 0, y + 0.085, 0).rotation.x = -Math.PI / 2;
		for (let i = 0; i < 8; i++) {
			const ray = plain(mesh(new THREE.PlaneGeometry(0.08, r * 0.75), C.pearl, { flat: true }));
			ray.rotation.set(-Math.PI / 2, 0, (i / 8) * Math.PI * 2);
			ray.position.set(Math.sin((i / 8) * Math.PI * 2) * r * 0.37, y + 0.088, Math.cos((i / 8) * Math.PI * 2) * r * 0.37);
			ray.rotation.order = "YXZ";
			ray.rotation.y = (i / 8) * Math.PI * 2;
			g.add(ray);
		}
		add(g, plain(mesh(new THREE.CircleGeometry(0.2, 20), C.glowCore, { flat: true })), 0, y + 0.09, 0).rotation.x = -Math.PI / 2;
		const ph = 1.0;
		for (let i = 0; i < 6; i++) {
			const a = (i / 6) * Math.PI * 2 + Math.PI / 6;
			const px = Math.cos(a) * r * 0.82, pz = Math.sin(a) * r * 0.82;
			add(g, mesh(new THREE.CylinderGeometry(0.06, 0.08, ph, 10), i % 2 ? C.aqua : C.pearl, { steps: 3 }), px, y + 0.08 + ph / 2, pz);
			add(g, mesh(new THREE.CylinderGeometry(0.1, 0.07, 0.08, 10), C.gold, { steps: 3 }), px, y + 0.1 + ph, pz);
		}
		dome(g, r * 0.98, 0.85, y + 0.12 + ph);
		add(parent, g, x, 0, z);
		return g;
	};
	// A causeway of pearl slabs along a curve, arched over the water, its feet in it, lanterns along it
	const causeway = (parent, points, { w = 0.62, y0 = 0.14, y1 = 0.5, rise = 0.22, lanterns = [0.2, 0.55, 0.9] } = {}) => {
		const curve = new THREE.CatmullRomCurve3(points.map(([x, z]) => new THREE.Vector3(x, 0, z)));
		const len = curve.getLength(), n = Math.ceil(len / 0.26);
		const heightAt = (t) => y0 + (y1 - y0) * t + rise * Math.sin(Math.PI * t);
		for (let i = 0; i < n; i++) {
			const t = (i + 0.5) / n, p = curve.getPointAt(t), d = curve.getTangentAt(t);
			const slab = S.box(w, 0.08, len / n + 0.02, i % 4 === 0 ? C.pearlShade : C.pearl, 0.25, { steps: 3 });
			slab.rotation.y = Math.atan2(d.x, d.z);
			add(parent, slab, p.x, heightAt(t), p.z);
			// The kerbs, aqua
			for (const k of [-1, 1]) {
				const kerb = S.box(0.07, 0.07, len / n + 0.02, C.aqua, 0.3, { steps: 3 });
				kerb.rotation.y = slab.rotation.y;
				add(parent, kerb, p.x + k * d.z * w * 0.5, heightAt(t) + 0.06, p.z - k * d.x * w * 0.5);
			}
			if (i % 5 === 2 && heightAt(t) > 0.2) {
				add(parent, mesh(new THREE.CylinderGeometry(0.11, 0.14, heightAt(t), 10), C.pearlShade, { steps: 3 }), p.x, heightAt(t) / 2, p.z);
				ring(parent, p.x, p.z, 0.2, 0.02);
			}
		}
		for (const t of lanterns) {
			const p = curve.getPointAt(t), d = curve.getTangentAt(t);
			for (const k of [-1, 1]) lantern(parent, p.x + k * d.z * (w * 0.5 + 0.02), heightAt(t) + 0.04, p.z - k * d.x * (w * 0.5 + 0.02), 0.45);
		}
	};
	// A tier of the sanctuary : pearl stone, its face in rounded ribs, an aqua band, a gold cornice
	const tier = (parent, x0, x1, z0, z1, h) => {
		plain(block(parent, [x0, 0, z0], [x1, h, z1], C.pearlDeep, 0.03));
		add(parent, S.box(x1 - x0, 0.12, z1 - z0, C.pearl, 0.1, { steps: 3, pattern: "cobble", scale: 1.2 }), (x0 + x1) / 2, h - 0.05, (z0 + z1) / 2);
		for (let x = x0 + 0.27; x < x1 - 0.1; x += 0.5) {
			add(parent, mesh(new THREE.CylinderGeometry(0.2, 0.25, h - 0.26, 10, 1, false, -Math.PI / 2, Math.PI), x % 1 < 0.5 ? C.pearl : C.pearlShade, { steps: 3 }), x, (h - 0.26) / 2, z1);
		}
		for (let z = z0 + 0.25; z < z1 - 0.1; z += 0.5) {
			const c = mesh(new THREE.CylinderGeometry(0.2, 0.25, h - 0.26, 10, 1, false, Math.PI, Math.PI), C.pearlShade, { steps: 3 });
			add(parent, c, x0, (h - 0.26) / 2, z);
		}
		add(parent, S.box(x1 - x0 + 0.1, 0.08, 0.1, C.aqua, 0.3, { steps: 3 }), (x0 + x1) / 2, h - 0.22, z1 + 0.2);
		add(parent, S.box(x1 - x0 + 0.16, 0.07, 0.16, C.gold, 0.3, { steps: 3 }), (x0 + x1) / 2, h - 0.08, z1 + 0.02);
		add(parent, S.box(0.1, 0.08, z1 - z0, C.aqua, 0.3, { steps: 3 }), x0 - 0.2, h - 0.22, (z0 + z1) / 2);
	};
	// A round basin of pearl with its gold rim, the water in it, its glints
	const basin = (parent, x, y, z, r) => {
		add(parent, mesh(new THREE.CylinderGeometry(r + 0.12, r + 0.16, 0.2, 28), C.pearl, { steps: 3 }), x, y + 0.1, z);
		add(parent, mesh(new THREE.TorusGeometry(r + 0.1, 0.04, 4, 32), C.gold, { steps: 3 }), x, y + 0.2, z).rotation.x = Math.PI / 2;
		add(parent, plain(mesh(new THREE.CircleGeometry(r, 28), C.shallow, { flat: true })), x, y + 0.205, z).rotation.x = -Math.PI / 2;
		ring(parent, x, z, r * 0.55, y + 0.21);
	};

	// ------------------------------------------------------------------ the ancient tiles of the land
	// Flagstones of teal stone carved as the walls of an old water temple : grooves crossing in an ogee lattice (cells
	// like leaves), a raised teardrop in each, curling tendrils, a carved border ; a medallion (rings, a crest of three
	// fins). Whole in the middle of their plaza, broken, sunken and taken by the grass toward its edges
	const STONE = { top: "#74c2bc", side: "#4f9aa0", groove: "#2a6676", relief: "#b4ece2", moss: "#9cbc50", dust: "#b49c6c", dirt: "#8a6e48", earth: "#bfa070" };
	// (a colour taken toward another by t : the years laying dust and sand on the stone)
	const toward = (a, b, t) => "#" + new THREE.Color(a).lerp(new THREE.Color(b), t).getHexString();
	const ribbon = (points, w, clip = null) => {
		const positions = [];
		for (let i = 0; i + 1 < points.length; i++) {
			const [ax, az] = points[i], [bx, bz] = points[i + 1];
			if (clip && !clip((ax + bx) / 2, (az + bz) / 2)) continue;
			const len = Math.hypot(bx - ax, bz - az) || 1;
			const nx = (-(bz - az) / len) * w / 2, nz = ((bx - ax) / len) * w / 2;
			positions.push(ax + nx, 0, az + nz, bx + nx, 0, bz + nz, bx - nx, 0, bz - nz, ax + nx, 0, az + nz, bx - nx, 0, bz - nz, ax - nx, 0, az - nz);
		}
		const g = new THREE.BufferGeometry();
		g.setAttribute("position", new THREE.Float32BufferAttribute(positions, 3));
		g.computeVertexNormals();
		return g;
	};
	const arcPoints = (cx, cz, r, a0, a1, n = 10) => Array.from({ length: n + 1 }, (_, i) => { const a = a0 + (a1 - a0) * (i / n); return [cx + Math.cos(a) * r, cz + Math.sin(a) * r]; });
	// The carving of a tile (s its side, at the origin) : grooves and reliefs, as two lists of geometries
	const carving = (s, kind, clip = null) => {
		const grooves = [], reliefs = [];
		const R = (points, w) => ribbon(points, w, clip);
		const h = s / 2, w = s * 0.035;
		const frame = h * 0.86;
		grooves.push(R([[-frame, -frame], [frame, -frame], [frame, frame], [-frame, frame], [-frame, -frame]], w));
		if (kind === "medallion") {
			for (const r of [0.78, 0.6]) grooves.push(R(arcPoints(0, 0, h * r, 0, Math.PI * 2, 32), w));
			for (let k = -1; k <= 1; k++) {
				const a = -Math.PI / 2 + k * 0.62;
				const fin = new THREE.CircleGeometry(1, 12);
				fin.scale(h * 0.11, h * 0.36, 1);
				fin.translate(0, h * 0.22, 0);
				fin.rotateZ(a + Math.PI / 2);
				fin.rotateX(-Math.PI / 2);
				reliefs.push(fin);
			}
			const gem = new THREE.CircleGeometry(h * 0.1, 14);
			gem.rotateX(-Math.PI / 2);
			reliefs.push(gem);
			for (let i = 0; i < 4; i++) {
				const a = i * Math.PI / 2 + Math.PI / 4;
				grooves.push(R(arcPoints(Math.cos(a) * frame * 0.92, Math.sin(a) * frame * 0.92, h * 0.16, a + Math.PI * 0.6, a + Math.PI * 1.4, 8), w));
			}
			return { grooves, reliefs };
		}
		// The ogee lattice : two waves of opposite phases per row, crossing into leaf-shaped cells
		const rows = [-0.42, 0.42].map((k) => k * frame);
		const amp = frame * 0.38;
		for (const k of rows) {
			for (const sign of [1, -1]) {
				const pts = [];
				for (let i = 0; i <= 20; i++) {
					const x = -frame + (2 * frame * i) / 20;
					pts.push([x, k + sign * amp * Math.sin((Math.PI * (x + frame)) / frame)]);
				}
				grooves.push(R(pts, w));
			}
			// A teardrop in each cell, its tendrils at the crossings
			for (const cx of [-frame / 2, frame / 2]) {
				const drop = new THREE.CircleGeometry(1, 14);
				drop.scale(frame * 0.12, amp * 0.42, 1);
				drop.rotateX(-Math.PI / 2);
				drop.translate(cx, 0, k);
				reliefs.push(drop);
			}
			for (const cx of [-frame, 0, frame]) {
				const side = cx === 0 ? 1 : -Math.sign(cx);
				grooves.push(R(arcPoints(cx + side * frame * 0.12, k, frame * 0.1, Math.PI, Math.PI * (kind === "lattice" ? 2.6 : 2.2), 10), w * 0.8));
			}
		}
		return { grooves, reliefs };
	};
	// A tile by its corners (as the grounds of the game blend : each corner of the grid stone or grass) : corners
	// [-x-z, +x-z, +x+z, -x+z], 1 stone, 0 grass ; the stone kept where their blend passes a worn threshold (a function of
	// the world : the cuts of two neighbours meet), sand and dirt along the cut, a fragment past it
	const threshold = (px, pz) => 0.5 + 0.1 * Math.sin(px * 5.3 + 1.7) * Math.cos(pz * 4.1 + 0.3) + 0.05 * Math.sin((px + pz) * 9.0) + 0.015 * Math.cos(px * 23.0 - pz * 19.0);
	const ancientTile = (parent, x, z, s, kind, corners) => {
		const g = new THREE.Group();
		const h = s / 2 - 0.015;
		const blend = (lx, lz, c = corners) => {
			const u = (lx + h) / (2 * h), v = (lz + h) / (2 * h);
			return c[0] * (1 - u) * (1 - v) + c[1] * u * (1 - v) + c[2] * u * v + c[3] * (1 - u) * v;
		};
		const kept = corners.reduce((a, b) => a + b, 0);
		const wear = (4 - kept) / 4;
		const CORNER = [[-h, -h], [h, -h], [h, h], [-h, h]];
		// The pieces of stone : the whole square, else one outline per piece, traced around an anchor in it
		const pieces = [];
		const trace = (c) => {
			const ks = c.map((k, i) => (k ? CORNER[i] : null)).filter(Boolean);
			const ax = ks.reduce((a, p) => a + p[0], 0) / ks.length * 0.75, az = ks.reduce((a, p) => a + p[1], 0) / ks.length * 0.75;
			const out = [];
			for (let i = 0; i < 72; i++) {
				const a = (i / 72) * Math.PI * 2, dx = Math.cos(a), dz = Math.sin(a);
				let r = 0;
				for (let step = 0.008; r < 2 * s; r += step) {
					const px = ax + dx * (r + step), pz = az + dz * (r + step);
					if (Math.abs(px) > h || Math.abs(pz) > h || blend(px, pz, c) < threshold(x + px, z + pz)) break;
				}
				out.push([ax + dx * r, az + dz * r]);
			}
			return out;
		};
		if (kept === 4) pieces.push([[-h, -h], [h, -h], [h, h], [-h, h]]);
		else if (kept === 2 && corners[0] === corners[2]) for (const i of [0, 1, 2, 3]) { if (corners[i]) pieces.push(trace(corners.map((_, j) => (j === i ? 1 : 0)))); }
		else if (kept > 0) pieces.push(trace(corners));
		const stone = rand() < 0.3 ? "#86cdc4" : (rand() < 0.3 ? "#68b2b4" : STONE.top);
		const tone = toward(stone, STONE.dust, Math.min(0.55, 0.08 + wear * 0.6));
		for (const outline of pieces) if (outline.length > 2) slab(g, poly(outline), 0.06, tone, { pattern: "plaster", scale: 2 });
		const inStone = (px, pz) => pieces.some((o) => inside(o, px, pz));
		const clip = kept === 4 ? null : (px, pz) => inStone(px * 1.04, pz * 1.04);
		const { grooves, reliefs } = carving(s, kind, clip);
		if (wear > 0 && rand() < 0.6) {
			const a = rand() * Math.PI;
			grooves.push(ribbon([[-Math.cos(a) * h, -Math.sin(a) * h], [(rand() - 0.5) * 0.2, (rand() - 0.5) * 0.2], [Math.cos(a + 0.4) * h, Math.sin(a + 0.4) * h]], 0.022, clip ?? (() => true)));
		}
		const keptReliefs = reliefs.filter((r) => { r.computeBoundingBox(); const c = new THREE.Vector3(); r.boundingBox.getCenter(c); return !clip || clip(c.x, c.z); });
		const carved = new THREE.Group();
		carved.add(plain(mesh(mergeGeometries(grooves), toward(STONE.groove, STONE.dirt, Math.min(0.7, 0.15 + wear * 0.7)), { flat: true })));
		if (keptReliefs.length) {
			const r = plain(mesh(mergeGeometries(keptReliefs), toward(STONE.relief, STONE.dust, Math.min(0.6, 0.1 + wear * 0.6)), { steps: 3 }));
			r.position.y = 0.004;
			carved.add(r);
		}
		carved.traverse((c) => { c.userData.noShadow = true; });
		if (pieces.length) add(g, carved, 0, 0.062, 0);
		// Along the cut : sand and earth half over the stone, dirt stains ; past it, a fragment, a tuft
		for (const outline of pieces) {
			for (let i = 0; i < outline.length; i += 9) {
				const [px, pz] = outline[i];
				if (Math.abs(px) > h - 0.02 || Math.abs(pz) > h - 0.02 || kept === 4) continue;
				flat(g, ellipse(px * 1.03, pz * 1.03, 0.04 + rand() * 0.05, 0.03 + rand() * 0.04, 0.35, 10), mat(rand() < 0.55 ? C.sand : STONE.earth, { pattern: "dirt", scale: 1.5 }), 0.07 + rand() * 0.002);
				if (rand() < 0.15) flat(g, ellipse(px * 0.8, pz * 0.8, 0.04 + rand() * 0.05, 0.03 + rand() * 0.04, 0.4, 10), mat(STONE.dirt, { flat: true }), 0.069);
			}
		}
		if (kept < 4) {
			// The sandy earth where the stone was : around the cut, thinning out toward the grass corners
			for (let i = 0; i < 4; i++) {
				if (corners[i]) continue;
				const [qx, qz] = CORNER[i];
				flat(g, ellipse(qx * 0.5, qz * 0.5, h * 0.42, h * 0.34, 0.15, 18), mat(rand() < 0.5 ? STONE.earth : C.sand, { pattern: "dirt", scale: 1.5 }), 0.003 + i * 0.0005);
			}
			for (let i = 0; i < 1 + (rand() < 0.4 ? 1 : 0); i++) {
				const px = (rand() - 0.5) * 2 * h * 0.85, pz = (rand() - 0.5) * 2 * h * 0.85;
				if (inStone(px, pz)) continue;
				if (rand() < 0.6) {
					const f = add(g, S.box(0.12 + rand() * 0.14, 0.05, 0.1 + rand() * 0.12, toward(STONE.top, STONE.dust, 0.5 + rand() * 0.2), 0.1, { steps: 3 }), px, 0.02, pz);
					f.rotation.y = rand() * 3;
				} else duneGrass(g, px, 0, pz, 0.35 + rand() * 0.2);
			}
		}
		add(parent, g, x, 0, z);
		return g;
	};
	// A plaza of them : the corners of its grid stone within a worn radius around (cx, cz), where "keep" allows ;
	// each tile drawn by its four corners. The tiles laid, for the grass to avoid
	const ancientPlaza = (parent, cx, cz, radius, keep) => {
		const stoneAt = (vx, vz) => keep(vx, vz) && Math.hypot((vx - cx) * 0.85, vz - cz) < radius + 0.6 * Math.sin(Math.atan2(vz - cz, vx - cx) * 3 + 1.1) + 0.3 * Math.sin(vx * 1.7 + vz * 2.3) ? 1 : 0;
		const laid = [];
		const n = Math.ceil(radius + 2);
		for (let gz = Math.floor(cz - n); gz <= cz + n; gz++) {
			for (let gx = Math.floor(cx - n); gx <= cx + n; gx++) {
				const corners = [stoneAt(gx, gz), stoneAt(gx + 1, gz), stoneAt(gx + 1, gz + 1), stoneAt(gx, gz + 1)];
				if (!corners.some(Boolean)) continue;
				const x = gx + 0.5, z = gz + 0.5;
				const kind = Math.hypot(x - cx, z - cz) < 0.75 ? "medallion" : ((gx + gz) % 2 ? "lattice" : "ogee");
				ancientTile(parent, x, z, 1, kind, corners);
				laid.push([x, z, (4 - corners.reduce((a, b) => a + b, 0)) / 4]);
			}
		}
		return laid;
	};

	// ------------------------------------------------------------------ the pieces of the old ports (the kit : scenes/tiles_city.js)
	const P = { plank: "#b07a48", plankPale: "#cf9c64", plankDeep: "#7a5030", roof: "#d98a4a", roofDeep: "#b0643a", roofPale: "#eaa868", crest: "#e8c070", pennantA: "#3aa8a0", pennantB: "#e07038", rockWall: "#8e8a86", rockTop: "#a8a49c" };
	// A round hut on stilts : its deck, a body of planks swelling a little, a cone of shingles, a crest, pennants
	const roundHut = (parent, x, z, r = 1.0, stilt = 0.5, turn = 0) => {
		const h = new THREE.Group();
		add(h, mesh(new THREE.CylinderGeometry(r + 0.45, r + 0.45, 0.08, 24), P.plankPale, { steps: 3, pattern: "planks", scale: 4 }), 0, stilt, 0);
		for (let i = 0; i < 8; i++) {
			const a = (i / 8) * Math.PI * 2;
			add(h, mesh(new THREE.CylinderGeometry(0.06, 0.07, stilt, 7), P.plankDeep, { steps: 3 }), Math.cos(a) * (r + 0.32), stilt / 2, Math.sin(a) * (r + 0.32));
		}
		const body = new THREE.LatheGeometry([[r * 0.88, 0], [r, 0.35], [r * 1.02, 0.6], [r * 0.95, 0.95], [r * 0.9, 1.05]].map(([a, b]) => new THREE.Vector2(a, b)), 20);
		add(h, mesh(body, P.plank, { steps: 3, pattern: "planks", scale: 3 }), 0, stilt + 0.04, 0);
		// the door, two round windows, a lantern
		add(h, S.box(0.36, 0.62, 0.08, C.opening, 0.2, { flat: true }), 0, stilt + 0.36, r * 0.96);
		for (const s of [-1, 1]) {
			const a = Math.PI / 2 + s * 0.75;
			const w = mesh(new THREE.CircleGeometry(0.12, 12), "#f6d28a", { flat: true });
			w.rotation.y = Math.PI / 2 - a;
			add(h, w, Math.cos(a) * (r * 1.03), stilt + 0.6, Math.sin(a) * (r * 1.03));
		}
		// The roof : a wide cone of shingles in rows, its rim, a carved crest and a finial
		for (let k = 0; k < 4; k++) {
			const rr = (r + 0.55) * (1 - k * 0.22), hh = 0.32;
			add(h, mesh(new THREE.ConeGeometry(rr, hh + 0.12, 24, 1, true), k % 2 ? P.roof : P.roofPale, { steps: 3, side: THREE.DoubleSide }), 0, stilt + 1.12 + k * 0.24, 0);
		}
		add(h, mesh(new THREE.TorusGeometry(r + 0.5, 0.05, 4, 28), P.roofDeep, { steps: 3 }), 0, stilt + 1.0, 0).rotation.x = Math.PI / 2;
		const crest = new THREE.Shape();
		crest.moveTo(-0.3, 0); crest.quadraticCurveTo(-0.38, 0.35, -0.12, 0.55); crest.lineTo(0, 0.42); crest.lineTo(0.12, 0.55); crest.quadraticCurveTo(0.38, 0.35, 0.3, 0);
		const c = mesh(new THREE.ExtrudeGeometry(crest, { depth: 0.06, bevelEnabled: false }), P.crest, { steps: 3 });
		add(h, c, 0, stilt + 1.95, -0.03);
		// Pennants under the eaves : triangles of two colours, the spiral of the land on them
		for (let i = 0; i < 10; i++) {
			const a = (i / 10) * Math.PI * 2;
			const tri = new THREE.Shape([new THREE.Vector2(-0.14, 0), new THREE.Vector2(0.14, 0), new THREE.Vector2(0, -0.34)]);
			const p = mesh(new THREE.ShapeGeometry(tri), i % 2 ? P.pennantA : P.pennantB, { flat: true, side: THREE.DoubleSide });
			p.rotation.y = Math.PI / 2 - a;
			add(h, p, Math.cos(a) * (r + 0.5), stilt + 0.98, Math.sin(a) * (r + 0.5));
			const spiral = mesh(new THREE.TorusGeometry(0.05, 0.012, 3, 10, Math.PI * 1.5), C.foam, { flat: true });
			spiral.rotation.y = Math.PI / 2 - a;
			add(h, spiral, Math.cos(a) * (r + 0.52), stilt + 0.86, Math.sin(a) * (r + 0.52));
		}
		// A ladder down from the deck
		for (let k = 0; k < 3; k++) add(h, S.box(0.5, 0.05, 0.12, P.plankPale, 0.25, { steps: 3 }), 0, stilt - 0.12 - k * 0.14, r + 0.55 + k * 0.12);
		h.rotation.y = turn;
		add(parent, h, x, 0, z);
		return h;
	};
	const rack = (parent, x, z) => {
		const r = new THREE.Group();
		for (const s of [-1, 1]) add(r, S.box(0.06, 0.9, 0.06, P.plankDeep, 0.3, { steps: 3 }), s * 0.5, 0.45, 0);
		add(r, S.box(1.1, 0.05, 0.05, P.plank, 0.3, { steps: 3 }), 0, 0.86, 0);
		for (let i = 0; i < 5; i++) add(r, S.blob(0.06, 0.16, 0.03, i % 2 ? "#9ab0c0" : "#c0a080"), -0.4 + i * 0.2, 0.7, 0.02);
		add(parent, r, x, 0, z);
	};

	// A fire pit : a ring of stones, its logs, a flame ; a bench on each side
	const firePit = (parent, x, z) => {
		const fire = new THREE.Group();
		for (let i = 0; i < 7; i++) rock(fire, 0.1, Math.cos(i) * 0.32, 0.03, Math.sin(i) * 0.32, 0.7);
		for (let i = 0; i < 3; i++) add(fire, S.box(0.4, 0.06, 0.06, P.plankDeep, 0.3, { steps: 3 }), 0, 0.06, 0).rotation.y = i;
		add(fire, mesh(new THREE.ConeGeometry(0.14, 0.32, 6), "#f2a030", { flat: true }), 0, 0.2, 0);
		add(parent, fire, x, 0, z);
		for (const s of [-1, 1]) add(parent, S.box(0.8, 0.12, 0.2, P.plank, 0.3, { steps: 3 }), x + s * 0.85, 0.16, z).rotation.y = Math.PI / 2;
	};
	// A barrel of planks
	const barrel = (parent, x, z) => add(parent, mesh(new THREE.CylinderGeometry(0.17, 0.15, 0.38, 12), P.plankPale, { steps: 3, pattern: "planks", scale: 5 }), x, 0.19, z);

	// ------------------------------------------------------------------ the old port (--option port=1)
	// A village of fishers below a cliff : round huts of planks on stilts under cones of shingles (a carved crest, pennants
	// with the spiral of the land), a boardwalk along the sea wall, steps down to the beach, boats drawn up, a jetty, fish
	// drying, leaning palms ; the jade grass
	if (options.port) {
		const prand = S.random(Number(options.seed ?? 9));
		[C.dune, C.duneGrass, C.grassShadow, C.duneGrassDeep] = ["#78c8a4", "#a6dcbc", "#52a888", "#56aa8c"];
		const g = new THREE.Group();
		root.add(g);
		const sea0 = plain(mesh(new THREE.PlaneGeometry(60, 40), C.deep, { flat: true }));
		sea0.rotation.x = -Math.PI / 2;
		add(g, sea0, 9, -0.3, 12);
		flat(g, poly([[-10, 9.6], [30, 9.6], [30, 12.6], [-10, 12.6]]), mat(C.mid, { flat: true }), -0.29);
		flat(g, poly([[-10, 6.6], [30, 6.6], [30, 10.8], [-10, 10.8]]), mat(C.shallow, { flat: true }), -0.28);
		flat(g, poly([[-10, 6.6], [30, 6.6], [30, 9.6], [-10, 9.6]]), mat(C.shallowPale, { flat: true }), -0.27);
		for (let x = -6; x < 24; x += 1.1) ring(g, x + prand() * 0.4, 9.2 + 0.3 * Math.sin(x * 0.7), 0.35 + prand() * 0.2, -0.25);
		waves(g, -4, 11.6, 24, 16, () => true, C.deepCrest, 0.7);
		// The beach (sand, lower), the grass on the terrace behind the sea wall, the cliff at the back
		const beach = poly(smooth([[-6, 6.4], [24, 6.4], [24, 8.6], [16, 9.2], [10, 8.4], [5, 9.0], [-6, 8.7]]));
		slab(g, beach, 0.3, C.sand, { pattern: "dirt", scale: 1.5 });
		add(g, S.box(32, 1.0, 7, C.rockWall, 0.05, { steps: 3 }), 9, 0.2, 2.9);
		const grassTop = flat(g, poly([[-7, -0.6], [25, -0.6], [25, 6.4], [-7, 6.4]]), mat(C.dune, { pattern: "grass" }), 0.705);
		void grassTop;
		// The sea wall : rows of grey stones along its face
		for (let x = -6; x < 24; x += 0.55) rock(g, 0.3 + prand() * 0.08, x + prand() * 0.2, 0.32, 6.42, 0.8, prand() < 0.5 ? P.rockWall : P.rockTop);
		// The cliff behind : tiers of pale grey rock, moss on their ledges
		for (const [z, h, x0, x1] of [[-1.2, 2.4, -7, 25], [-2.2, 4.0, -7, 25]]) {
			add(g, S.box(x1 - x0, h, 1.4, "#9c9890", 0.08, { steps: 3, facets: true }), (x0 + x1) / 2, 0.7 + h / 2, z);
			flat(g, poly([[x0, z - 0.7], [x1, z - 0.7], [x1, z + 0.7], [x0, z + 0.7]]), mat("#8cc49c", { pattern: "grass" }), 0.7 + h + 0.01);
			for (let x = x0; x < x1; x += 0.7) rock(g, 0.38 + prand() * 0.15, x + prand() * 0.3, 0.7 + prand() * (h - 0.5), z + 0.72, 0.85, "#aaa69e");
		}
		const top = new THREE.Group();
		top.position.y = 0.7;
		g.add(top);
		// The boardwalk along the edge of the terrace, its posts down the sea wall
		for (let x = -6; x < 24; x += 0.24) add(top, S.box(0.22, 0.06, 0.9, (Math.round(x / 0.24) % 3) ? P.plankPale : P.plank, 0.25, { steps: 3, pattern: "planks", scale: 4 }), x, 0.06, 5.95);
		for (let x = -6; x < 24; x += 1.2) {
			add(g, S.box(0.1, 1.0, 0.1, P.plankDeep, 0.3, { steps: 3 }), x, 0.5, 6.42);
			add(top, S.box(0.06, 0.38, 0.06, P.plankDeep, 0.3, { steps: 3 }), x, 0.25, 6.38);
		}
		add(top, S.box(30, 0.05, 0.06, P.plank, 0.3, { steps: 3 }), 9, 0.42, 6.38);
		// Steps from the boardwalk down to the beach
		for (const sx of [2.5, 13.5]) for (let k = 0; k < 4; k++) add(g, S.box(1.0, 0.1, 0.3, P.plankPale, 0.25, { steps: 3, pattern: "planks", scale: 4 }), sx, 0.65 - k * 0.12, 6.6 + k * 0.28);
		roundHut(top, 2.2, 2.6, 1.05, 0.55);
		roundHut(top, 10.4, 2.0, 1.2, 0.65);
		roundHut(top, 15.6, 3.4, 0.95, 0.5, -0.2);
		roundHut(top, -3.6, 3.0, 0.9, 0.45, 0.3);
		// Around them : drying racks of fish, barrels, a fire pit, nets, benches
		rack(top, 5.2, 4.6);
		rack(top, 13.0, 4.8);
		nets(top, 7.4, 0, 4.4, 0.9);
		for (const [x, z] of [[4.2, 3.4], [4.5, 3.8], [12.4, 3.6], [17.6, 4.8]]) barrel(top, x, z);
		firePit(top, 7.8, 2.6);
		// Palms leaning over the beach and the huts, grass, flowers
		for (const [x, z, hgt, lean] of [[0.4, 4.9, 2.6, 0.9], [6.4, 1.2, 2.8, 0.4], [8.6, 5.0, 2.4, 1.1], [12.6, 0.9, 3.0, 0.3], [18.4, 2.0, 2.6, 0.5], [20.6, 4.6, 2.4, 0.9], [-5.4, 1.0, 2.7, 0.5]]) palm(top, x, 0, z, hgt, lean);
		for (let i = 0; i < 40; i++) duneGrass(top, -6 + prand() * 29, 0, 0 + prand() * 5.2, 0.55 + prand() * 0.3);
		// The beach : boats drawn up, a jetty out to the sea, shells, a lone figure
		const sand = new THREE.Group();
		sand.position.y = 0.3;
		g.add(sand);
		boat(sand, 5.0, 7.6, 0.4);
		boat(sand, 6.6, 7.8, -0.2);
		boat(g, 18.2, 10.6, 0.1);
		walk(g, [[10.6, 7.6], [10.8, 11.2]], 0.45, 0.7);
		for (const [x, z] of [[1.2, 7.8], [15.6, 8.0], [21.0, 7.6]]) shell(sand, x, 0, z);
		for (let i = 0; i < 5; i++) rock(sand, 0.14 + prand() * 0.1, -4 + prand() * 26, 0.02, 7.0 + prand() * 1.4, 0.6);
		const hh = hero(THREE, S);
		hh.pose({ row: 2, column: 1 });
		add(top, hh.root, 8.6, 0.06, 5.9);
		S.ink(root);
		const views = [
			{ name: "port_map", size: [20 * 48, 12 * 48], oblique: OBLIQUE, target: [8.6, 4.6], key: false, background: C.deep, ink: 1.5, wash: 0.5, supersample: 3, shadows: 18, shadowCenter: [8.6, 0, 4] },
			{ name: "port_diorama", size: [1200, 640], perspective: true, fov: 32, target: [8.4, 1.0, 4.0], elevation: 22, yaw: -12, distance: 24, background: "#bfe0f0", ink: 1.5, wash: 0.5, supersample: 2, shadows: 18, shadowCenter: [8.6, 0, 4] },
		];
		return { root, views };
	}

	// ------------------------------------------------------------------ the city of the tides (--option city=1)
	// A design of a city centre of the land, made as the generator would make it : terraces by the distance to its temple,
	// a maze of streets on a grid of nodes (a spanning tree and some loops), plazas at some nodes, stairs where a street
	// climbs a terrace, the canal of the spring from the temple down to the sea (waterfalls, bridges), a house on each plot
	if (options.city) {
		const W = 33, H = 24, STEP = 4, SEA = 21;
		const crand = S.random(Number(options.seed ?? 5));
		const level = [], kind = [];
		const TX = 16, TZ = 4;
		for (let z = 0; z < H; z++) {
			level.push([]); kind.push([]);
			for (let x = 0; x < W; x++) {
				const d = Math.hypot((x - TX) * 0.75, z - TZ) + 0.9 * Math.sin(x * 0.7) + 0.6 * Math.cos(z * 0.9 + x * 0.3);
				level[z].push(z >= SEA ? -1 : Math.abs(x - TX) <= 4 && z <= TZ + 2 ? 3 : d < 8 ? 2 : d < 13.5 ? 1 : 0);
				kind[z].push(z >= SEA ? "sea" : "grass");
			}
		}
		// The nodes : every STEP blocks ; the maze between them (a spanning tree, randomized, then some loops)
		const NX = Math.floor((W - 1) / STEP) + 1, NZ = Math.floor((SEA - 1) / STEP) + 1;
		const nlevel = (i, j) => level[j * STEP][i * STEP];
		const seen = new Set(), edges = new Set();
		const key = (i, j) => i + "," + j;
		const ekey = (a, b) => [a, b].sort().join("|");
		const stack = [[4, 2]];
		seen.add(key(4, 2));
		while (stack.length) {
			const [i, j] = stack[stack.length - 1];
			const next = [[1, 0], [-1, 0], [0, 1], [0, -1]].map(([di, dj]) => [i + di, j + dj])
				.filter(([a, b]) => a >= 0 && b >= 0 && a < NX && b < NZ && !seen.has(key(a, b)) && Math.abs(nlevel(a, b) - nlevel(i, j)) <= 1);
			if (!next.length) { stack.pop(); continue; }
			const [a, b] = next[Math.floor(crand() * next.length)];
			seen.add(key(a, b));
			edges.add(ekey(key(i, j), key(a, b)));
			stack.push([a, b]);
		}
		for (let j = 0; j < NZ; j++) for (let i = 0; i < NX; i++) for (const [a, b] of [[i + 1, j], [i, j + 1]]) {
			if (a < NX && b < NZ && crand() < 0.18 && Math.abs(nlevel(a, b) - nlevel(i, j)) <= 1) edges.add(ekey(key(i, j), key(a, b)));
		}
		for (const e of edges) {
			const [[i0, j0], [i1, j1]] = e.split("|").map((k) => k.split(",").map(Number));
			for (let t = 0; t <= STEP; t++) {
				const x = i0 * STEP + (i1 - i0) * t, z = j0 * STEP + (j1 - j0) * t;
				kind[z][x] = "street";
			}
		}
		// The plazas : at some nodes on each level, 5 x 5 (the temple's 7 x 5)
		const plazas = [];
		const plaza = (cx, cz, rx, rz, what) => {
			for (let z = cz - rz; z <= cz + rz; z++) for (let x = cx - rx; x <= cx + rx; x++) if (z >= 0 && x >= 0 && z < SEA && x < W && (level[z][x] === level[cz][cx] || what === "temple")) kind[z][x] = "plaza";
			plazas.push([cx, cz, what]);
		};
		plaza(16, 4, 4, 2, "temple");
		plaza(8, 12, 1, 1, "fountain");
		plaza(28, 8, 1, 1, "crystal");
		plaza(20, 16, 2, 1, "arch");
		plaza(4, 16, 1, 1, "fountain");
		// The canal of the spring : from the temple down to the sea, a column of water ; waterfalls at its steps, bridges
		const CX = 18;
		for (let z = 7; z < SEA; z++) kind[z][CX] = kind[z][CX] === "street" || kind[z][CX] === "plaza" ? "bridge" : "canal";
		// Stairs : a street cell whose neighbour along the street is higher
		const at = (x, z) => (x >= 0 && z >= 0 && x < W && z < H ? kind[z][x] : "none");
		const walked = (k) => k === "street" || k === "plaza" || k === "stairs" || k === "bridge";
		const stairs = [];
		for (let z = 0; z < SEA; z++) for (let x = 0; x < W; x++) {
			if (kind[z][x] !== "street") continue;
			for (const [dx, dz] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
				if (walked(at(x + dx, z + dz)) && level[z + dz][x + dx] === level[z][x] + 1) { kind[z][x] = "stairs"; stairs.push([x, z, dx, dz]); break; }
			}
		}
		// The plots : 3 x 3 between the streets, a building on each (or a garden) ; halves where a terrace cuts one
		const plots = [];
		const free = (cells, l) => cells.every(([a, b]) => kind[b][a] === "grass" && level[b][a] === l);
		for (let j = 0; j + 1 < NZ; j++) for (let i = 0; i + 1 < NX; i++) {
			const x = i * STEP + 1, z = j * STEP + 1;
			const square = [];
			for (let b = 0; b < 3; b++) for (let a = 0; a < 3; a++) square.push([x + a, z + b]);
			if (free(square, level[z][x])) { plots.push([x + 1.5, z + 1.5, 3, 3]); continue; }
			for (const [ox, oz, w, d] of [[0, 0, 3, 2], [0, 1, 3, 2], [0, 0, 2, 3], [1, 0, 2, 3], [0, 0, 2, 2], [1, 1, 2, 2], [1, 0, 2, 2], [0, 1, 2, 2]]) {
				const cells = [];
				for (let b = 0; b < d; b++) for (let a = 0; a < w; a++) cells.push([x + ox + a, z + oz + b]);
				if (free(cells, level[z + oz][x + ox])) { plots.push([x + ox + w / 2, z + oz + d / 2, w, d]); break; }
			}
		}

		// The teal grass of the land
		const TEALS = [["#b8cc5a", "#c8c46a", "#9ab048", "#a8b850"], ["#5cbca4", "#8ad4b8", "#3f9c8a", "#3c9c88"], ["#48a89c", "#7cc8b8", "#30867e", "#2e8a80"], ["#78c8a4", "#a6dcbc", "#52a888", "#56aa8c"]];
		const pick = TEALS[Number(options.grass ?? 1)];
		[C.dune, C.duneGrass, C.grassShadow, C.duneGrassDeep] = pick;
		const g = new THREE.Group();
		root.add(g);
		const sea0 = plain(mesh(new THREE.PlaneGeometry(80, 40), C.deep, { flat: true }));
		sea0.rotation.x = -Math.PI / 2;
		add(g, sea0, W / 2, -0.4, 26);
		flat(g, poly([[-20, SEA - 0.4], [W + 20, SEA - 0.4], [W + 20, SEA + 2.2], [-20, SEA + 2.2]]), mat(C.shallow, { flat: true }), -0.38);
		waves(g, -4, SEA + 2.2, W + 4, SEA + 8, () => true, C.deepCrest, 0.7);
		const top = (x, z) => Math.max(0, level[z][x]) * 1.0;
		const sunk = (x, z) => (kind[z][x] === "canal" || kind[z][x] === "bridge" ? 0.35 : 0);
		// The ground : terraces of pearl stone (a run of a row a block), their tops grass, streets, plazas
		for (let z = 0; z < SEA; z++) {
			for (let x0 = 0; x0 < W;) {
				let x1 = x0;
				while (x1 + 1 < W && level[z][x1 + 1] === level[z][x0] && sunk(x1 + 1, z) === sunk(x0, z)) x1++;
				const h = top(x0, z) - sunk(x0, z);
				plain(block(g, [x0, -0.4, z], [x1 + 1, h, z + 1], C.pearlDeep, 0.02));
				x0 = x1 + 1;
			}
		}
		// Their faces where a terrace stands over the next (south) : ribs, an aqua band, a gold cornice
		for (let z = 0; z + 1 < SEA; z++) for (let x = 0; x < W; x++) {
			const dh = top(x, z) - top(x, z + 1);
			if (dh <= 0 || kind[z + 1][x] === "stairs" || sunk(x, z)) continue;
			for (const px of [x + 0.25, x + 0.75]) add(g, mesh(new THREE.CylinderGeometry(0.2, 0.25, dh - 0.2, 10, 1, false, -Math.PI / 2, Math.PI), px % 1 < 0.5 ? C.pearl : C.pearlShade, { steps: 3 }), px, top(x, z + 1) + (dh - 0.2) / 2, z + 1);
			add(g, S.box(1.02, 0.07, 0.1, C.aqua, 0.3, { steps: 3 }), x + 0.5, top(x, z) - 0.2, z + 1.18);
			add(g, S.box(1.04, 0.06, 0.12, C.gold, 0.3, { steps: 3 }), x + 0.5, top(x, z) - 0.04, z + 1.02);
		}
		// The floors by district : the temple's mosaic of waves, pearl slabs on the upper terrace, the ancient flagstones in the
		// middle town, sandy cobbles by the sea ; the plazas a mosaic of rings around their piece
		const plazaOf = (x, z) => plazas.find(([px, pz, what]) => Math.abs(px - x) <= (what === "temple" ? 4 : 2) && Math.abs(pz - z) <= 2 && level[pz][px] === level[z][x]);
		const floor = (cell, x, z, k, centre) => {
			const l = level[z][x];
			const p = k === "plaza" ? plazaOf(x, z) : null;
			if (l === 3 || (p && p[2] === "temple")) {
				add(cell, S.box(0.98, 0.06, 0.98, (x + z) % 2 ? C.pearl : C.pearlShade, 0.12, { steps: 3 }), 0, 0.03, 0);
				for (const r of [0.22, 0.4]) {
					const wave = plain(mesh(new THREE.TorusGeometry(r, 0.035, 3, 16, Math.PI), r < 0.3 ? C.aqua : C.aquaDeep, { flat: true }));
					wave.rotation.x = -Math.PI / 2;
					add(cell, wave, (x % 2 ? 0.25 : -0.25), 0.065, 0.2).userData.noShadow = true;
				}
				return;
			}
			if (p) {
				add(cell, S.box(0.99, 0.05, 0.99, C.pearl, 0.04, { steps: 3, pattern: "cobble", scale: 2.5 }), 0, 0.025, 0);
				return;
			}
			if (l === 2) {
				for (const h of [-0.25, 0.25]) add(cell, S.box((z + (h > 0 ? 1 : 0)) % 2 ? 0.98 : 0.62, 0.06, 0.47, (x * 3 + z + (h > 0 ? 1 : 0)) % 3 ? C.pearl : C.pearlShade, 0.15, { steps: 3 }), (z % 2 ? 0.18 : -0.18) * ((z + (h > 0 ? 1 : 0)) % 2 ? 0 : 1), 0.03, h);
				return;
			}
			if (l === 1) {
				const corners = cornersOf(x, z);
				if (corners.some(Boolean)) ancientTile(cell, 0, 0, 1, tileKind(x, z, centre, corners), corners);
				return;
			}
			add(cell, S.box(1.0, 0.05, 1.0, C.sand, 0.04, { steps: 3, pattern: "cobble", scale: 3 }), 0, 0.025, 0);
		};
		// The ancient flagstones of the middle town by the corners of their grid, as the game composes its grounds : a corner is
		// stone where the street is all around it ; at the edge of a street, worn by chance (more where more street touches it),
		// so the streets fray into the grass, a corner piece left here and there in it ; a medallion at the crossings
		const paved = (x, z) => x >= 0 && z >= 0 && x < W && z < SEA && level[z][x] === 1 && (kind[z][x] === "street" || kind[z][x] === "plaza");
		const hash = (a, b) => { const v = Math.sin(a * 127.1 + b * 311.7) * 43758.5453; return v - Math.floor(v); };
		// (a street's own tile : whole, a worn corner now and then where it touches the grass ; a tile of the grass beside : a corner
		// or a side spilled from the street now and then)
		const touches = (vx, vz) => [[vx - 1, vz - 1], [vx, vz - 1], [vx - 1, vz], [vx, vz]].filter(([a, b]) => paved(a, b)).length;
		const VERTS = (x, z) => [[x, z], [x + 1, z], [x + 1, z + 1], [x, z + 1]];
		const cornersOf = (x, z) => {
			if (paved(x, z)) {
				const worn = hash(x, z) < 0.3 ? Math.floor(hash(z, x) * 4) : -1;
				return VERTS(x, z).map(([vx, vz], i) => (i === worn && touches(vx, vz) < 4 ? 0 : 1));
			}
			if (hash(x + 0.3, z + 0.7) > 0.5) return [0, 0, 0, 0];
			const keep = hash(x + 0.9, z) < 0.5 ? 1 : 2;
			let kept = 0;
			return VERTS(x, z).map(([vx, vz]) => (touches(vx, vz) >= 2 && kept++ < keep && hash(vx + 0.2, vz + 0.4) < 0.8 ? 1 : 0));
		};
		const crossing = (x, z) => [[1, 0], [-1, 0], [0, 1], [0, -1]].filter(([a, b]) => paved(x + a, z + b)).length >= 3 && x % STEP === 0 && z % STEP === 0;
		const tileKind = (x, z, centre, corners) => (corners.every(Boolean) && (centre || crossing(x, z)) ? "medallion" : hash(x + 0.5, z) < 0.35 ? "lattice" : "ogee");
		const onPlot = (x, z) => plots.some(([a, b, w, d]) => Math.abs(x + 0.5 - a) < w / 2 && Math.abs(z + 0.5 - b) < d / 2);
		for (let z = 0; z < SEA; z++) for (let x = 0; x < W; x++) {
			const k = kind[z][x], y = top(x, z) + 0.002;
			const cell = new THREE.Group();
			cell.position.set(x + 0.5, y, z + 0.5);
			g.add(cell);
			if (k === "grass") {
				flat(cell, poly([[-0.5, -0.5], [0.5, -0.5], [0.5, 0.5], [-0.5, 0.5]]), mat(C.dune, { pattern: "grass" }), 0.001);
				// (The flagstones that spill from a street into the grass beside it)
				if (level[z][x] === 1 && !onPlot(x, z)) {
					const corners = cornersOf(x, z);
					if (corners.some(Boolean)) ancientTile(cell, 0, 0, 1, "ogee", corners);
				}
			} else if (k === "street" || k === "plaza") {
				if (level[z][x] === 1) flat(cell, poly([[-0.5, -0.5], [0.5, -0.5], [0.5, 0.5], [-0.5, 0.5]]), mat(C.dune, { pattern: "grass" }), 0.001);
				const centre = plazas.find(([px, pz]) => px === x && pz === z);
				floor(cell, x, z, k, centre);
			} else if (k === "canal" || k === "bridge") {
				add(cell, plain(mesh(new THREE.PlaneGeometry(1.0, 1.0), C.shallow, { flat: true })), 0, -0.2, 0).rotation.x = -Math.PI / 2;
				for (const s of [-1, 1]) add(cell, S.box(0.12, 0.4, 1, C.pearl, 0.3, { steps: 3 }), s * 0.5, -0.15, 0);
				for (const s of [-1, 1]) add(cell, S.box(0.14, 0.05, 1.0, C.aqua, 0.3, { steps: 3 }), s * 0.5, 0.06, 0);
				if (crand() < 0.5) ring(cell, (crand() - 0.5) * 0.3, (crand() - 0.5) * 0.5, 0.15, -0.18);
				if (k === "bridge") {
					add(cell, S.box(1.0, 0.1, 0.9, C.pearl, 0.25, { steps: 3 }), 0, 0.12, 0);
					for (const s of [-1, 1]) add(cell, S.box(1.0, 0.08, 0.08, C.gold, 0.3, { steps: 3 }), 0, 0.2, s * 0.44);
				}
				// Its waterfall where the canal drops a terrace
				if (z + 1 < SEA && top(x, z) > top(x, z + 1)) { const fall = new THREE.Group(); fall.position.y = top(x, z + 1); g.add(fall); waterfall(fall, x + 0.5, z + 1.02, top(x, z) - top(x, z + 1) - 0.25, 0.85); }
			}
		}
		// The stairs : steps from the street up to the higher neighbour
		for (const [x, z, dx, dz] of stairs) {
			const y = top(x, z);
			for (let k = 0; k < 5; k++) {
				const t = (k + 0.5) / 5;
				const s = S.box(dx ? 0.2 : 0.9, (k + 1) * 0.2, dz ? 0.2 : 0.9, k % 2 ? C.pearl : C.pearlShade, 0.15, { steps: 3 });
				add(g, s, x + 0.5 + dx * (t - 0.5), y + (k + 1) * 0.1, z + 0.5 + dz * (t - 0.5));
			}
			for (const side of [-1, 1]) lantern(g, x + 0.5 + (dz ? side * 0.48 : dx * -0.45), y, z + 0.5 + (dx ? side * 0.48 : dz * -0.45), 0.5);
		}
		// The houses of the plots : a round house under a scallop dome, a tower, a vaulted hall ; a garden now and then
		const door = (parent, x, z, y, face) => {
			const d = mesh(new THREE.CircleGeometry(0.2, 14, 0, Math.PI), C.opening, { flat: true });
			const frame = mesh(new THREE.TorusGeometry(0.22, 0.04, 4, 14, Math.PI), C.gold, { steps: 3 });
			for (const m of [d, frame]) { m.rotation.y = face; add(parent, m, x, y + 0.02, z); }
			add(parent, S.box(0.4, 0.3, 0.02, C.opening, 0.1, { flat: true }), x, y - 0.13, z).rotation.y = face;
		};
		const drum = (parent, x, z, y, r, tall, roof = true) => {
			add(parent, mesh(new THREE.CylinderGeometry(r, r + 0.05, tall, 22), C.pearl, { steps: 3 }), x, y + tall / 2, z);
			add(parent, mesh(new THREE.TorusGeometry(r + 0.03, 0.05, 4, 28), C.aqua, { steps: 3 }), x, y + tall * 0.62, z).rotation.x = Math.PI / 2;
			for (let i = 0; i < 3; i++) {
				const a = Math.PI / 2 + (i - 1) * 0.8;
				const win = mesh(new THREE.CircleGeometry(0.08, 10), C.glow, { flat: true });
				win.rotation.y = Math.PI / 2 - a;
				add(parent, win, x + Math.cos(a) * (r + 0.01), y + tall * 0.82, z + Math.sin(a) * (r + 0.01));
			}
			if (roof) { const d = new THREE.Group(); d.position.set(x, 0, z); parent.add(d); dome(d, r, r * 0.7, y + tall); }
		};
		const hall = (parent, w, d, tall) => {
			add(parent, S.box(w - 0.3, tall, d - 0.4, C.pearl, 0.18, { steps: 3 }), 0, tall / 2, 0);
			add(parent, S.box(w - 0.24, 0.07, d - 0.34, C.aqua, 0.3, { steps: 3 }), 0, tall * 0.6, 0);
			const n = Math.round((w - 0.4) / 0.24);
			for (let i = 0; i < n; i++) {
				const v = mesh(new THREE.CylinderGeometry((d - 0.4) / 2, (d - 0.4) / 2, 0.24, 16, 1, false, -Math.PI / 2, Math.PI), i % 2 ? C.dome : C.rib, { steps: 3 });
				v.rotation.z = Math.PI / 2;
				v.scale.set(1, 1, 0.8);
				add(parent, v, -(w - 0.4) / 2 + 0.12 + i * 0.24, tall, 0);
			}
			for (const s of [-1, 1]) add(parent, mesh(new THREE.ConeGeometry(0.08, 0.3, 8), C.gold, { steps: 3 }), s * (w / 2 - 0.3), tall + (d - 0.4) * 0.4 + 0.1, 0);
			door(parent, 0, d / 2 - 0.19, 0.25, 0);
		};
		// A market stall : a table of planks, its striped awning on four poles, pots, a crate, fish hanging
		const stall = (parent, x, z, color) => {
			const g = new THREE.Group();
			add(g, S.box(1.0, 0.08, 0.5, C.woodPale, 0.2, { steps: 3, pattern: "planks", scale: 4 }), 0, 0.45, 0);
			for (const [a, b] of [[-0.45, -0.22], [0.45, -0.22], [-0.45, 0.22], [0.45, 0.22]]) add(g, S.box(0.05, a < 0 && b < 0 || a > 0 && b < 0 ? 1.05 : 0.9, 0.05, C.woodDeep, 0.3, { steps: 3 }), a, (b < 0 ? 1.05 : 0.9) / 2, b);
			for (let i = 0; i < 5; i++) {
				const strip = S.box(0.21, 0.04, 0.72, i % 2 ? C.foam : color, 0.3, { steps: 3 });
				strip.rotation.x = 0.28;
				add(g, strip, -0.42 + i * 0.21, 0.98, 0);
			}
			pot(g, -0.25, 0.48, 0);
			crate(g, 0.2, 0.48, -0.05);
			for (let i = 0; i < 3; i++) add(g, S.blob(0.05, 0.12, 0.03, C.aqua), -0.3 + i * 0.3, 0.75, 0.25);
			add(parent, g, x, 0, z);
		};
		// A sign on a post : a disc and its emblem
		const sign = (parent, x, z, disc, emblem, kindOf) => {
			add(parent, S.box(0.07, 1.0, 0.07, C.pearlShade, 0.3, { steps: 3 }), x, 0.5, z);
			add(parent, mesh(new THREE.CylinderGeometry(0.28, 0.28, 0.06, 20), disc, { steps: 3 }), x, 1.12, z + 0.02).rotation.x = Math.PI / 2;
			add(parent, mesh(new THREE.TorusGeometry(0.28, 0.035, 4, 20), C.gold, { steps: 3 }), x, 1.12, z + 0.06);
			if (kindOf === "heal") {
				for (const r of [0, Math.PI / 2]) add(parent, S.box(0.08, 0.3, 0.02, emblem, 0.3, { flat: true }), x, 1.12, z + 0.07).rotation.z = r;
			} else {
				add(parent, S.blob(0.12, 0.12, 0.03, emblem), x, 1.12, z + 0.07);
			}
		};
		// A conch house : a drum under a spiral roof of shell, pink and pearl
		const conch = (parent, x, z, r = 0.8, tall = 0.9) => {
			drum(parent, x, z, 0, r, tall, false);
			for (let i = 0; i < 6; i++) {
				const rr = r * (1.05 - i * 0.16);
				const t = mesh(new THREE.TorusGeometry(rr, 0.16 - i * 0.015, 6, 22), i % 2 ? C.shell : "#f2a8a0", { steps: 3 });
				t.rotation.x = Math.PI / 2;
				t.scale.z = 1.4;
				add(parent, t, x + Math.sin(i) * 0.05, tall + 0.1 + i * 0.17, z + Math.cos(i) * 0.05);
			}
			add(parent, mesh(new THREE.ConeGeometry(0.12, 0.35, 8), C.shell, { steps: 3 }), x, tall + 1.2, z);
			door(parent, x, z + r + 0.02, 0.25, 0);
		};
		// A house of two storeys : the upper one set back on a terrace with a gold railing, an aqua awning over its door
		const storeys = (parent, w, d) => {
			add(parent, S.box(w - 0.3, 1.1, d - 0.4, C.pearl, 0.15, { steps: 3 }), 0, 0.55, 0);
			add(parent, S.box(w - 0.8, 0.9, d - 1.0, C.pearlShade, 0.15, { steps: 3 }), -0.15, 1.55, -0.2);
			add(parent, S.box(w - 0.24, 0.06, d - 0.34, C.aqua, 0.3, { steps: 3 }), 0, 1.12, 0);
			for (let k = 0; k < 7; k++) add(parent, S.box(0.04, 0.22, 0.04, C.gold, 0.3, { steps: 3 }), -(w - 0.4) / 2 + k * (w - 0.4) / 6, 1.25, (d - 0.42) / 2);
			add(parent, S.box(w - 0.36, 0.04, 0.05, C.gold, 0.3, { steps: 3 }), 0, 1.36, (d - 0.42) / 2);
			const awning = S.box(0.8, 0.04, 0.4, C.aquaDeep, 0.3, { steps: 3 });
			awning.rotation.x = 0.35;
			add(parent, awning, 0.3, 0.78, (d - 0.4) / 2 + 0.15);
			door(parent, 0.3, (d - 0.4) / 2 + 0.01, 0.25, 0);
			add(parent, mesh(new THREE.SphereGeometry(0.62, 14, 8, 0, Math.PI * 2, 0, Math.PI / 2), C.dome, { steps: 3 }), -0.15, 2.0, -0.2).scale.set(1, 0.55, 0.8);
			palm(parent, (w - 0.6) / 2 - 0.2, 1.15, (d - 0.6) / 2 - 0.15, 1.0, 0.3);
		};
		// A garden under a pergola : posts, beams, vines, a bench and a small basin
		const pergola = (parent, w, d) => {
			flat(parent, poly([[-w / 2, -d / 2], [w / 2, -d / 2], [w / 2, d / 2], [-w / 2, d / 2]]), mat(C.dune, { pattern: "grass" }), 0.003);
			for (const [a, b] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) add(parent, S.box(0.1, 1.2, 0.1, C.pearl, 0.3, { steps: 3 }), a * (w / 2 - 0.4), 0.6, b * (d / 2 - 0.4));
			for (let k = 0; k < 5; k++) add(parent, S.box(w - 0.6, 0.06, 0.08, C.woodPale, 0.3, { steps: 3 }), 0, 1.22, -(d - 0.8) / 2 + k * (d - 0.8) / 4);
			for (let k = 0; k < 9; k++) add(parent, S.clump(0.22, C.palm[k % 3], crand, 0), -(w - 0.8) / 2 + crand() * (w - 0.8), 1.3, -(d - 0.8) / 2 + crand() * (d - 0.8));
			basin(parent, 0, 0, 0, 0.32);
			add(parent, S.box(0.8, 0.12, 0.25, C.pearlShade, 0.3, { steps: 3 }), 0, 0.25, (d - 1.0) / 2);
		};
		// The healing centre and the shop : the plots nearest to two plazas
		const nearest = (px, pz) => plots.filter(([, , w, d]) => w === 3 && d === 3).sort((a, b) => Math.hypot(a[0] - px, a[1] - pz) - Math.hypot(b[0] - px, b[1] - pz))[0];
		const healAt = nearest(8.5, 12.5), shopAt = nearest(28.5, 8.5);
		// The small hall : a short vault on a low drum of pearl, a porch of two gold-capped columns, a coral band, its finial a fish
		const smallHall = (parent) => {
			const tall = 0.85;
			add(parent, S.box(1.3, tall, 1.2, C.pearl, 0.2, { steps: 3 }), 0, tall / 2, -0.15);
			add(parent, S.box(1.36, 0.06, 1.26, "#ec8a8c", 0.3, { steps: 3 }), 0, tall * 0.62, -0.15);
			for (let i = 0; i < 5; i++) {
				const v = mesh(new THREE.CylinderGeometry(0.6, 0.6, 0.24, 16, 1, false, -Math.PI / 2, Math.PI), i % 2 ? C.dome : C.rib, { steps: 3 });
				v.rotation.z = Math.PI / 2;
				v.scale.set(1, 1, 0.85);
				add(parent, v, -0.48 + i * 0.24, tall, -0.15);
			}
			// its round end at the back : a half dome
			add(parent, mesh(new THREE.SphereGeometry(0.6, 14, 8, 0, Math.PI * 2, 0, Math.PI / 2), C.rib, { steps: 3 }), 0, tall - 0.02, -0.75).scale.set(1, 0.98, 0.5);
			// the porch : a slab, two columns, a lintel
			add(parent, S.box(1.1, 0.08, 0.45, C.pearlShade, 0.2, { steps: 3 }), 0, 0.04, 0.62);
			for (const sx of [-0.42, 0.42]) {
				add(parent, mesh(new THREE.CylinderGeometry(0.07, 0.08, 0.75, 10), C.pearl, { steps: 3 }), sx, 0.42, 0.7);
				add(parent, mesh(new THREE.CylinderGeometry(0.11, 0.08, 0.07, 10), C.gold, { steps: 3 }), sx, 0.82, 0.7);
			}
			add(parent, S.box(1.0, 0.09, 0.2, C.pearl, 0.3, { steps: 3 }), 0, 0.88, 0.66);
			add(parent, S.box(1.04, 0.04, 0.22, C.aqua, 0.3, { steps: 3 }), 0, 0.94, 0.66);
			door(parent, 0, 0.46, 0.25, 0);
			fish(parent, 0.35, tall + 0.62, -0.15, 0.5, C.gold, 0.2);
		};
		// (The pieces of the city, for the structures of the game : scenes/tiles_city.js)
		if (options.kit) return { kit: { C, P, roundHut, rack, firePit, barrel, palm, nets, boat, add, mesh, door, drum, dome, hall, smallHall, conch, storeys, stall, sign, crystal, lantern, fish, basin, palm, finArch, pavilion, pot, crate } };
		for (const [cx, cz, w, d] of plots) {
			const x = Math.floor(cx - w / 2), z = Math.floor(cz - d / 2);
			const y = top(x, z);
			const roll = crand();
			const house = new THREE.Group();
			house.position.set(cx, y, cz);
			g.add(house);
			if (healAt && cx === healAt[0] && cz === healAt[1]) {
				// The healing centre : a great drum under a coral dome, its sign (a white cross on coral)
				drum(house, 0, -0.2, 0, 1.3, 1.3, false);
				const d = new THREE.Group(); d.position.set(0, 0, -0.2); house.add(d);
				const keep = [C.dome, C.rib]; [C.dome, C.rib] = ["#f6b4b0", "#ec8a8c"]; dome(d, 1.3, 1.0, 1.3); [C.dome, C.rib] = keep;
				door(house, 0, 1.12, 0.25, 0);
				sign(house, 1.1, 1.25, "#ec7a80", C.foam, "heal");
				continue;
			}
			if (shopAt && cx === shopAt[0] && cz === shopAt[1]) {
				// The shop : a vaulted hall, its striped awning and stalls, its sign (a gold shell)
				const along = new THREE.Group(); along.position.z = -0.3; house.add(along);
				hall(along, 3, 2.2, 1.2);
				stall(house, -0.7, 1.15, C.stripe);
				sign(house, 1.15, 1.2, C.aquaDeep, C.gold, "shop");
				continue;
			}
			if (roll < 0.08) { pergola(house, w, d); continue; }
			if (roll < 0.14) {
				flat(house, poly([[-w / 2, -d / 2], [w / 2, -d / 2], [w / 2, d / 2], [-w / 2, d / 2]]), mat(C.dune, { pattern: "grass" }), 0.003);
				palm(house, (crand() - 0.5) * 0.6, 0, (crand() - 0.5) * 0.6, 2.0 + crand() * 0.6, 0.4);
				basin(house, w / 2 - 0.6, 0, d / 2 - 0.6, 0.25);
				for (let i = 0; i < 3; i++) duneGrass(house, (crand() - 0.5) * (w - 0.4), 0, (crand() - 0.5) * (d - 0.4), 0.5);
				continue;
			}
			if (w !== d) {
				// A vaulted hall along its long side
				const along = new THREE.Group();
				if (d > w) along.rotation.y = Math.PI / 2;
				house.add(along);
				if (Math.min(w, d) === 2 && crand() < 0.4) {
					// (Two small halls side by side on a half plot)
					for (const sx of [-0.75, 0.75]) { const h = new THREE.Group(); h.position.x = sx; h.scale.setScalar(0.8); along.add(h); smallHall(h); }
				} else hall(along, Math.max(w, d), Math.min(w, d), 1.0 + crand() * 0.4);
				continue;
			}
			if (w === 2) {
				if (roll < 0.4) { drum(house, 0, 0, 0, 0.8, 1.0 + crand() * 0.3); door(house, 0, 0.82, 0.25, 0); } else if (roll < 0.7) smallHall(house); else conch(house, 0, 0, 0.75, 0.85);
				continue;
			}
			if (roll < 0.3) { storeys(house, 3, 3); continue; }
			if (roll < 0.42) { conch(house, -0.3, 0, 1.0, 1.0); drum(house, 0.95, -0.8, 0, 0.42, 1.6); continue; }
			if (roll < 0.58) {
				// A great drum, a smaller one stacked on it (two storeys), its terrace
				drum(house, 0, 0, 0, 1.25, 1.1, false);
				add(house, mesh(new THREE.CylinderGeometry(1.32, 1.3, 0.1, 28), C.pearlShade, { steps: 3 }), 0, 1.15, 0);
				drum(house, -0.25, -0.2, 1.2, 0.75, 0.9);
				lantern(house, 0.8, 1.2, 0.6, 0.4);
				door(house, 0, 1.27, 0.25, 0);
			} else if (roll < 0.78) {
				// A cluster : a drum, a slender tower with its crystal, a low annex
				drum(house, -0.45, 0.2, 0, 0.85, 1.1);
				drum(house, 0.8, -0.6, 0, 0.45, 2.4, false);
				add(house, mesh(new THREE.ConeGeometry(0.5, 0.6, 12), C.rib, { steps: 3 }), 0.8, 2.7, -0.6);
				crystal(house, 0.8, 3.0, -0.6, 0.6);
				door(house, -0.45, 1.07, 0.25, 0);
			} else {
				// A hall under its vault and a round house at its corner
				const along = new THREE.Group();
				along.position.z = -0.4;
				house.add(along);
				hall(along, 3, 2, 1.2);
				drum(house, 0.9, 0.8, 0, 0.55, 1.4);
			}
		}
		// Archways over the streets : a fin arch across some straight streets between buildings
		for (let z = 1; z < SEA - 1; z++) for (let x = 1; x < W - 1; x++) {
			if (kind[z][x] !== "street" || crand() > 0.07) continue;
			const ew = kind[z][x - 1] === "street" && kind[z][x + 1] === "street" && kind[z - 1][x] === "grass" && kind[z + 1][x] === "grass";
			const ns = kind[z - 1][x] === "street" && kind[z + 1][x] === "street" && kind[z][x - 1] === "grass" && kind[z][x + 1] === "grass";
			if (!ew && !ns) continue;
			const p = new THREE.Group();
			p.position.set(x + 0.5, top(x, z), z + 0.5);
			g.add(p);
			finArch(p, 0, 0, 1.0, 1.25, ew ? Math.PI / 2 : 0, false);
		}
		// The plazas : the temple, a fountain, crystals, a fin arch
		for (const [x, z, what] of plazas) {
			const y = top(x, z), px = x + 0.5, pz = z + 0.5;
			const p = new THREE.Group();
			p.position.set(px, y, pz);
			g.add(p);
			if (what !== "temple") {
				for (const [r, c] of [[1.9, C.aqua], [1.6, C.gold], [1.1, C.aquaDeep]]) {
					const t = plain(mesh(new THREE.TorusGeometry(r, 0.06, 3, 40), c, { flat: true }));
					t.rotation.x = -Math.PI / 2;
					add(p, t, 0, 0.06, 0).userData.noShadow = true;
				}
			}
			if (what === "temple") {
				for (const [r, h] of [[2.6, 0.25], [2.2, 0.5]]) add(p, mesh(new THREE.CylinderGeometry(r, r + 0.1, 0.25, 32), C.pearl, { steps: 3 }), 0, h - 0.12, -0.6);
				pavilion(p, 0, -0.6, 0.5, 1.8);
				for (const s of [-1, 1]) {
					finArch(p, s * 3.0, 1.7, 1.2, 1.3, 0, false);
					crystal(p, s * 3.2, 0, -1.2, 1.2);
					drum(p, s * 4.2, -1.3, 0, 0.5, 2.2, false);
					add(p, mesh(new THREE.ConeGeometry(0.55, 0.7, 12), C.rib, { steps: 3 }), s * 4.2, 2.55, -1.3);
				}
				basin(p, 2.2, 0, 1.6, 0.35);
				fish(p, 2.2, 0.4, 1.6, 0.7, C.pearl, 0.3);
			} else if (what === "fountain") {
				basin(p, 0, 0, 0, 0.7);
				fish(p, 0, 0.55, 0, 1.0, C.pearl, 0.4);
			} else if (what === "crystal") {
				crystal(p, 0, 0, 0, 1.4);
				stall(p, -1.2, 1.3, C.stripe);
				stall(p, 1.3, 1.2, C.aquaDeep);
				for (const [a, b] of [[-1.6, -1.6], [1.6, -1.6], [-1.6, 1.6], [1.6, 1.6]]) lantern(p, a, 0, b, 0.6);
			} else {
				finArch(p, 0, 0.2, 1.8, 1.6, 0, false);
			}
		}
		// Palms and grass on the grass left, a boat in the sea, the hero for the scale
		for (let z = 0; z < SEA; z++) for (let x = 0; x < W; x++) {
			if (kind[z][x] !== "grass" || plots.some(([a, b, w, d]) => Math.abs(x + 0.5 - a) < w / 2 && Math.abs(z + 0.5 - b) < d / 2)) continue;
			const r = crand();
			if (r < 0.1) palm(g, x + 0.5, top(x, z), z + 0.5, 1.8 + crand() * 0.8, 0.5);
			else if (r < 0.45) duneGrass(g, x + 0.3 + crand() * 0.4, top(x, z), z + 0.3 + crand() * 0.4, 0.55);
		}
		boat(g, 8, SEA + 1.4, 0.2);
		// The grass study : the land's grass now (yellow-green) and three teals, a patch each (grass, tufts, a palm, flagstones)
		TEALS.forEach(([grass, tufts, shade, deep], i) => {
			[C.dune, C.duneGrass, C.grassShadow, C.duneGrassDeep] = [grass, tufts, shade, deep];
			const patch = new THREE.Group();
			patch.position.set(100 + i * 6, 0, 0);
			root.add(patch);
			flat(patch, poly([[-3, -2.5], [3, -2.5], [3, 2.5], [-3, 2.5]]), mat(grass, { pattern: "grass" }), 0.002);
			palm(patch, -1.6, 0, -1.0, 2.2, 0.5);
			for (let k = 0; k < 9; k++) duneGrass(patch, -2.6 + crand() * 5.2, 0, -2.2 + crand() * 4.4, 0.6);
			for (const [a, b, c] of [[0.5, 0.5, [1, 1, 1, 1]], [1.5, 0.5, [1, 1, 1, 0]], [0.5, 1.5, [1, 0, 1, 1]], [1.5, 1.5, [1, 0, 0, 0]]]) ancientTile(patch, a, b, 1, "ogee", c);
		});
		[C.dune, C.duneGrass, C.grassShadow, C.duneGrassDeep] = pick;
		const h = hero(THREE, S);
		h.pose({ row: 2, column: 1 });
		add(g, h.root, 16.5, top(16, 8), 8.6);
		S.ink(root);
		const views = [
			{ name: "city", size: [W * 48, 25 * 48], oblique: OBLIQUE, target: [W / 2, 11.0], key: false, background: C.deep, ink: 1.4, wash: 0.45, supersample: 2, shadows: 26, shadowCenter: [W / 2, 0, 11] },
			{ name: "city_streets", size: [12 * 48, 8 * 48], oblique: OBLIQUE, target: [Number(options.sx ?? 6.5), Number(options.sz ?? 13)], key: false, background: C.deep, ink: 1.6, wash: 0.5, supersample: 3, shadows: 12, shadowCenter: [6.5, 0, 13] },
			{ name: "city_map", size: [16 * 48, 12 * 48], oblique: OBLIQUE, target: [16.5, 8.0], key: false, background: C.deep, ink: 1.6, wash: 0.5, supersample: 3, shadows: 16, shadowCenter: [16.5, 0, 8] },
			{ name: "grass", size: [24 * 48, 7 * 48], oblique: OBLIQUE, target: [109, -0.6], key: false, background: C.deep, ink: 1.5, wash: 0.45, supersample: 3, shadows: 16, shadowCenter: [109, 0, 0] },
			{ name: "city_diorama", size: [1200, 720], perspective: true, fov: 30, target: [W / 2, 1.0, 10.5], elevation: 36, yaw: 20, distance: 40, background: "#f0dfb8", ink: 1.5, wash: 0.5, supersample: 2, shadows: 26, shadowCenter: [W / 2, 0, 11] },
		];
		// The plan as the generator sees it (for the board) : levels and kinds
		const plan = [];
		for (let z = 0; z < SEA; z++) plan.push(kind[z].map((k, x) => (k === "sea" ? "~" : k === "grass" ? String(level[z][x]) : k[0])).join(""));
		console.log("CITY PLAN\n" + plan.join("\n"));
		return { root, views };
	}

	// ------------------------------------------------------------------ the place (the map, the diorama) : 16 x 12 blocks
	const place = new THREE.Group();
	root.add(place);
	const { L } = sea(place, LAND, DUNES, PALE, SHALLOW, MID, -9.5, -7.5, 9.5, 7.5);
	const land = new THREE.Group();
	land.position.y = 0.12;
	place.add(land);
	// The sanctuary : two tiers of pearl over the sea, the spring between fin gates, a basin, two cascades into the sea
	const sanct = new THREE.Group();
	sanct.position.x = -1.2;
	place.add(sanct);
	tier(sanct, 3.4, 9.8, -8, -3.2, 1.0);
	tier(sanct, 4.6, 9.8, -8, -4.4, 1.9);
	block(sanct, [6.3, 1.86, -7.6], [6.9, 1.9, -4.4], C.shallow, 0.2, { flat: true });
	{
		const upper = new THREE.Group();
		upper.position.y = 0.98;
		sanct.add(upper);
		waterfall(upper, 6.6, -4.25, 0.92, 0.55);
		basin(upper, 6.6, 0, -3.75, 0.42);
		crystal(upper, 4.0, 0, -3.8, 0.9);
		crystal(upper, 9.0, 0, -3.7, 0.8);
		lantern(upper, 5.6, 0, -3.5);
		lantern(upper, 7.6, 0, -3.5);
		fish(upper, 4.9, 0.25, -3.7, 0.9, C.pearl, 0.3);
	}
	waterfall(sanct, 6.6, -3.05, 1.0, 0.45);
	{
		// On the upper tier : palms, crystals, dune grass in the cracks
		const top = new THREE.Group();
		top.position.y = 1.9;
		sanct.add(top);
		finArch(top, 6.6, -6.6, 1.6, 1.3, 0, false);
		finArch(top, 6.6, -5.2, 1.3, 0.95, 0, false);
		palm(top, 8.6, 0, -5.6, 2.2, 0.5);
		palm(top, 5.0, 0, -6.6, 2.0, 0.4);
		crystal(top, 7.9, 0, -4.9, 1.2);
		crystal(top, 5.4, 0, -4.9, 0.8);
		for (let i = 0; i < 8; i++) {
			const x = 4.9 + rand() * 4.6, z = -7.6 + rand() * 2.8;
			if (Math.abs(x - 6.6) > 0.9) duneGrass(top, x, 0, z, 0.5);
		}
	}
	tidePools(sanct, poly(smooth([[3.0, -3.0], [5.4, -2.95], [5.1, -2.4], [4.2, -2.0], [3.0, -2.2]])), [[3.8, -2.6, 0.35, 0.2], [4.7, -2.5, 0.25, 0.15]]);
	for (let i = 0; i < 4; i++) rock(sanct, 0.2 + rand() * 0.1, 7.6 + i * 0.55, 0.06, -2.7 + rand() * 0.3, 0.6, C.pearlShade);
	// The pavilion of the tides on the water, the causeway from the beach, a pier to the boat
	pavilion(place, 3.7, 1.5);
	causeway(place, [[0.2, -1.0], [1.0, -0.1], [1.9, 0.7], [2.6, 1.15]], { y0: 0.16, y1: 0.52, rise: 0.18 });
	causeway(place, [[4.3, 2.55], [4.45, 3.3], [4.5, 3.9]], { y0: 0.52, y1: 0.4, rise: 0.0, lanterns: [0.95], w: 0.5 });
	boat(place, 5.3, 4.2, 0.3);
	// The village on piles : one hut, its walk, its nets (the fishers of the land live beside the sanctuary)
	hut(place, -1.9, 2.1, 0.55, 1.3, 1.0);
	walk(place, [[-1.7, 0.2], [-1.8, 1.3]], 0.5, 0.55);
	nets(place, -3.1, 0.6, 2.0, 0.8);
	pot(place, -1.0, 0.59, 2.55);
	// A fin arch out in the shallows, its crystals ; coral, shells, stepping stones
	finArch(place, -5.0, 3.1, 1.8, 1.6, 0.15);
	crystal(place, -6.3, 0.02, 3.4, 0.7);
	coral(place, -3.6, 3.2);
	coral(place, -7.9, 3.0);
	coral(place, 1.4, 2.9);
	coral(place, 6.2, 2.4);
	for (const [x, z] of [[-4.0, 1.2], [-2.6, 0.3], [-6.6, 1.6], [0.6, -1.9]]) shell(land, x, 0, z);
	for (const [x, z] of [[-4.6, 2.1], [-4.0, 2.6], [-3.3, 2.5]]) {
		add(place, mesh(new THREE.CylinderGeometry(0.24, 0.27, 0.1, 14), C.pearl, { steps: 3 }), x, 0.05, z);
		ring(place, x, z, 0.32, 0.02);
	}
	for (let i = 0; i < 6; i++) rock(place, 0.12 + rand() * 0.12, -8.6 + rand() * 3, 0.04, 2.3 + rand() * 1.4, 0.55);
	// The dunes : palms, a maritime pine, dune grass, a lantern at the head of the causeway
	palm(land, -6.3, 0, -1.6, 2.6);
	palm(land, -4.3, 0, -2.2, 2.8);
	palm(land, -0.2, 0, -4.4, 2.3, 0.9);
	palm(land, -8.4, 0, -0.4, 2.4);
	pine(land, -7.4, 0, -4.9, 2.1);
	pine(land, -4.4, 0, -5.0, 2.0);
	palm(land, 1.6, 0, -4.8, 2.6, 0.5);
	lantern(land, -0.3, 0, -1.3);
	crystal(land, 2.6, 0, -2.6, 0.7);
	// Bare sand in the dunes
	for (let i = 0; i < 9; i++) flat(land, ellipse(-8.5 + rand() * 10, -6.5 + rand() * 5, 0.5 + rand() * 0.9, 0.3 + rand() * 0.4, 0.2, 16), mat(C.sand, { pattern: "dirt", scale: 1.5 }), 0.004);
	// The ancient tiles : a plaza in the dunes, its way down to the causeway, the grass taking it back
	const inland = (x, z, r) => Array.from({ length: 12 }, (_, i) => [x + Math.cos(i * Math.PI / 6) * r, z + Math.sin(i * Math.PI / 6) * r]).every(([px, pz]) => pz < -7.5 || inside(L, px, pz));
	const laid = ancientPlaza(land, -2.5, -4.5, 2.1, (x, z) => inland(x, z, 1.6) && x < 1.6);
	const onTile = (x, z) => laid.some(([tx, tz, wear]) => wear < 0.3 && Math.abs(x - tx) < 0.5 && Math.abs(z - tz) < 0.5);
	for (let i = 0; i < 46; i++) {
		const x = -9.4 + rand() * 13, z = -7.4 + rand() * 9;
		if (!inside(L, x, z) || x > 3.0 || onTile(x, z)) continue;
		duneGrass(land, x, 0, z, 0.6 + rand() * 0.4);
	}
	for (let i = 0; i < 6; i++) rock(land, 0.15 + rand() * 0.12, -9 + rand() * 11, 0.02, -6.5 + rand() * 5, 0.6);
	const h = hero(THREE, S);
	h.pose({ row: 2, column: 1 });
	add(land, h.root, -0.6, 0, -1.7);

	// ------------------------------------------------------------------ the plates, far away
	const plates = new THREE.Group();
	plates.position.set(100, 0, 0);
	root.add(plates);
	const strip = (z1) => [[-9, -4], [9, -4], [9, z1], [-9, z1]];
	const plateAt = (x, z) => { const g = new THREE.Group(); g.position.set(x, 0, z); plates.add(g); return g; };
	{
		// The water : from the beach out to the deep sea (sand, wet sand, pale, shallows, middle, deep), foam, waves
		const g = plateAt(0, 0);
		const band = (z1) => [[-9, -4], [9, -4], [9, z1], [3, z1 + 0.3], [0, z1 - 0.2], [-3, z1 + 0.2], [-9, z1]];
		sea(g, band(-1.6), band(-2.4), band(-0.8), band(0.4), band(1.6), -6, -3, 6, 3);
		const shore = new THREE.Group();
		shore.position.y = 0.12;
		g.add(shore);
		for (let i = 0; i < 10; i++) duneGrass(shore, -5.5 + rand() * 11, 0, -2.6 - rand() * 0.6, 0.7);
	}
	{
		// The sanctuary : the pavilion, its causeway, lanterns, the hut on piles beside it
		const g = plateAt(0, 10);
		sea(g, strip(-2.2), strip(-2.8), strip(-1.6), strip(3), strip(4), -6, -3, 6, 3);
		pavilion(g, 1.8, 0.4);
		causeway(g, [[-1.4, -2.3], [-0.9, -1.0], [0.0, -0.2], [0.6, 0.1]], { y0: 0.16, y1: 0.52, rise: 0.15 });
		hut(g, -3.6, 0.5, 0.55, 1.3, 1.0);
	}
	{
		// The shore : a fin arch, crystals, a fish fountain in its basin, coral, tide pools
		const g = plateAt(0, 20);
		sea(g, strip(-2.2), strip(-2.8), strip(-1.5), strip(3), strip(4), -6, -3, 6, 3);
		finArch(g, -3.4, 0.5, 1.8, 1.6);
		crystal(g, -1.4, 0.0, 0.8, 1.0);
		basin(g, 0.6, 0, -1.0, 0.5);
		fish(g, 0.6, 0.45, -1.0, 1.0, C.pearl, 0.4);
		coral(g, 1.8, 0.6);
		tidePools(g, poly(smooth([[2.6, -0.6], [5.0, -0.6], [4.8, 1.0], [2.8, 1.2]])), [[3.4, 0.2, 0.45, 0.3], [4.3, 0.1, 0.3, 0.22]]);
		const shoreline = new THREE.Group();
		shoreline.position.y = 0.12;
		g.add(shoreline);
		lantern(shoreline, -1.0, 0, -2.6);
		shell(shoreline, 2.4, 0, -2.5);
	}
	{
		// The tiles by their corners : whole, one corner of grass, a side, two opposite corners, three ; the medallion
		const ground = plain(mesh(new THREE.PlaneGeometry(40, 12), C.dune, { pattern: "grass" }));
		ground.rotation.x = -Math.PI / 2;
		ground.userData.noShadow = true;
		add(plates, ground, 0, 0, 45);
		const g = plateAt(0, 45);
		g.scale.setScalar(2);
		const sets = [[1, 1, 1, 1], [1, 1, 1, 0], [1, 1, 0, 0], [1, 0, 1, 0], [1, 0, 0, 0], [1, 1, 1, 1]];
		sets.forEach((c, i) => ancientTile(g, -3.5 + i * 1.4, 0, 1, i === 5 ? "medallion" : (i % 2 ? "lattice" : "ogee"), c));
	}

	S.ink(root);

	const views = [
		{ name: "map", size: [16 * 48, 12 * 48], oblique: OBLIQUE, target: [0.6, -1.4], key: false, background: C.deep, ink: 1.6, wash: 0.5, supersample: 3, shadows: 16, shadowCenter: [0, 0, 0] },
		{ name: "diorama", size: [960, 600], perspective: true, fov: 34, target: [-0.6, 0.4, -0.6], elevation: 34, yaw: 24, distance: 21, background: "#f0dfb8", ink: 1.7, wash: 0.5, supersample: 3, shadows: 16, shadowCenter: [0, 0, 0] },
	];
	const plateView = (name, cx, cz, w, hgt) => views.push({ name, size: [w, hgt], oblique: OBLIQUE, target: [100 + cx, cz], key: false, background: C.deep, ink: 1.5, wash: 0.45, supersample: 3, shadows: 10, shadowCenter: [100 + cx, 0, cz] });
	plateView("plate_water", 0, -0.6, 12 * 48, 6 * 48);
	plateView("plate_sanctuary", 0, 9.4, 12 * 48, 6 * 48);
	plateView("plate_shore", 0, 19.6, 12 * 48, 6 * 48);
	plateView("plate_tiles", 0, 44.9, 19 * 48, 3.4 * 48);
	return { root, views };
}
