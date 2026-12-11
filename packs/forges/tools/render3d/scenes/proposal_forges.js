// A design proposal of a land with its own tileset : les Forges, a mountain folk of stone and fire on the flanks of a
// volcano. The ground is earth more than ash : rust and ochre soils, terraces of basalt in hexagonal columns, scree,
// dry golden grass and hardy shrubs ; lava runs in channels the folk dug (a dark crust over the glow), cools in a basin
// that steams ; their dwellings are carved into the rock (round doors banded with iron, chimneys that smoke), their
// smithies in the open (a hearth, an anvil on a block of basalt, bellows), their roads paved with basalt and lit by
// iron torches. Renders only (no tile yet).
// Views (as scenes/proposal.js) : the map (the camera of the game, 16 x 12 blocks), a diorama (3/4, the same place, the
// volcano behind), plates (the grounds, the lava, the buildings, the rocks and plants).
//   node tools/render3d/render.mjs ../pack/forges/scenes/proposal_forges --option brush=1 --out build/design/forges
import { mergeGeometries } from "three/addons/utils/BufferGeometryUtils.js";
import { tuft } from "/scenes/grass.js";
import { build as hero } from "/scenes/hero.js";

const OBLIQUE = 0.8;

// The palette of the land : rust and ochre earth, violet grey basalt, the orange of the lava, iron and brass
const C = {
	earth: "#b8704a", earthDeep: "#94523a", earthLight: "#cc8e5c", ash: "#6e6268", scree: ["#9a8a86", "#7a6c6c", "#b8a49a"],
	basalt: "#6a6070", basaltLight: "#958a98", basaltDeep: "#4a4252", joint: "#3a3442",
	lava: "#ff7a1e", lavaCore: "#ffd24a", lavaDeep: "#e0461c", crust: "#4a3434", crustLight: "#6a4a42",
	steam: "#f8f2ea", smoke: ["#c8beba", "#a89e9c"],
	iron: "#4e4c56", ironLight: "#7a7884", brass: "#e0a040", wood: "#9a6438", woodDeep: "#6e4426", leather: "#8a4a2e",
	dryGrass: ["#e8c860", "#c89a40"], shrub: ["#d8643a", "#a8422c", "#7a2e24"], pine: ["#5a8a4a", "#3a6a3e"],
	obsidian: "#3a3050", obsidianLight: "#7a6aa8", glow: "#ffb040", window: "#ffc860", door: "#7a4a2c",
};

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const rand = S.random(53);
	const mat = (color, o = {}) => S.toon(color, o);
	const mesh = (geometry, color, o = {}) => new THREE.Mesh(geometry, mat(color, o));
	const add = (parent, m, x = 0, y = 0, z = 0) => { m.position.set(x, y, z); parent.add(m); return m; };
	const plain = (m) => { m.userData.noInk = true; return m; };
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
		const m = new THREE.Mesh(new THREE.PlaneGeometry(w, d), mat(color, { pattern: "dirt" }));
		m.rotation.x = -Math.PI / 2;
		m.userData.noInk = true;
		m.userData.noShadow = true;
		parent.add(m);
		return m;
	};
	// A patch of another soil (the deeper rust, the ochre, the grey of the ash)
	const patch = (parent, cx, cz, rx, rz, color, y = 0.003) => flat(parent, ellipse(cx, cz, rx, rz, 0.18, 40), mat(color, { pattern: "dirt" }), y);
	// Scree : small faceted stones scattered
	const scree = (parent, cx, cz, rx, rz, n) => {
		for (let i = 0; i < n; i++) {
			const a = rand() * Math.PI * 2, r = Math.sqrt(rand());
			const s = S.clump(0.05 + rand() * 0.07, C.scree[Math.floor(rand() * 3)], rand, 0);
			add(parent, s, cx + Math.cos(a) * rx * r, 0.03, cz + Math.sin(a) * rz * r);
		}
	};
	// A crack in the ground, glowing : a thin bright line under a dark lip
	const crack = (parent, points, w = 0.06) => {
		for (let i = 0; i < points.length - 1; i++) {
			const [x0, z0] = points[i], [x1, z1] = points[i + 1];
			const len = Math.hypot(x1 - x0, z1 - z0), a = Math.atan2(z1 - z0, x1 - x0);
			const lip = plain(mesh(new THREE.BoxGeometry(len + w * 2, 0.01, w * 3.2), C.crust, { steps: 3 }));
			lip.rotation.y = -a;
			add(parent, lip, (x0 + x1) / 2, 0.005, (z0 + z1) / 2);
			const glow = plain(mesh(new THREE.BoxGeometry(len + w, 0.02, w * 1.4), C.lava, { flat: true }));
			glow.rotation.y = -a;
			add(parent, glow, (x0 + x1) / 2, 0.012, (z0 + z1) / 2);
			const core = plain(mesh(new THREE.BoxGeometry(len, 0.02, w * 0.5), C.lavaCore, { flat: true }));
			core.rotation.y = -a;
			add(parent, core, (x0 + x1) / 2, 0.016, (z0 + z1) / 2);
		}
	};

	// ------------------------------------------------------------------ basalt
	// A hexagonal column, its top a little lighter
	const column = (parent, x, z, h, r = 0.26, y0 = 0) => {
		const c = add(parent, mesh(new THREE.CylinderGeometry(r, r * 1.02, h, 6), rand() < 0.3 ? C.basaltLight : C.basalt, { steps: 3 }), x, y0 + h / 2, z);
		c.rotation.y = Math.PI / 6;
		const top = plain(add(parent, mesh(new THREE.CylinderGeometry(r * 0.92, r * 0.92, 0.03, 6), C.basaltLight, { steps: 3 }), x, y0 + h + 0.005, z));
		top.rotation.y = Math.PI / 6;
		return c;
	};
	// A terrace whose front is a row of columns of basalt (two rows, staggered, their heights varied), earth on top
	// "gaps" : the spans of x left without columns (a door, a fall), the face of the rock seen there
	const terrace = (parent, x0, z0, x1, z1, h, gaps = []) => {
		plain(block(parent, [x0, 0, z0], [x1 - 0.05, h - 0.05, z1 - 0.2], C.basaltDeep, 0.02));
		const top = add(parent, mesh(new THREE.BoxGeometry(x1 - x0, 0.08, z1 - z0 - 0.1), C.earth, { pattern: "dirt" }), (x0 + x1) / 2, h - 0.04, (z0 + z1) / 2 - 0.05);
		top.userData.noInk = true;
		const r = 0.24, step = r * Math.sqrt(3);
		const open = (x) => gaps.some(([a, b]) => x > a - r && x < b + r);
		for (let x = x0 + r, i = 0; x < x1 - r * 0.5; x += step, i++) {
			const h0 = h + (rand() - 0.6) * 0.16, h1 = h - 0.1 - rand() * 0.35;
			if (!open(x)) column(parent, x, z1 - r * 1.6, h0, r);
			if (!open(x + step / 2)) column(parent, x + step / 2, z1 - r * 0.2, h1, r);
		}
		// In a gap : the face of the rock, earth and stone in layers
		for (const [a, b] of gaps) {
			plain(block(parent, [a, 0, z1 - 0.3], [b, h - 0.02, z1 - 0.22], C.earthDeep, 0.02));
			for (let y = 0.25; y < h - 0.2; y += 0.42) block(parent, [a + 0.02, y, z1 - 0.25], [b - 0.02, y + 0.1, z1 - 0.21], rand() < 0.5 ? C.earth : C.basalt, 0.3);
		}
	};
	// Basalt paving : hexagons, two tones, joints dark between them
	const hexPaving = (parent, x0, z0, x1, z1, r = 0.3, holes = 0.05) => {
		flat(parent, poly([[x0, z0], [x1, z0], [x1, z1], [x0, z1]]), mat(C.joint), 0.005);
		const tones = [[], []];
		const dx = r * Math.sqrt(3), dz = r * 1.5;
		for (let row = 0, z = z0 + r; z < z1 - r * 0.6; z += dz, row++) {
			for (let x = x0 + (row % 2 ? dx : dx / 2); x < x1 - dx * 0.4; x += dx) {
				if (rand() < holes) { if (rand() < 0.5) grassTuft(parent, x, z, 0.4); continue; }
				const g = new THREE.CylinderGeometry(r * 0.9, r * 0.9, 0.06, 6);
				g.translate(x, 0.03, z);
				tones[rand() < 0.35 ? 1 : 0].push(g);
			}
		}
		tones.forEach((list, i) => { if (list.length) parent.add(plain(mesh(mergeGeometries(list), i ? C.basaltLight : C.basalt, { steps: 3 }))); });
	};
	// A boulder of basalt, a few columns broken off
	const outcrop = (parent, x, z, n = 4, h = 0.9) => {
		for (let i = 0; i < n; i++) {
			const a = (i / n) * Math.PI * 2 + rand();
			column(parent, x + Math.cos(a) * 0.22 * (i ? 1 : 0), z + Math.sin(a) * 0.22 * (i ? 1 : 0), h * (0.5 + rand() * 0.6), 0.18 + rand() * 0.05);
		}
	};
	// Obsidian : black glassy shards with a violet sheen
	const obsidian = (parent, x, z, s = 1) => {
		for (let i = 0; i < 3; i++) {
			const sh = mesh(new THREE.ConeGeometry(0.08 * s, (0.3 + rand() * 0.25) * s, 4), i ? C.obsidian : C.obsidianLight, { steps: 3 });
			sh.rotation.set((rand() - 0.5) * 0.7, rand() * 3, (rand() - 0.5) * 0.7);
			add(parent, sh, x + (rand() - 0.5) * 0.2 * s, 0.12 * s, z + (rand() - 0.5) * 0.2 * s);
		}
	};

	// ------------------------------------------------------------------ plants
	const grassTuft = (parent, x, z, s = 1) => {
		const t = tuft(THREE, S, rand, 7);
		t.scale.setScalar(s);
		t.traverse((o) => { if (o.isMesh && !o.userData.hull) o.material = mat(C.dryGrass[rand() < 0.5 ? 0 : 1], { facets: true, side: THREE.DoubleSide }); });
		add(parent, t, x, 0, z);
	};
	// A hardy shrub : a few faceted clumps of rust leaves on twigs
	const shrub = (parent, x, z, s = 1) => {
		const g = new THREE.Group();
		for (let i = 0; i < 3; i++) {
			const c = S.clump((0.16 + rand() * 0.08) * s, C.shrub[Math.floor(rand() * 3)], rand, 1);
			c.position.set((rand() - 0.5) * 0.3 * s, (0.16 + rand() * 0.12) * s, (rand() - 0.5) * 0.25 * s);
			g.add(c);
		}
		add(parent, g, x, 0, z);
	};
	// A mountain pine, bent : a twisted trunk, its foliage in flat layers
	const pine = (parent, x, z, h = 2.4, lean = 0.3, y0 = 0) => {
		const curve = new THREE.CatmullRomCurve3([[0, 0, 0], [lean * 0.4, h * 0.4, 0.05], [lean, h * 0.75, -0.05], [lean * 0.7, h, 0]].map((p) => new THREE.Vector3(...p)));
		const g = new THREE.Group();
		g.add(mesh(new THREE.TubeGeometry(curve, 12, 0.08, 6), C.woodDeep, { steps: 3 }));
		for (let k = 0; k < 3; k++) {
			const p = curve.getPointAt(0.55 + k * 0.2);
			const layer = S.blob(0.75 - k * 0.18, 0.16, 0.6 - k * 0.14, C.pine[k % 2], { facets: true });
			layer.position.set(p.x + (k - 1) * 0.12, p.y, p.z);
			g.add(layer);
		}
		add(parent, g, x, y0, z);
	};

	// ------------------------------------------------------------------ the lava
	// A channel the folk dug, lined with basalt blocks : the glow, its bright core, plates of crust drifting on it
	const channel = (parent, points, w = 0.6, y = 0) => {
		const curve = new THREE.CatmullRomCurve3(points.map(([x, z]) => new THREE.Vector3(x, y, z)));
		const n = Math.max(2, Math.floor(curve.getLength() / 0.28));
		for (let i = 0; i <= n; i++) {
			const p = curve.getPointAt(i / n), t = curve.getTangentAt(i / n);
			const a = Math.atan2(t.z, t.x);
			const seg = plain(mesh(new THREE.BoxGeometry(curve.getLength() / n + 0.06, 0.03, w), C.lava, { flat: true }));
			seg.rotation.y = -a;
			add(parent, seg, p.x, y + 0.012, p.z);
			const core = plain(mesh(new THREE.BoxGeometry(curve.getLength() / n + 0.04, 0.034, w * 0.3), C.lavaCore, { flat: true }));
			core.rotation.y = -a;
			add(parent, core, p.x, y + 0.014, p.z);
			for (const side of [-1, 1]) {
				const st = block(parent, [-0.15, 0, -0.1], [0.15, 0.16, 0.1], rand() < 0.4 ? C.basaltLight : C.basalt, 0.2);
				st.position.set(p.x - Math.sin(a) * side * (w / 2 + 0.1), y + 0.08, p.z + Math.cos(a) * side * (w / 2 + 0.1));
				st.rotation.y = -a;
			}
			if (rand() < 0.55) {
				const c = plain(mesh(new THREE.CylinderGeometry(0.06 + rand() * 0.07, 0.08 + rand() * 0.06, 0.04, 5), rand() < 0.5 ? C.crust : C.crustLight, { steps: 3 }));
				add(parent, c, p.x + (rand() - 0.5) * w * 0.5, y + 0.03, p.z + (rand() - 0.5) * w * 0.5);
			}
		}
		return curve;
	};
	// A fall of lava off a terrace : a glowing sheet, bright streaks
	const lavafall = (parent, x, z, y, w = 0.6) => {
		const sheet = add(parent, S.box(w, y, 0.1, C.lava, 0.2, { flat: true }), x, y / 2, z);
		sheet.userData.noShadow = true;
		for (let i = 0; i < 5; i++) {
			const sx = x - w / 2 + 0.08 + rand() * (w - 0.16), len = y * (0.4 + rand() * 0.5);
			plain(add(parent, S.box(0.04, len, 0.02, C.lavaCore, 0.4, { flat: true }), sx, y - len / 2 - rand() * 0.1, z + 0.06));
		}
	};
	// The cooling basin : a pool of lava rimmed with basalt, crust closing over it at the edges, steam rising
	const basin = (parent, cx, cz, rx, rz) => {
		flat(parent, ellipse(cx, cz, rx + 0.12, rz + 0.12, 0.06), mat(C.crust), 0.006);
		flat(parent, ellipse(cx, cz, rx, rz, 0.06), mat(C.lava, { flat: true }), 0.01);
		flat(parent, ellipse(cx - 0.05, cz - 0.04, rx * 0.5, rz * 0.4, 0.1), mat(C.lavaCore, { flat: true }), 0.012);
		for (let i = 0; i < 6; i++) {
			const a = rand() * Math.PI * 2, r = 0.55 + rand() * 0.35;
			const c = plain(mesh(new THREE.CylinderGeometry(0.1 + rand() * 0.1, 0.13 + rand() * 0.08, 0.04, 6), rand() < 0.5 ? C.crust : C.crustLight, { steps: 3 }));
			add(parent, c, cx + Math.cos(a) * rx * r, 0.03, cz + Math.sin(a) * rz * r);
		}
		const n = 16;
		for (let i = 0; i < n; i++) {
			const a = (i / n) * Math.PI * 2;
			const st = S.clump(0.14 + rand() * 0.06, rand() < 0.4 ? C.basaltLight : C.basalt, rand, 0);
			add(parent, st, cx + Math.cos(a) * (rx + 0.2), 0.08, cz + Math.sin(a) * (rz + 0.2));
		}
		steam(parent, cx + 0.2, 0.2, cz - 0.1, 3);
	};
	// Steam or smoke : a column of soft puffs, wider as they rise
	const steam = (parent, x, y, z, n = 3, color = C.steam, drift = 0.15) => {
		for (let i = 0; i < n; i++) {
			const r = 0.16 + i * 0.07;
			const p = plain(S.blob(r, r * 0.8, r, Array.isArray(color) ? color[i % color.length] : color, { flat: true }));
			p.userData.noShadow = true;
			add(parent, p, x + drift * i + (rand() - 0.5) * 0.08, y + i * 0.32, z - drift * i * 0.4);
		}
	};
	// A vent in the ground : a cone of crust, its mouth glowing, a little steam
	const vent = (parent, x, z, s = 1) => {
		add(parent, mesh(new THREE.CylinderGeometry(0.14 * s, 0.34 * s, 0.22 * s, 8), C.crustLight, { steps: 3 }), x, 0.11 * s, z);
		plain(add(parent, mesh(new THREE.CylinderGeometry(0.1 * s, 0.1 * s, 0.02, 8), C.lavaCore, { flat: true }), x, 0.225 * s, z));
		steam(parent, x, 0.45 * s, z, 2);
	};

	// ------------------------------------------------------------------ the buildings
	// A torch of the roads : a post of iron, a cage at its top, the flame in it
	const torch = (parent, x, z) => {
		const g = new THREE.Group();
		g.add(add(new THREE.Group(), mesh(new THREE.CylinderGeometry(0.07, 0.09, 0.08, 6), C.basalt, { steps: 3 }), 0, 0.04, 0));
		add(g, mesh(new THREE.CylinderGeometry(0.035, 0.045, 1.15, 6), C.iron, { steps: 3 }), 0, 0.62, 0);
		add(g, mesh(new THREE.CylinderGeometry(0.13, 0.06, 0.12, 6), C.iron, { steps: 3 }), 0, 1.22, 0);
		for (let i = 0; i < 4; i++) {
			const a = (i / 4) * Math.PI * 2 + Math.PI / 4;
			add(g, mesh(new THREE.CylinderGeometry(0.012, 0.012, 0.22, 4), C.ironLight, { steps: 3 }), Math.cos(a) * 0.12, 1.36, Math.sin(a) * 0.12);
		}
		const flame = plain(mesh(new THREE.ConeGeometry(0.1, 0.32, 7), C.lava, { flat: true }));
		add(g, flame, 0, 1.42, 0);
		plain(add(g, mesh(new THREE.ConeGeometry(0.055, 0.2, 7), C.lavaCore, { flat: true }), 0, 1.38, 0.03));
		add(parent, g, x, 0, z);
		return g;
	};
	// A dwelling carved into the face of a terrace : a stone frame around a round door banded with iron, a lit window,
	// a chimney of stacked stones on the terrace that smokes
	const dwelling = (parent, x, zFace, h, chimneyBack = 0.9) => {
		const g = new THREE.Group();
		// The frame : a ring of cut blocks around the door
		const n = 9;
		for (let i = 0; i < n; i++) {
			const a = Math.PI * (i / (n - 1));
			const st = S.box(0.3, 0.22, 0.2, i % 2 ? C.earthLight : C.basaltLight, 0.15, { steps: 3 });
			st.position.set(Math.cos(a) * 0.62, 0.55 + Math.sin(a) * 0.62, 0);
			st.rotation.z = a - Math.PI / 2;
			g.add(st);
		}
		block(g, [-0.78, 0, -0.1], [-0.48, 0.6, 0.1], C.basaltLight, 0.12);
		block(g, [0.48, 0, -0.1], [0.78, 0.6, 0.1], C.basaltLight, 0.12);
		// The door : planks, two bands of iron, a ring
		const door = new THREE.Shape();
		door.moveTo(-0.48, 0);
		door.lineTo(-0.48, 0.55);
		door.absarc(0, 0.55, 0.48, Math.PI, 0, true);
		door.lineTo(0.48, 0);
		door.lineTo(-0.48, 0);
		const d = add(g, mesh(new THREE.ExtrudeGeometry(door, { depth: 0.05, bevelEnabled: false }), C.door, { pattern: "planks", scale: 0.5 }), 0, 0, -0.03);
		d.userData.noShadow = true;
		for (const y of [0.25, 0.7]) block(g, [-0.46, y - 0.035, -0.01], [0.46, y + 0.035, 0.0], C.iron, 0.3);
		add(g, mesh(new THREE.TorusGeometry(0.06, 0.015, 5, 12), C.brass, { steps: 3 }), 0.2, 0.48, 0.01);
		// A round window beside it, lit
		add(g, mesh(new THREE.TorusGeometry(0.17, 0.05, 6, 14), C.basaltLight, { steps: 3 }), 1.25, 0.75, 0.0);
		plain(add(g, mesh(new THREE.CircleGeometry(0.15, 14), C.window, { flat: true }), 1.25, 0.75, -0.01));
		block(g, [1.11, 0.73, -0.005], [1.39, 0.77, 0.01], C.iron, 0.3);
		// The chimney on the terrace, smoking
		for (let k = 0; k < 4; k++) block(g, [0.6 - 0.2 + k * 0.01, h + k * 0.2, -chimneyBack - 0.2], [0.6 + 0.2 - k * 0.01, h + (k + 1) * 0.2 - 0.02, -chimneyBack + 0.2], k % 2 ? C.basalt : C.earthDeep, 0.15);
		steam(g, 0.6, h + 1.0, -chimneyBack, 4, C.smoke, 0.2);
		// A lantern of iron beside the door
		block(g, [-1.0, 0.85, 0.02], [-0.88, 0.9, 0.2], C.iron, 0.3);
		plain(add(g, mesh(new THREE.ConeGeometry(0.06, 0.18, 6), C.lava, { flat: true }), -0.94, 0.98, 0.16));
		add(parent, g, x, 0, zFace + 0.02);
		return g;
	};
	// The smithy in the open : a hearth of stone glowing, a hood of iron over it, an anvil on a block of basalt, the
	// bellows, a barrel of water, a rack of tools, a basket of ore
	const smithy = (parent, x, z) => {
		const g = new THREE.Group();
		// The hearth
		block(g, [-0.7, 0, -0.5], [0.7, 0.6, 0.5], C.basalt, 0.1);
		block(g, [-0.72, 0.56, -0.52], [0.72, 0.66, 0.52], C.basaltLight, 0.15);
		plain(add(g, mesh(new THREE.BoxGeometry(0.9, 0.04, 0.6), C.lava, { flat: true }), 0, 0.68, 0));
		plain(add(g, mesh(new THREE.BoxGeometry(0.5, 0.05, 0.3), C.lavaCore, { flat: true }), 0, 0.69, 0));
		for (let i = 0; i < 6; i++) add(g, S.clump(0.07, C.crust, rand, 0), (rand() - 0.5) * 0.8, 0.72, (rand() - 0.5) * 0.5);
		// Its hood on four posts, a pipe up
		for (const [px, pz] of [[-0.66, -0.46], [0.66, -0.46], [-0.66, 0.46], [0.66, 0.46]]) add(g, mesh(new THREE.CylinderGeometry(0.035, 0.035, 0.9, 6), C.iron, { steps: 3 }), px, 1.1, pz);
		add(g, mesh(new THREE.CylinderGeometry(0.25, 0.85, 0.45, 4), C.ironLight, { steps: 3 }), 0, 1.75, 0).rotation.y = Math.PI / 4;
		add(g, mesh(new THREE.CylinderGeometry(0.14, 0.14, 0.9, 8), C.iron, { steps: 3 }), 0, 2.35, 0);
		steam(g, 0, 3.0, 0, 3, C.smoke, 0.2);
		// The bellows beside it
		const bel = S.blob(0.32, 0.12, 0.22, C.leather, { facets: true });
		bel.position.set(-1.05, 0.5, 0.1);
		g.add(bel);
		block(g, [-1.4, 0.36, -0.06], [-0.75, 0.42, 0.26], C.wood, 0.2);
		block(g, [-1.4, 0.58, -0.06], [-0.75, 0.64, 0.26], C.wood, 0.2);
		add(g, mesh(new THREE.CylinderGeometry(0.03, 0.03, 0.35, 6), C.iron, { steps: 3 }), -0.66, 0.5, 0.1).rotation.z = Math.PI / 2;
		block(g, [-1.15, 0, 0.0], [-0.95, 0.36, 0.2], C.woodDeep, 0.2);
		// The anvil on its block
		const ax = 1.2, az = 0.7;
		column(g, ax, az, 0.42, 0.2);
		block(g, [ax - 0.12, 0.42, az - 0.08], [ax + 0.12, 0.52, az + 0.08], C.iron, 0.2);
		block(g, [ax - 0.26, 0.52, az - 0.12], [ax + 0.2, 0.64, az + 0.12], C.ironLight, 0.2);
		const horn = mesh(new THREE.ConeGeometry(0.1, 0.3, 8), C.ironLight, { steps: 3 });
		horn.rotation.z = Math.PI / 2;
		add(g, horn, ax + 0.33, 0.59, az);
		// A hammer laid on it, a glowing bar
		block(g, [ax - 0.2, 0.65, az - 0.02], [ax + 0.08, 0.69, az + 0.02], C.wood, 0.3);
		block(g, [ax - 0.24, 0.64, az - 0.05], [ax - 0.15, 0.74, az + 0.05], C.iron, 0.2);
		plain(block(g, [ax - 0.05, 0.645, az + 0.05], [ax + 0.25, 0.675, az + 0.08], C.lava, 0.3, { flat: true }));
		// The barrel of water, the rack of tools, the basket of ore
		add(g, mesh(new THREE.CylinderGeometry(0.24, 0.22, 0.5, 12), C.wood, { pattern: "planks", scale: 0.4 }), 1.4, 0.25, -0.35);
		for (const y of [0.1, 0.4]) add(g, mesh(new THREE.TorusGeometry(0.235, 0.015, 4, 16), C.iron, { steps: 3 }), 1.4, y, -0.35).rotation.x = Math.PI / 2;
		plain(add(g, mesh(new THREE.CircleGeometry(0.2, 14), "#4a6ab0", { flat: true }), 1.4, 0.48, -0.35)).rotation.x = -Math.PI / 2;
		block(g, [-0.6, 0, -0.95], [-0.52, 1.2, -0.87], C.wood, 0.3);
		block(g, [0.52, 0, -0.95], [0.6, 1.2, -0.87], C.wood, 0.3);
		block(g, [-0.6, 1.0, -0.95], [0.6, 1.08, -0.87], C.wood, 0.3);
		for (let i = 0; i < 4; i++) {
			const tx = -0.4 + i * 0.27;
			block(g, [tx - 0.02, 0.55, -0.92], [tx + 0.02, 1.0, -0.89], C.woodDeep, 0.3);
			block(g, [tx - 0.06, 0.48, -0.93], [tx + 0.06, 0.58, -0.88], C.iron, 0.2);
		}
		add(g, mesh(new THREE.CylinderGeometry(0.28, 0.22, 0.3, 10), C.wood, { steps: 3 }), -1.1, 0.15, 0.85);
		for (let i = 0; i < 6; i++) add(g, S.clump(0.08, rand() < 0.5 ? C.obsidian : C.brass, rand, 0), -1.1 + (rand() - 0.5) * 0.3, 0.32, 0.85 + (rand() - 0.5) * 0.3);
		add(parent, g, x, 0, z);
		return g;
	};
	// Stairs cut in the basalt
	const stairs = (parent, x0, x1, zTop, h, n) => {
		for (let k = 0; k < n; k++) block(parent, [x0, 0, zTop + k * 0.24], [x1, h * (n - k) / n, zTop + (k + 1) * 0.24], k % 2 ? C.basaltLight : C.basalt, 0.1);
	};
	// A bridge of basalt slabs over a channel
	const bridge = (parent, x, z, len = 1.2, w = 0.9) => {
		block(parent, [x - w / 2, 0.14, z - len / 2], [x + w / 2, 0.26, z + len / 2], C.basaltLight, 0.12);
		for (const side of [-1, 1]) block(parent, [x + side * w / 2 - 0.06, 0.26, z - len / 2], [x + side * w / 2 + 0.06, 0.42, z + len / 2], C.basalt, 0.2);
	};

	// (the structures of the game, scenes/structures.js : the kit alone, the ground of the world under them)
	if (options.kit) return { kit: { C, rand, add, mesh, block, plain, flat, poly, ellipse, patch, scree, crack, column, terrace, hexPaving, outcrop, obsidian, grassTuft, shrub, pine, channel, lavafall, basin, steam, vent, torch, dwelling, smithy, stairs, bridge } };

	// ------------------------------------------------------------------ the place (the map, the diorama) : 16 x 12 blocks
	const place = new THREE.Group();
	root.add(place);
	ground(place, 120, 120, C.earth);
	patch(place, 3.0, 2.5, 3.6, 2.2, C.earthDeep);
	patch(place, -4.6, 4.5, 2.4, 1.4, C.earthLight);
	patch(place, 6.0, -4.6, 2.2, 1.2, C.ash);
	patch(place, 6.6, 4.4, 2.0, 1.6, C.ash);
	patch(place, -7.2, -1.0, 1.6, 2.4, C.ash);
	patch(place, -1.5, -1.0, 1.8, 1.0, C.earthDeep);
	// The terrace at the back, its columns, the dwelling carved in its face, stairs up
	terrace(place, -9, -9, 9, -3.1, 1.5, [[-0.1, 2.75], [-6.65, -5.95]]);
	dwelling(place, 1.2, -3.3, 1.5);
	stairs(place, 4.3, 5.2, -3.1 + 0.02, 1.5, 6);
	// Up on the terrace : a pine, shrubs, a torch
	{
		const up = new THREE.Group();
		up.position.y = 1.5;
		place.add(up);
		pine(up, -1.8, -4.4, 2.2, -0.3);
		pine(up, 6.8, -4.9, 2.4, 0.35);
		shrub(up, 3.4, -3.8, 0.9);
		shrub(up, -6.0, -4.0, 1.0);
		grassTuft(up, 0.0, -3.7, 0.8);
		grassTuft(up, -3.2, -3.7, 0.7);
		torch(up, 4.0, -3.7);
		obsidian(up, 8.0, -4.0, 0.8);
	}
	// The lava : out of a crack in the terrace, falling, the channel down to the basin, a bridge where the road crosses
	lavafall(place, -6.3, -3.18, 1.5, 0.55);
	channel(place, [[-6.3, -2.6], [-6.0, -0.8], [-5.0, 0.8], [-5.2, 2.6]], 0.55);
	basin(place, -5.0, 3.9, 1.3, 0.85);
	bridge(place, -5.6, -0.1, 1.0, 1.0);
	// The road of basalt hexagons : from the bridge, past the door, down to the front
	hexPaving(place, -5.0, -0.6, 3.4, 0.5, 0.28);
	hexPaving(place, -0.4, -3.0, 2.8, -0.6, 0.28);
	hexPaving(place, -0.6, 0.5, 0.9, 6.5, 0.28);
	torch(place, -0.9, 1.0);
	torch(place, 1.2, 3.6);
	torch(place, -4.2, -0.9);
	// The smithy on the right, scree and outcrops around it
	smithy(place, 5.0, 1.2);
	scree(place, 7.2, 3.8, 1.2, 0.8, 18);
	outcrop(place, 7.6, -1.6, 5, 1.1);
	outcrop(place, 3.4, 5.4, 3, 0.7);
	outcrop(place, -7.7, 1.2, 4, 0.9);
	// Glowing cracks, a vent, obsidian
	crack(place, [[2.2, 2.0], [2.7, 2.4], [2.6, 3.0], [3.1, 3.5]]);
	crack(place, [[-2.6, 4.8], [-2.2, 5.2], [-2.4, 5.8]], 0.05);
	vent(place, -2.6, 3.2);
	obsidian(place, -7.2, -1.6);
	obsidian(place, 7.9, 5.4, 0.9);
	// Dry grass and shrubs, away from the stones and the lava
	const free = (x, z) => !(x > -7.0 && x < -3.4 && z > -3.1 && z < 5.2) && !(x > -5.2 && x < 3.6 && z > -0.8 && z < 0.7)
		&& !(x > -0.8 && x < 3.0 && z > -3.2 && z < 6.6) && !(x > 3.4 && x < 7.0 && z > -0.2 && z < 2.6) && !(x > 4.1 && x < 5.4 && z < -1.2)
		&& !(x > 6.6 && z > 2.8 && z < 4.8) && !(x > 6.8 && x < 8.4 && z > -2.4 && z < -0.8) && !(x > -2.9 && x < -2.2 && z > 2.8 && z < 3.6);
	for (let i = 0; i < 90; i++) {
		const x = -8.5 + rand() * 17, z = -2.8 + rand() * 9.5;
		if (!free(x, z)) continue;
		const k = rand();
		if (k < 0.62) grassTuft(place, x, z, 0.7 + rand() * 0.5);
		else if (k < 0.82) shrub(place, x, z, 0.7 + rand() * 0.4);
		else add(place, S.clump(0.07 + rand() * 0.06, C.scree[Math.floor(rand() * 3)], rand, 0), x, 0.03, z);
	}
	pine(place, -7.9, 5.6, 2.4, 0.3);
	pine(place, 7.6, 1.0, 2.0, -0.25);
	const h = hero(THREE, S);
	h.pose({ row: 2, column: 1 });
	add(place, h.root, 0.15, 0.06, 4.6);

	// ------------------------------------------------------------------ the volcano
	// After the stepped volcanoes of the references (and the Forges' own terraces) : a broad foot of earth and pines, shelves
	// that step up between cliffs of basalt, gullies down its flanks, a crater broken on one side where the lava spills ;
	// the flow falls from shelf to shelf into pools, a second flow half cooled (its crust in plates), fumaroles, glowing
	// cracks, boulders and columns on the shelves, a forge carved in the first cliff, torches up its path, the plume lit
	// from below. Its own scale : 9 units high, 15 wide at its foot
	const volcano = (parent) => {
		const g = new THREE.Group();
		parent.add(g);
		const vr = S.random(97);
		// The profile : [height, radius] ; a long gentle stretch is a shelf, a steep one a cliff
		const P = [[0, 15], [0.6, 13.6], [1.7, 12.4], [1.8, 10.8], [3.4, 9.6], [3.5, 8.2], [5.0, 7.0], [5.1, 5.8], [6.6, 4.9], [6.7, 4.1], [8.4, 3.3], [9.0, 3.1]];
		const profile = (y) => {
			for (let k = 1; k < P.length; k++) if (y <= P[k][0]) {
				const [y0, r0] = P[k - 1], [y1, r1] = P[k];
				return r0 + (r1 - r0) * (y - y0) / (y1 - y0);
			}
			return P[P.length - 1][1];
		};
		const GULLIES = [0.4, 1.35, 2.3, 3.6, 4.4, 5.5];
		const SPILL = Math.PI / 2 + 0.35;
		const jag = (a, y) => 1 + 0.07 * Math.sin(3 * a + 1.3) + 0.05 * Math.sin(7 * a + y * 0.9) + 0.035 * Math.sin(13 * a + 2.1 * y) + 0.01 * Math.sin(29 * a + y * 3)
			- GULLIES.reduce((d, ga) => d + (y > 0.8 ? 0.09 * Math.exp(-((((a - ga + Math.PI * 3) % (Math.PI * 2) - Math.PI) / 0.09) ** 2)) : 0), 0);
		const R = (a, y) => profile(y) * jag(a, y);
		const at = (a, y, out = 0) => { const r = R(a, y) + out; return new THREE.Vector3(Math.cos(a) * r, y, Math.sin(a) * r); };
		// A band of the flank between two heights, its colour
		const N = 96;
		const band = (y0, y1, color, rows = 6) => {
			const pos = [], idx = [];
			for (let i = 0; i <= rows; i++) {
				const y = y0 + (y1 - y0) * i / rows;
				for (let k = 0; k <= N; k++) { const v = at((k / N) * Math.PI * 2, y); pos.push(v.x, v.y, v.z); }
			}
			for (let i = 0; i < rows; i++) for (let k = 0; k < N; k++) {
				const a = i * (N + 1) + k, b = a + N + 1;
				idx.push(a, b, a + 1, b, b + 1, a + 1);
			}
			const geo = new THREE.BufferGeometry();
			geo.setAttribute("position", new THREE.Float32BufferAttribute(pos, 3));
			geo.setIndex(idx);
			geo.computeVertexNormals();
			add(g, mesh(geo, color, { facets: true, side: THREE.DoubleSide }));
		};
		band(0, 0.6, C.earth, 2);
		band(0.6, 1.7, C.earthDeep, 4);
		band(1.7, 1.8, C.earth, 1);
		band(1.8, 3.4, C.basalt, 6);
		band(3.4, 3.5, C.earthDeep, 1);
		band(3.5, 5.0, C.earthDeep, 6);
		band(5.0, 5.1, C.basaltLight, 1);
		band(5.1, 6.6, C.basalt, 6);
		band(6.6, 6.7, C.ash, 1);
		band(6.7, 9.0, C.basaltDeep, 8);
		// Ledges of colour along the shelves (soil on the shelves, read from far)
		for (const [y, color] of [[1.75, C.earthLight], [3.45, C.earth], [5.05, C.ash], [6.65, C.crustLight]]) {
			const pts = Array.from({ length: 64 }, (_, k) => { const a = (k / 64) * Math.PI * 2; return [Math.cos(a) * (R(a, y) - 0.05), Math.sin(a) * (R(a, y) - 0.05)]; });
			const outer = Array.from({ length: 64 }, (_, k) => { const a = (k / 64) * Math.PI * 2; return [Math.cos(a) * R(a, y - 0.12), Math.sin(a) * R(a, y - 0.12)]; });
			const shape = poly(outer);
			shape.holes.push(new THREE.Path(pts.reverse().map(([x, z]) => new THREE.Vector2(x, z))));
			flat(g, shape, mat(color, { pattern: "dirt", scale: 2 }), y + 0.02);
		}
		// The crater : its inner wall down to the lava, the lava, its crust, the rim of jagged rocks broken where it spills
		{
			const pos = [], idx = [], rows = 3;
			for (let i = 0; i <= rows; i++) {
				const t = i / rows, y = 9.0 - t * 0.9;
				for (let k = 0; k <= N; k++) { const a = (k / N) * Math.PI * 2, r = R(a, 9.0) * (1 - t * 0.28); pos.push(Math.cos(a) * r, y, Math.sin(a) * r); }
			}
			for (let i = 0; i < rows; i++) for (let k = 0; k < N; k++) { const a = i * (N + 1) + k, b = a + N + 1; idx.push(a, a + 1, b, b, a + 1, b + 1); }
			const geo = new THREE.BufferGeometry();
			geo.setAttribute("position", new THREE.Float32BufferAttribute(pos, 3));
			geo.setIndex(idx);
			geo.computeVertexNormals();
			add(g, mesh(geo, C.crust, { facets: true, side: THREE.DoubleSide }));
			flat(g, ellipse(0, 0, 2.4, 2.3, 0.06), mat(C.lava, { flat: true }), 8.2);
			flat(g, ellipse(0.3, 0.4, 1.3, 1.1, 0.12), mat(C.lavaCore, { flat: true }), 8.22);
			for (let k = 0; k < 9; k++) {
				const a = vr() * Math.PI * 2, r = 0.6 + vr() * 1.5;
				add(g, plain(mesh(new THREE.CylinderGeometry(0.2 + vr() * 0.25, 0.25 + vr() * 0.2, 0.06, 6), vr() < 0.5 ? C.crust : C.crustLight, { steps: 3 })), Math.cos(a) * r, 8.25, Math.sin(a) * r);
			}
			for (let k = 0; k < 40; k++) {
				const a = (k / 40) * Math.PI * 2;
				const d = Math.abs(((a - SPILL + Math.PI * 3) % (Math.PI * 2)) - Math.PI);
				if (d < 0.22) continue;
				const v = at(a, 9.0, -0.15);
				const rock = S.clump(0.32 + vr() * 0.3, vr() < 0.5 ? C.basaltDeep : C.basalt, vr, 0);
				rock.scale.y = 1.2 + vr() * 0.9;
				add(g, rock, v.x, 9.0 + vr() * 0.15, v.z);
			}
		}
		// A flow down the flank from the angle a, wandering, its glow, its core, (cooled : crust plates over it in places)
		const flow = (a0, yTop, yEnd, width, cooled = 0, wander = 0.12) => {
			const pts = [], cores = [];
			for (let y = yTop, k = 0; y >= yEnd - 0.001; y -= 0.25, k++) {
				const a = a0 + wander * Math.sin(k * 0.7 + a0);
				pts.push(at(a, y, 0.02));
				cores.push(at(a + 0.004 * Math.sin(k * 1.9), y, 0.02 + width * 0.75));
			}
			const curve = new THREE.CatmullRomCurve3(pts);
			// Its banks : a dark crust either side, the glow, then the bright core on top
			const banks = mesh(new THREE.TubeGeometry(curve, pts.length * 4, width * 1.12, 6), C.crust, { steps: 3 });
			banks.scale.set(1, 1, 1);
			g.add(banks);
			const glow = plain(mesh(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts.map((q) => q.clone().multiplyScalar(1 + width * 0.7 / Math.hypot(q.x, q.z)).setY(q.y))), pts.length * 4, width, 6), C.lava, { flat: true }));
			g.add(glow);
			if (!cooled) g.add(plain(mesh(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(cores), cores.length * 4, width * 0.38, 6), C.lavaCore, { flat: true })));
			const n = Math.floor(curve.getLength() / 0.3);
			for (let i = 0; i < n; i++) {
				if (vr() > (cooled ? 0.85 : 0.12)) continue;
				const q = curve.getPointAt(i / n);
				const plate = S.clump(width * (cooled ? 1.15 : 0.6), vr() < 0.5 ? C.crust : C.crustLight, vr, 0);
				plate.scale.y = 0.4;
				add(g, plate, q.x * 1.01, q.y, q.z * 1.01);
			}
			return curve;
		};
		// A pool of lava on a shelf, a crust around it
		const shelfPool = (a, y, rr) => {
			const v = at(a, y, -rr * 1.3);
			flat(g, ellipse(v.x, v.z, rr * 1.25, rr * 0.9, 0.12), mat(C.crust), y + 0.04);
			flat(g, ellipse(v.x, v.z, rr, rr * 0.7, 0.12), mat(C.lava, { flat: true }), y + 0.05);
			flat(g, ellipse(v.x + 0.1, v.z, rr * 0.45, rr * 0.3, 0.12), mat(C.lavaCore, { flat: true }), y + 0.06);
			steam(g, v.x, y + 0.5, v.z, 3, C.steam, 0.3);
		};
		// The main flow : out of the broken rim, falling shelf to shelf, pools on two shelves, a delta at the foot
		flow(SPILL, 9.0, 6.7, 0.32, 0, 0.06);
		shelfPool(SPILL + 0.05, 6.65, 0.7);
		flow(SPILL + 0.08, 6.65, 5.05, 0.28, 0, 0.05);
		shelfPool(SPILL + 0.12, 5.05, 0.9);
		flow(SPILL + 0.02, 5.0, 0.0, 0.3, 0, 0.1);
		flow(SPILL + 0.2, 5.0, 1.75, 0.18, 0, 0.06);
		{
			const v = at(SPILL + 0.04, 0.05, 0.8);
			flat(g, ellipse(v.x, v.z, 2.0, 1.1, 0.2), mat(C.crust), 0.01);
			flat(g, ellipse(v.x, v.z - 0.2, 1.5, 0.75, 0.22), mat(C.lava, { flat: true }), 0.02);
			flat(g, ellipse(v.x + 0.2, v.z - 0.2, 0.7, 0.3, 0.2), mat(C.lavaCore, { flat: true }), 0.03);
			for (let k = 0; k < 8; k++) add(g, plain(mesh(new THREE.CylinderGeometry(0.18 + vr() * 0.2, 0.22, 0.05, 6), C.crustLight, { steps: 3 })), v.x + (vr() - 0.5) * 2.6, 0.05, v.z + (vr() - 0.5) * 1.2);
		}
		// The old flow, half cooled, on the other side ; a thin one high up
		flow(SPILL - 1.3, 8.6, 1.75, 0.3, 1, 0.14);
		flow(SPILL + 1.1, 6.65, 3.45, 0.14, 0, 0.08);
		// Glowing cracks on the cliffs
		for (let k = 0; k < 26; k++) {
			const a = vr() * Math.PI * 2, y = [2.6, 4.2, 5.8, 7.6][k % 4] + (vr() - 0.5) * 0.6;
			const v = at(a, y, 0.02), len = 0.25 + vr() * 0.4;
			const c = plain(mesh(new THREE.BoxGeometry(0.05, len, 0.05), k % 3 ? C.lava : C.lavaCore, { flat: true }));
			c.position.copy(v);
			c.lookAt(0, y, 0);
			c.rotateZ((vr() - 0.5) * 1.2);
			g.add(c);
		}
		// On the shelves : boulders, clusters of columns, fumaroles ; pines and dry grass low down
		const shelves = [[0.3, 1.0], [1.75, 0.9], [3.45, 0.7], [5.05, 0.55], [6.65, 0.4]];
		shelves.forEach(([y, s], si) => {
			const count = [70, 50, 34, 22, 12][si];
			for (let k = 0; k < count; k++) {
				const a = vr() * Math.PI * 2;
				const d = Math.abs(((a - SPILL + Math.PI * 3) % (Math.PI * 2)) - Math.PI);
				if (d < 0.3) continue;
				const v = at(a, y, -(0.25 + vr() * 0.6));
				const kind = vr();
				if (si <= 1 && kind < 0.35) pine(g, v.x, v.z, 1.6 * s + vr() * 0.6, (vr() - 0.5) * 0.5, y);
				else if (kind < 0.6) {
					const rock = S.clump((0.2 + vr() * 0.35) * s, C.scree[Math.floor(vr() * 3)], vr, 0);
					add(g, rock, v.x, y + 0.1, v.z);
				} else if (kind < 0.8) {
					for (let c = 0; c < 3; c++) column(g, v.x + (vr() - 0.5) * 0.4, v.z + (vr() - 0.5) * 0.4, (0.4 + vr() * 0.6) * s, 0.14 * s + 0.04, y);
				} else if (kind < 0.88 && si >= 2) {
					add(g, mesh(new THREE.CylinderGeometry(0.1, 0.28, 0.2, 7), C.crustLight, { steps: 3 }), v.x, y + 0.1, v.z);
					steam(g, v.x, y + 0.45, v.z, 3, C.steam, 0.15);
				} else {
					const t = tuft(THREE, S, vr, 6);
					t.traverse((o) => { if (o.isMesh && !o.userData.hull) o.material = mat(C.dryGrass[vr() < 0.5 ? 0 : 1], { facets: true, side: THREE.DoubleSide }); });
					t.scale.setScalar(1.1 * s);
					add(g, t, v.x, y, v.z);
				}
			}
		});
		// A forge carved in the first cliff, facing the front, a path of stairs up to it, torches
		{
			const a = Math.PI / 2 - 0.45;
			const v = at(a, 0.62, 0.02);
			const d = dwelling(g, 0, 0, 1.1, 0.4);
			d.position.set(v.x, 0.62, v.z);
			d.rotation.y = Math.PI / 2 - a;
			d.scale.setScalar(0.9);
			for (const da of [-0.09, 0.09]) {
				const w = at(a + da, 0.62, -0.25);
				torch(g, w.x, w.z).position.y = 0.62;
			}
		}
		// Torches up the path on the higher shelves (on the side away from the lava)
		for (const [y, da] of [[1.75, -0.55], [3.45, -0.5], [5.05, -0.45]]) {
			const w = at(Math.PI / 2 + da, y, -0.35);
			torch(g, w.x, w.z).position.y = y;
		}
		// The plume : dark ash, its foot lit by the crater
		for (let k = 0; k < 12; k++) {
			const r = 0.55 + k * 0.16;
			const color = k < 2 ? "#f2b27a" : (k < 5 ? C.smoke[0] : C.smoke[1]);
			for (let b = 0; b < (k < 3 ? 1 : 2); b++) {
				const p = plain(S.blob(r * (b ? 0.7 : 1), r * 0.65, r * 0.8, color, { flat: true }));
				p.userData.noShadow = true;
				add(g, p, -0.2 + k * 0.55 + (vr() - 0.5) * 0.6 + b * r * 0.8, 9.0 + k * 0.75 + b * 0.3, -k * 0.25 + (vr() - 0.5) * 0.4);
			}
		}
		// Embers in the air over the crater
		for (let k = 0; k < 14; k++) add(g, plain(mesh(new THREE.SphereGeometry(0.06 + vr() * 0.05, 6, 4), k % 2 ? C.lava : C.lavaCore, { flat: true })), (vr() - 0.5) * 3, 9.4 + vr() * 2.5, (vr() - 0.5) * 3);
		return g;
	};
	{
		// Far behind the place (the diorama only : out of the map)
		const v = volcano(place);
		v.position.set(-3, 0, -25);
		v.scale.setScalar(0.5);
	}
	{
		// Its own view, close
		const far = new THREE.Group();
		far.position.set(220, 0, 0);
		root.add(far);
		ground(far, 120, 120, C.earth);
		patch(far, -8, 12, 4, 2, C.ash);
		patch(far, 10, 10, 5, 2.5, C.earthDeep);
		const v = volcano(far);
		v.rotation.y = 0;
		for (let k = 0; k < 60; k++) {
			const x = (rand() - 0.5) * 50, z = 13 + rand() * 12;
			if (Math.abs(x - 5) < 3) continue;
			const kk = rand();
			if (kk < 0.4) grassTuft(far, x, z, 1.0);
			else if (kk < 0.6) shrub(far, x, z, 1.1);
			else if (kk < 0.75) pine(far, x, z, 2.2, 0.3);
			else add(far, S.clump(0.15 + rand() * 0.2, C.scree[Math.floor(rand() * 3)], rand, 0), x, 0.05, z);
		}
	}

	// ------------------------------------------------------------------ the plates, far away
	const plates = new THREE.Group();
	plates.position.set(100, 0, 0);
	root.add(plates);
	const plate = (x, z, w, d) => {
		const g = new THREE.Group();
		g.position.set(x, 0, z);
		ground(g, w + 6, d + 6, C.earth);
		plates.add(g);
		return g;
	};
	{
		// The grounds : the earths, the basalt hexagons, scree, a glowing crack
		const g = plate(0, 0, 10, 4);
		patch(g, -3.6, 0, 1.2, 1.4, C.earthDeep);
		patch(g, -1.4, 0, 0.9, 1.4, C.earthLight);
		patch(g, 0.6, 0, 0.9, 1.4, C.ash);
		hexPaving(g, 1.8, -1.6, 4.6, 1.6, 0.28);
		scree(g, -3.6, 0.6, 0.8, 0.6, 10);
		crack(g, [[-1.8, -1.2], [-1.3, -0.6], [-1.5, 0.0], [-1.0, 0.6]]);
	}
	{
		// The rocks and plants : columns, an outcrop, obsidian, a pine, shrubs, dry grass
		const g = plate(0, 6, 10, 4);
		column(g, -4.2, 0.3, 1.4);
		column(g, -3.75, 0.55, 1.0);
		outcrop(g, -2.4, 0.4, 4, 1.0);
		obsidian(g, -1.0, 0.5);
		pine(g, 0.6, 0.4, 2.2, 0.3);
		shrub(g, 2.2, 0.5);
		grassTuft(g, 3.2, 0.6);
		vent(g, 4.2, 0.5);
	}
	{
		// The lava : a terrace, its fall, the channel, a bridge, the basin
		const g = plate(0, 12, 9, 6);
		terrace(g, -4.5, -3, 0.5, -1.0, 1.5, [[-2.35, -1.65]]);
		lavafall(g, -2.0, -1.08, 1.5, 0.55);
		channel(g, [[-2.0, -0.6], [-1.6, 0.6], [0.4, 1.0], [1.6, 1.0]], 0.55);
		bridge(g, -1.7, 0.2, 1.0, 1.0);
		basin(g, 3.0, 0.9, 1.1, 0.7);
	}
	{
		// The buildings : the dwelling in its terrace, the smithy, a torch
		const g = plate(0, 20, 13, 7);
		terrace(g, -6.5, -4, -0.5, -0.6, 1.5, [[-4.9, -2.05]]);
		dwelling(g, -3.6, -0.8, 1.5);
		smithy(g, 2.6, 0.6);
		torch(g, 5.6, 0.8);
	}

	S.ink(root);

	const views = [
		{ name: "map", size: [16 * 48, 12 * 48], oblique: OBLIQUE, target: [-0.2, -0.6], key: false, background: C.earth, ink: 1.6, wash: 0.5, supersample: 3, shadows: 16, shadowCenter: [0, 0, 0] },
		{ name: "diorama", size: [960, 600], perspective: true, fov: 34, target: [-0.6, 1.4, -1.5], elevation: 24, yaw: 22, distance: 23, background: "#f0dfb8", ink: 1.7, wash: 0.5, supersample: 3, shadows: 16, shadowCenter: [0, 0, 0] },
	];
	const plateView = (name, cx, cz, w, hgt) => views.push({ name, size: [w, hgt], oblique: OBLIQUE, target: [100 + cx, cz], key: false, background: C.earth, ink: 1.5, wash: 0.45, supersample: 3, shadows: 10, shadowCenter: [100 + cx, 0, cz] });
	plateView("plate_grounds", 0, -0.4, 10 * 48, 5 * 48);
	plateView("plate_rocks", 0, 5.2, 10 * 48, 5 * 48);
	plateView("plate_lava", 0, 11.4, 9 * 48, 6 * 48);
	plateView("plate_buildings", 0, 18.6, 13 * 48, 8 * 48);
	views.push({ name: "volcano", size: [1200, 800], perspective: true, fov: 34, target: [220, 4.6, 0], elevation: 16, yaw: 12, distance: 40, background: "#f0dfb8", ink: 1.7, wash: 0.5, supersample: 3, shadows: 24, shadowCenter: [220, 0, 0] });
	return { root, views };
}
