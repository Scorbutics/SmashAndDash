// A design proposal of a land with its own look : les Pinceaux, the painters whose colours went out of the world. A mystical
// land tinted violet : lilac grass, wisteria, reeds whose tips are brushes dipped in ink, ponds of ink that mirror the sky,
// stones that float a hand above the ground (the land's chromis are Encre, Esprit and Ombre), standing empty frames in the
// fields, and paper lanterns that float by themselves along the roads (the light of the land, as the Forges' torch). Their
// houses are timber and pale violet plaster under steep slate roofs, a round window like a palette ; their yards have easels
// and lines of canvases drying. Renders only (no tile yet).
// Views (as the Forges' proposal) : the map (the camera of the game, 16 x 12 blocks : a village), a diorama of it, the city
// (a hill wound by one street up to the Grand Atelier and its glass roof, ink canals at its foot), its plan from above, plates.
//   node tools/render3d/render.mjs ../pack/pinceaux/scenes/proposal_pinceaux --option brush=1 --out build/design/pinceaux
import { tuft } from "/scenes/grass.js";
import { build as hero } from "/scenes/hero.js";

const OBLIQUE = 0.8;

// The palette : lilac grass, violet slate, pale plaster, ink, the gold of the frames (the faction's banner, #e8b246)
const C = {
	grass: "#9478d2", grassDeep: "#7354bc", grassLight: "#b49ae6", moss: "#8a90cc",
	paper: "#f4f0f6", paperDeep: "#ddd4e6", joint: "#6a5a7a",
	ink: "#2e2648", inkSheen: "#5a4c8c", inkLight: "#8a7cc0", lily: "#7ab0a0", lilyFlower: "#f4e8f8",
	plaster: "#ece2ee", plasterDeep: "#cfc0d8", timber: "#4e3e5e", timberLight: "#6e5a80",
	slate: "#6a44a8", slateLight: "#8c66c8", slateDeep: "#45287a",
	stone: "#bab2c8", stoneDeep: "#8e84a2", stoneLight: "#d8d2e2",
	trunk: "#5e4c5a", trunkDeep: "#463844",
	wisteria: ["#b88ae2", "#9a6cd2", "#d6b8f2", "#7e54b8"], leaf: ["#8a98c0", "#6a76a8"],
	reed: ["#b8a8d0", "#9a88bc"], tip: "#2e2648", lavender: ["#9a70d0", "#7a52b0"],
	gold: "#e8b246", goldDeep: "#b88628", canvas: "#f6f0e2", canvasWash: ["#c8b0e8", "#a8c4e0", "#e8c8d8", "#d8d0f0"],
	glow: "#f8eaff", glowWarm: "#fff0c8", glowViolet: "#d0a8ff", glass: "#c8dcf0", glassDeep: "#9ab4d8",
	wood: "#8a6a5a", woodDeep: "#644a40", rope: "#d8c8b0", shroom: "#c8a0f0", shroomGlow: "#f0d8ff",
};

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const rand = S.random(71);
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
		const m = new THREE.Mesh(new THREE.PlaneGeometry(w, d), mat(color, { pattern: "grass" }));
		m.rotation.x = -Math.PI / 2;
		m.userData.noInk = true;
		m.userData.noShadow = true;
		parent.add(m);
		return m;
	};
	const patch = (parent, cx, cz, rx, rz, color, y = 0.003, pattern = "grass") => flat(parent, ellipse(cx, cz, rx, rz, 0.18, 40), mat(color, { pattern }), y);
	// A path of pale flagstones (paper-white, ink in their joints) along a line of points
	const flagPath = (parent, points, w = 1.0) => {
		for (let i = 0; i < points.length - 1; i++) {
			const [x0, z0] = points[i], [x1, z1] = points[i + 1];
			const len = Math.hypot(x1 - x0, z1 - z0), a = Math.atan2(z1 - z0, x1 - x0);
			const under = plain(mesh(new THREE.BoxGeometry(len + w, 0.01, w), C.joint, { steps: 3 }));
			under.rotation.y = -a;
			add(parent, under, (x0 + x1) / 2, 0.004, (z0 + z1) / 2);
			const n = Math.max(1, Math.round(len / 0.42));
			for (let k = 0; k <= n; k++) {
				const t = k / n, x = x0 + (x1 - x0) * t, z = z0 + (z1 - z0) * t;
				for (const side of [-1, 1]) {
					const s = 0.2 + rand() * 0.06;
					const o = side * w * 0.22 + (rand() - 0.5) * 0.06;
					const stone = plain(mesh(new THREE.CylinderGeometry(s, s * 1.04, 0.05, 7), rand() < 0.3 ? C.paperDeep : C.paper, { steps: 3 }));
					stone.rotation.y = rand() * Math.PI;
					add(parent, stone, x - Math.sin(a) * o, 0.025, z + Math.cos(a) * o);
				}
			}
		}
	};
	// A square of flagstones (a plaza), the ink of the joints between them
	const plaza = (parent, x0, z0, x1, z1, s = 0.5) => {
		flat(parent, poly([[x0, z0], [x1, z0], [x1, z1], [x0, z1]]), mat(C.joint), 0.004);
		for (let z = z0 + s / 2; z < z1; z += s) {
			for (let x = x0 + s / 2; x < x1; x += s) {
				add(parent, plain(mesh(new THREE.BoxGeometry(s * 0.9, 0.05, s * 0.9), rand() < 0.25 ? C.paperDeep : C.paper, { steps: 3 })), x, 0.025, z);
			}
		}
	};

	// ------------------------------------------------------------------ the water of ink
	const inkPond = (parent, cx, cz, rx, rz) => {
		flat(parent, ellipse(cx, cz, rx + 0.25, rz + 0.22, 0.12), mat(C.stoneDeep, { pattern: "dirt" }), 0.006);
		flat(parent, ellipse(cx, cz, rx, rz, 0.12), mat(C.ink, { flat: true }), 0.012);
		// The sky in it : a pale streak, the sheen
		flat(parent, ellipse(cx - rx * 0.25, cz - rz * 0.3, rx * 0.45, rz * 0.12, 0.05), mat(C.inkSheen, { flat: true }), 0.014);
		flat(parent, ellipse(cx + rx * 0.3, cz + rz * 0.2, rx * 0.2, rz * 0.06, 0.05), mat(C.inkLight, { flat: true }), 0.016);
		// Stones on its rim
		for (let k = 0; k < 14; k++) {
			const a = rand() * Math.PI * 2;
			const s = S.clump(0.08 + rand() * 0.08, rand() < 0.5 ? C.stone : C.stoneLight, rand, 0);
			add(parent, s, cx + Math.cos(a) * (rx + 0.2), 0.04, cz + Math.sin(a) * (rz + 0.18));
		}
		// Lily pads, a pale flower or two
		for (let k = 0; k < 5; k++) {
			const a = rand() * Math.PI * 2, r = 0.3 + rand() * 0.5;
			const x = cx + Math.cos(a) * rx * r, z = cz + Math.sin(a) * rz * r;
			const pad = plain(mesh(new THREE.CylinderGeometry(0.16, 0.16, 0.01, 12, 1, false, 0.4, Math.PI * 1.8), C.lily, { steps: 3 }));
			add(parent, pad, x, 0.02, z);
			if (k % 2 === 0) add(parent, S.blob(0.06, 0.05, 0.06, C.lilyFlower), x + 0.04, 0.06, z);
		}
	};
	// An ink canal : its walls of pale stone, the ink between them, from (x0, z) to (x1, z) (or along z : "along")
	const canal = (parent, x0, z0, x1, z1, w = 1.2) => {
		const len = Math.hypot(x1 - x0, z1 - z0), a = Math.atan2(z1 - z0, x1 - x0);
		const g = new THREE.Group();
		g.position.set((x0 + x1) / 2, 0, (z0 + z1) / 2);
		g.rotation.y = -a;
		parent.add(g);
		flat(g, poly([[-len / 2, -w / 2], [len / 2, -w / 2], [len / 2, w / 2], [-len / 2, w / 2]]), mat(C.ink, { flat: true }), 0.012);
		flat(g, poly([[-len / 2, -w * 0.3], [len / 2, -w * 0.3], [len / 2, -w * 0.18], [-len / 2, -w * 0.18]]), mat(C.inkSheen, { flat: true }), 0.014);
		for (const side of [-1, 1]) block(g, [-len / 2, 0, side * w / 2 - 0.09], [len / 2, 0.16, side * w / 2 + 0.09], C.stoneLight, 0.15);
		return g;
	};
	// An arched bridge of pale stone, a gold ring at its keystone
	const bridge = (parent, x, z, len = 1.8, w = 0.9, along = false) => {
		const g = new THREE.Group();
		g.position.set(x, 0, z);
		g.rotation.y = along ? Math.PI / 2 : 0;
		parent.add(g);
		const n = 7;
		for (let k = 0; k < n; k++) {
			const t = k / (n - 1), zz = -len / 2 + len * t, y = 0.12 + Math.sin(t * Math.PI) * 0.28;
			block(g, [-w / 2, y - 0.06, zz - len / n / 2 - 0.02], [w / 2, y + 0.06, zz + len / n / 2 + 0.02], C.paper, 0.2);
			if (k % 2 === 0) for (const side of [-1, 1]) block(g, [side * w / 2 - 0.05, y, zz - 0.05], [side * w / 2 + 0.05, y + 0.24, zz + 0.05], C.stoneLight, 0.3);
		}
		add(g, plain(mesh(new THREE.TorusGeometry(0.1, 0.025, 6, 16), C.gold, { steps: 3 })), w / 2 + 0.02, 0.38, 0).rotation.y = Math.PI / 2;
		return g;
	};

	// ------------------------------------------------------------------ plants
	// Lilac grass, a tuft
	const grassTuft = (parent, x, z, s = 1, y = 0) => {
		const t = tuft(THREE, S, rand, 7);
		t.traverse((o) => { if (o.isMesh && !o.userData.hull) o.material = mat(rand() < 0.5 ? C.grassDeep : C.grassLight, { facets: true, side: THREE.DoubleSide }); });
		t.scale.setScalar(0.8 * s);
		return add(parent, t, x, y, z);
	};
	// Reeds whose heads are brushes : tall pale stems, each tipped with a tuft dipped in ink
	const reeds = (parent, x, z, n = 6, h = 1.0, y = 0) => {
		const g = new THREE.Group();
		g.position.set(x, y, z);
		parent.add(g);
		for (let k = 0; k < n; k++) {
			const a = rand() * Math.PI * 2, r = rand() * 0.22, len = h * (0.7 + rand() * 0.5);
			const lean = (rand() - 0.5) * 0.3;
			const stem = add(g, mesh(new THREE.CylinderGeometry(0.012, 0.02, len, 4), C.reed[k % 2], { steps: 3 }), Math.cos(a) * r, len / 2, Math.sin(a) * r);
			stem.rotation.z = lean;
			const tipX = Math.cos(a) * r - Math.sin(lean) * len / 2, tipY = Math.cos(lean) * len;
			const head = add(g, mesh(new THREE.ConeGeometry(0.045, 0.2, 6), C.tip, { steps: 3 }), tipX - Math.sin(lean) * 0.1, tipY + 0.06, Math.sin(a) * r);
			head.rotation.z = lean + Math.PI;
			add(g, plain(mesh(new THREE.CylinderGeometry(0.03, 0.03, 0.04, 6), C.gold, { steps: 3 })), tipX - Math.sin(lean) * 0.0, tipY - 0.05, Math.sin(a) * r);
		}
		return g;
	};
	// Lavender, a round clump of violet spikes
	const lavender = (parent, x, z, s = 1, y = 0) => {
		const g = new THREE.Group();
		g.position.set(x, y, z);
		parent.add(g);
		add(g, S.blob(0.22 * s, 0.14 * s, 0.22 * s, C.leaf[0], { facets: true }), 0, 0.1 * s, 0);
		for (let k = 0; k < 9; k++) {
			const a = (k / 9) * Math.PI * 2 + rand(), r = 0.13 * s;
			const sp = add(g, mesh(new THREE.CapsuleGeometry(0.03 * s, 0.14 * s, 2, 5), C.lavender[k % 2], { steps: 3 }), Math.cos(a) * r, 0.3 * s, Math.sin(a) * r);
			sp.rotation.z = Math.cos(a) * 0.4;
			sp.rotation.x = -Math.sin(a) * 0.4;
		}
		return g;
	};
	// A mushroom that glows faintly (the Ombre of the land) : a pale stem, a violet cap, a light under it
	const shroom = (parent, x, z, s = 1, y = 0) => {
		for (let k = 0; k < 3; k++) {
			const ss = s * (1 - k * 0.3), dx = (k ? (rand() - 0.5) * 0.3 : 0), dz = (k ? (rand() - 0.5) * 0.3 : 0);
			add(parent, mesh(new THREE.CylinderGeometry(0.035 * ss, 0.05 * ss, 0.22 * ss, 6), C.stoneLight, { steps: 3 }), x + dx, y + 0.11 * ss, z + dz);
			add(parent, S.blob(0.13 * ss, 0.08 * ss, 0.13 * ss, C.shroom), x + dx, y + 0.24 * ss, z + dz);
			add(parent, plain(S.blob(0.06 * ss, 0.03 * ss, 0.06 * ss, C.shroomGlow, { flat: true })), x + dx, y + 0.29 * ss, z + dz);
		}
	};
	// A wisteria : a twisted trunk, a crown of leaves, cascades of violet flowers hanging from it
	const wisteria = (parent, x, z, h = 2.4, y = 0, lean = 0.2) => {
		const g = new THREE.Group();
		g.position.set(x, y, z);
		parent.add(g);
		const pts = [];
		for (let k = 0; k <= 5; k++) {
			const t = k / 5;
			pts.push(new THREE.Vector3(Math.sin(t * 4 + x) * 0.14 + lean * t, t * h, Math.cos(t * 3 + z) * 0.1));
		}
		g.add(mesh(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts), 20, 0.11, 6), C.trunk, { steps: 3 }));
		const top = pts[pts.length - 1];
		// Its crown : flat lobes of leaves
		for (let k = 0; k < 6; k++) {
			const a = (k / 6) * Math.PI * 2 + rand();
			const r = 0.55 + rand() * 0.3;
			add(g, S.blob(0.45 + rand() * 0.15, 0.22, 0.4 + rand() * 0.15, k % 2 ? C.leaf[k % 2] : C.wisteria[3], { facets: true }), top.x + Math.cos(a) * r, top.y - 0.05 + rand() * 0.2, top.z + Math.sin(a) * r * 0.8);
		}
		add(g, S.blob(0.7, 0.35, 0.6, C.leaf[0], { facets: true }), top.x, top.y + 0.2, top.z);
		// The cascades : chains of blossoms, longer at the front
		for (let k = 0; k < 34; k++) {
			const a = rand() * Math.PI * 2, r = 0.3 + rand() * 0.8;
			const cx = top.x + Math.cos(a) * r, cz = top.z + Math.sin(a) * r * 0.8;
			const len = 0.4 + rand() * 0.6 + (Math.sin(a) > 0 ? 0.3 : 0);
			const color = C.wisteria[Math.floor(rand() * 4)];
			for (let j = 0; j < 5; j++) {
				const t = j / 4;
				add(g, plain(S.blob(0.1 * (1 - t * 0.5), 0.09, 0.1 * (1 - t * 0.5), color, { facets: true })), cx, top.y - 0.15 - t * len, cz);
			}
		}
		return g;
	};
	// A willow-like tree, its long hanging leaves violet grey (on the banks of the ink)
	const willow = (parent, x, z, h = 2.6, y = 0) => {
		const g = new THREE.Group();
		g.position.set(x, y, z);
		parent.add(g);
		add(g, mesh(new THREE.CylinderGeometry(0.1, 0.17, h, 7), C.trunkDeep, { steps: 3 }), 0, h / 2, 0);
		add(g, S.blob(0.8, 0.45, 0.8, C.moss, { facets: true }), 0, h + 0.1, 0);
		for (let k = 0; k < 18; k++) {
			const a = (k / 18) * Math.PI * 2, r = 0.7 + rand() * 0.15, len = 1.0 + rand() * 0.6;
			const strand = add(g, mesh(new THREE.BoxGeometry(0.08, len, 0.04), k % 3 ? C.moss : C.grassDeep, { steps: 3 }), Math.cos(a) * r, h + 0.05 - len / 2, Math.sin(a) * r);
			strand.rotation.y = -a;
		}
		return g;
	};

	// ------------------------------------------------------------------ the mystical
	// A stone that floats a hand above the ground, its shadow under it (the Esprit of the land)
	const floating = (parent, x, z, s = 1, height = 0.35, y = 0) => {
		const rock = S.clump(0.22 * s, rand() < 0.5 ? C.stone : C.stoneDeep, rand, 0);
		rock.scale.y = 0.7;
		add(parent, rock, x, y + height + 0.2 * s, z);
		flat(parent, ellipse(x, z, 0.2 * s, 0.14 * s, 0.05), mat(C.grassDeep), y + 0.006);
		// A ring of motes around it
		for (let k = 0; k < 4; k++) {
			const a = (k / 4) * Math.PI * 2 + rand();
			add(parent, plain(mesh(new THREE.SphereGeometry(0.025, 5, 4), C.glowViolet, { flat: true })), x + Math.cos(a) * 0.32 * s, y + height + 0.1 + rand() * 0.3, z + Math.sin(a) * 0.32 * s);
		}
		return rock;
	};
	// A standing empty frame of gold, on two feet : a gateway in the fields, the landscape seen through it
	const frame = (parent, x, z, w = 1.4, h = 1.8, rot = 0, y = 0) => {
		const g = new THREE.Group();
		g.position.set(x, y, z);
		g.rotation.y = rot;
		parent.add(g);
		const t = 0.1;
		block(g, [-w / 2, 0.1, -t / 2], [-w / 2 + t, h, t / 2], C.gold, 0.2);
		block(g, [w / 2 - t, 0.1, -t / 2], [w / 2, h, t / 2], C.gold, 0.2);
		block(g, [-w / 2, h - t, -t / 2], [w / 2, h, t / 2], C.gold, 0.2);
		block(g, [-w / 2, 0.1, -t / 2], [w / 2, 0.1 + t, t / 2], C.gold, 0.2);
		// Its carved corners, its feet
		for (const sx of [-1, 1]) for (const sy of [0.1, h]) add(g, S.blob(0.09, 0.09, 0.07, C.goldDeep), sx * (w / 2 - t / 2), sy, 0);
		for (const sx of [-1, 1]) block(g, [sx * w / 2 - 0.18, 0, -0.18], [sx * w / 2 + 0.18, 0.12, 0.18], C.stoneLight, 0.2);
		return g;
	};
	// A paper lantern that floats by itself (the light of the roads) : a glowing paper sphere, a gold cap, its shadow on the ground
	const lantern = (parent, x, z, y = 0, height = 1.3, color = C.glow) => {
		const g = new THREE.Group();
		g.position.set(x, y, z);
		parent.add(g);
		const body = add(g, plain(mesh(new THREE.SphereGeometry(0.17, 12, 8), color, { flat: true })), 0, height, 0);
		body.scale.y = 1.2;
		for (const dy of [-0.13, 0.04, 0.16]) add(g, mesh(new THREE.TorusGeometry(0.165 * Math.cos(dy * 3), 0.012, 4, 16), C.timber, { steps: 3 }), 0, height + dy, 0).rotation.x = Math.PI / 2;
		add(g, mesh(new THREE.CylinderGeometry(0.07, 0.1, 0.06, 8), C.gold, { steps: 3 }), 0, height + 0.23, 0);
		add(g, mesh(new THREE.ConeGeometry(0.04, 0.08, 6), C.gold, { steps: 3 }), 0, height - 0.24, 0).rotation.x = Math.PI;
		// A ribbon under it, the light on the ground
		add(g, plain(mesh(new THREE.BoxGeometry(0.025, 0.22, 0.008), C.slate, { steps: 3 })), 0.03, height - 0.38, 0).rotation.z = 0.2;
		flat(g, ellipse(0, 0, 0.35, 0.25, 0.05), mat(C.grassLight), 0.008);
		return g;
	};

	// ------------------------------------------------------------------ the painters' things
	// An easel and its canvas, a wash of colour on it
	const easel = (parent, x, z, rot = 0, y = 0, wash = 0) => {
		const g = new THREE.Group();
		g.position.set(x, y, z);
		g.rotation.y = rot;
		parent.add(g);
		for (const sx of [-1, 1]) {
			const leg = add(g, mesh(new THREE.BoxGeometry(0.05, 1.2, 0.05), C.wood, { steps: 3 }), sx * 0.22, 0.58, 0);
			leg.rotation.z = -sx * 0.14;
			leg.rotation.x = 0.1;
		}
		const back = add(g, mesh(new THREE.BoxGeometry(0.05, 1.2, 0.05), C.woodDeep, { steps: 3 }), 0, 0.55, -0.24);
		back.rotation.x = -0.36;
		block(g, [-0.3, 0.46, 0.0], [0.3, 0.5, 0.1], C.woodDeep, 0.2);
		const canvas = add(g, mesh(new THREE.BoxGeometry(0.56, 0.44, 0.03), C.canvas, { steps: 3 }), 0, 0.76, 0.06);
		canvas.rotation.x = -0.1;
		const daub = add(g, plain(mesh(new THREE.BoxGeometry(0.4, 0.22, 0.01), C.canvasWash[wash % 4], { flat: true })), 0, 0.74, 0.085);
		daub.rotation.x = -0.1;
		return g;
	};
	// A line of canvases drying between two posts
	const canvasLine = (parent, x0, z0, x1, z1, y = 0) => {
		const g = new THREE.Group();
		parent.add(g);
		for (const [x, z] of [[x0, z0], [x1, z1]]) add(g, mesh(new THREE.CylinderGeometry(0.05, 0.06, 1.5, 6), C.wood, { steps: 3 }), x, y + 0.75, z);
		const len = Math.hypot(x1 - x0, z1 - z0), a = Math.atan2(z1 - z0, x1 - x0);
		const rope = add(g, plain(mesh(new THREE.BoxGeometry(len, 0.015, 0.015), C.rope, { steps: 3 })), (x0 + x1) / 2, y + 1.42, (z0 + z1) / 2);
		rope.rotation.y = -a;
		const n = Math.max(2, Math.floor(len / 0.55));
		for (let k = 0; k < n; k++) {
			const t = (k + 0.5) / n;
			const c = add(g, mesh(new THREE.BoxGeometry(0.38, 0.5, 0.015), k % 2 ? C.canvas : C.canvasWash[(k + 1) % 4], { steps: 3 }), x0 + (x1 - x0) * t, y + 1.16 - Math.sin(t * Math.PI) * 0.06, z0 + (z1 - z0) * t);
			c.rotation.y = -a;
			c.rotation.z = (rand() - 0.5) * 0.1;
		}
		return g;
	};
	// Ink jars : round pots, dark, a gold lip
	const jars = (parent, x, z, n = 3, y = 0) => {
		for (let k = 0; k < n; k++) {
			const s = 0.11 + rand() * 0.06, dx = (k - (n - 1) / 2) * 0.26, dz = (rand() - 0.5) * 0.2;
			add(parent, S.blob(s, s * 1.1, s, k % 2 ? C.ink : C.slateDeep), x + dx, y + s, z + dz);
			add(parent, mesh(new THREE.TorusGeometry(s * 0.5, 0.018, 4, 12), C.gold, { steps: 3 }), x + dx, y + s * 2.05, z + dz).rotation.x = Math.PI / 2;
		}
	};

	// ------------------------------------------------------------------ the buildings
	// A steep slate roof over (w, d), its ridge along x, from height y
	const roof = (parent, x, z, w, d, y, h, color = C.slate) => {
		const shape = poly([[-d / 2 - 0.2, 0], [d / 2 + 0.2, 0], [0, h]]);
		const geo = new THREE.ExtrudeGeometry(shape, { depth: w + 0.3, bevelEnabled: false });
		geo.translate(0, 0, -(w + 0.3) / 2);
		geo.rotateY(Math.PI / 2);
		const m = add(parent, mesh(geo, color, { steps: 3, pattern: "planks", scale: 3 }), x, y, z);
		// Its ridge
		block(parent, [x - w / 2 - 0.2, y + h - 0.05, z - 0.06], [x + w / 2 + 0.2, y + h + 0.06, z + 0.06], C.slateDeep, 0.3);
		return m;
	};
	// A painter's house : timber frame and pale plaster, a steep slate roof, a round window like a palette, a door, a chimney of
	// stone ; "tall" : a floor more under the roof (a dormer)
	const house = (parent, x, z, w = 2.4, d = 1.8, tall = false, rot = 0) => {
		const g = new THREE.Group();
		g.position.set(x, 0, z);
		g.rotation.y = rot;
		parent.add(g);
		const h = tall ? 1.7 : 1.2;
		block(g, [-w / 2, 0, -d / 2], [w / 2, 0.2, d / 2], C.stoneDeep, 0.15);
		add(g, mesh(new THREE.BoxGeometry(w - 0.1, h, d - 0.1), C.plaster, { steps: 3, pattern: "plaster" }), 0, 0.2 + h / 2, 0);
		// The timbers : posts at the corners and beside the door, a beam at the eaves, a cross on the side
		for (const sx of [-1, 1]) for (const sz of [-1, 1]) block(g, [sx * w / 2 - 0.07, 0.2, sz * d / 2 - 0.07], [sx * w / 2 + 0.07, 0.2 + h, sz * d / 2 + 0.07], C.timber, 0.15);
		block(g, [-w / 2, 0.2 + h - 0.1, d / 2 - 0.06], [w / 2, 0.2 + h, d / 2 + 0.06], C.timber, 0.15);
		block(g, [-w / 2, 0.2 + h * 0.5 - 0.04, d / 2 - 0.05], [w / 2, 0.2 + h * 0.5 + 0.04, d / 2 + 0.05], C.timberLight, 0.15);
		const brace = add(g, mesh(new THREE.BoxGeometry(0.08, h * 0.62, 0.05), C.timber, { steps: 3 }), w / 2 - 0.4, 0.2 + h * 0.3, d / 2 + 0.04);
		brace.rotation.z = 0.6;
		// The door, its step, a gold ring
		block(g, [-0.28, 0.2, d / 2 - 0.02], [0.28, 1.05, d / 2 + 0.05], C.timberLight, 0.15);
		block(g, [-0.36, 0, d / 2], [0.36, 0.14, d / 2 + 0.3], C.stoneLight, 0.2);
		add(g, plain(mesh(new THREE.TorusGeometry(0.04, 0.012, 4, 10), C.gold, { steps: 3 })), 0.18, 0.62, d / 2 + 0.06);
		// The round window : a palette, its holes of colour
		const wx = -w / 2 + 0.55, wy = 0.2 + h * (tall ? 0.72 : 0.58);
		add(g, mesh(new THREE.CylinderGeometry(0.24, 0.24, 0.06, 16), C.timber, { steps: 3 }), wx, wy, d / 2 + 0.03).rotation.x = Math.PI / 2;
		add(g, plain(mesh(new THREE.CylinderGeometry(0.19, 0.19, 0.07, 16), C.glowWarm, { flat: true })), wx, wy, d / 2 + 0.035).rotation.x = Math.PI / 2;
		for (let k = 0; k < 4; k++) {
			const a = (k / 4) * Math.PI * 2 + 0.4;
			add(g, plain(mesh(new THREE.CylinderGeometry(0.035, 0.035, 0.08, 8), C.canvasWash[k], { flat: true })), wx + Math.cos(a) * 0.11, wy + Math.sin(a) * 0.11, d / 2 + 0.04).rotation.x = Math.PI / 2;
		}
		// A window on the other side, its shutters
		if (w > 2.0) {
			block(g, [w / 2 - 0.75, wy - 0.18, d / 2 - 0.02], [w / 2 - 0.35, wy + 0.18, d / 2 + 0.05], C.glowWarm, 0.1, { flat: true });
			for (const sx of [-1, 1]) block(g, [w / 2 - 0.55 + sx * 0.3 - 0.09, wy - 0.2, d / 2 + 0.02], [w / 2 - 0.55 + sx * 0.3 + 0.09, wy + 0.2, d / 2 + 0.07], C.slateLight, 0.15);
		}
		roof(g, 0, 0, w, d, 0.2 + h, d * 0.75);
		if (tall) {
			// A dormer in the roof, its own little roof
			block(g, [-0.35, 0.2 + h, d * 0.05], [0.35, 0.2 + h + 0.55, d * 0.35], C.plaster, 0.1);
			block(g, [-0.2, 0.2 + h + 0.12, d * 0.34], [0.2, 0.2 + h + 0.42, d * 0.37], C.glowWarm, 0.1, { flat: true });
			roof(g, 0, d * 0.2, 0.7, 0.45, 0.2 + h + 0.55, 0.3, C.slateLight);
		}
		// The chimney
		block(g, [w / 2 - 0.5, 0.2 + h + 0.2, -d * 0.25], [w / 2 - 0.2, 0.2 + h + d * 0.75 + 0.2, d * 0.05], C.stone, 0.2);
		return g;
	};
	// A pigment mill : a round tower of stone, its sails of canvas washed violet, a millstone at its foot
	const mill = (parent, x, z, h = 2.6) => {
		const g = new THREE.Group();
		g.position.set(x, 0, z);
		parent.add(g);
		add(g, mesh(new THREE.CylinderGeometry(0.62, 0.8, h, 10), C.stoneLight, { steps: 3, pattern: "cobble", scale: 2 }), 0, h / 2, 0);
		add(g, mesh(new THREE.ConeGeometry(0.85, 0.9, 10), C.slate, { steps: 3 }), 0, h + 0.45, 0);
		block(g, [-0.22, 0, 0.66], [0.22, 0.8, 0.8], C.timberLight, 0.15);
		add(g, plain(mesh(new THREE.CylinderGeometry(0.12, 0.12, 0.06, 12), C.glowWarm, { flat: true })), 0, h * 0.6, 0.76).rotation.x = Math.PI / 2;
		// The sails : four, on the front, their canvas
		const hub = new THREE.Group();
		hub.position.set(0, h * 0.82, 0.9);
		hub.rotation.z = 0.35;
		g.add(hub);
		add(hub, mesh(new THREE.CylinderGeometry(0.1, 0.1, 0.2, 8), C.woodDeep, { steps: 3 }), 0, 0, 0).rotation.x = Math.PI / 2;
		for (let k = 0; k < 4; k++) {
			const arm = new THREE.Group();
			arm.rotation.z = (k / 4) * Math.PI * 2;
			hub.add(arm);
			add(arm, mesh(new THREE.BoxGeometry(0.06, 1.6, 0.04), C.wood, { steps: 3 }), 0, 0.85, 0.05);
			add(arm, mesh(new THREE.BoxGeometry(0.42, 1.2, 0.02), k % 2 ? C.canvas : C.wisteria[2], { steps: 3 }), 0.24, 0.95, 0.06);
		}
		// The millstone and sacks of pigment
		add(g, mesh(new THREE.CylinderGeometry(0.4, 0.4, 0.16, 14), C.stone, { steps: 3 }), 1.1, 0.08, 0.5);
		for (let k = 0; k < 3; k++) add(g, S.blob(0.18, 0.2, 0.16, C.canvasWash[k]), -1.0 + k * 0.1, 0.2, 0.6 + k * 0.32);
		return g;
	};
	// The Grand Atelier : a hall of pale stone, buttresses, a long roof of glass panes on gold ribs (its Verrière), a great round
	// window, the frame of its door, banners of the faction
	const atelier = (parent, x, z, s = 1, y = 0) => {
		const g = new THREE.Group();
		g.position.set(x, y, z);
		g.scale.setScalar(s);
		parent.add(g);
		const w = 5.2, d = 3.6, h = 2.4;
		block(g, [-w / 2 - 0.3, 0, -d / 2 - 0.3], [w / 2 + 0.3, 0.3, d / 2 + 0.3], C.stoneDeep, 0.1);
		add(g, mesh(new THREE.BoxGeometry(w, h, d), C.stoneLight, { steps: 3, pattern: "brick", scale: 2 }), 0, 0.3 + h / 2, 0);
		for (let k = -2; k <= 2; k++) block(g, [k * 1.2 - 0.14, 0.3, d / 2 - 0.05], [k * 1.2 + 0.14, 0.3 + h + 0.1, d / 2 + 0.3], C.stone, 0.2);
		// The glass roof : a half barrel of panes, its gold ribs
		const vault = new THREE.CylinderGeometry(d / 2 + 0.1, d / 2 + 0.1, w + 0.2, 16, 1, false, 0, Math.PI);
		vault.rotateZ(Math.PI / 2);
		vault.rotateX(-Math.PI / 2);
		add(g, mesh(vault, C.glass, { steps: 3, side: THREE.DoubleSide }), 0, 0.3 + h, 0);
		for (let k = -3; k <= 3; k++) {
			const rib = add(g, mesh(new THREE.TorusGeometry(d / 2 + 0.12, 0.05, 5, 24, Math.PI), C.gold, { steps: 3 }), k * (w / 6), 0.3 + h, 0);
			rib.rotation.y = Math.PI / 2;
		}
		block(g, [-w / 2 - 0.05, 0.3 + h + d / 2, -0.06], [w / 2 + 0.05, 0.3 + h + d / 2 + 0.16, 0.06], C.gold, 0.3);
		// Its front : the gable, the rose window, the door in a frame of gold
		const front = poly([[-d / 2 - 0.1, 0], [d / 2 + 0.1, 0], [d / 2 + 0.1, 0.2], [0, d / 2 + 0.6], [-d / 2 - 0.1, 0.2]]);
		const gable = new THREE.ExtrudeGeometry(front, { depth: 0.3, bevelEnabled: false });
		gable.rotateY(-Math.PI / 2);
		add(g, mesh(gable, C.stoneLight, { steps: 3 }), w / 2 + 0.15, 0.3 + h, 0).rotation.y = Math.PI;
		add(g, mesh(new THREE.CylinderGeometry(0.62, 0.62, 0.1, 20), C.gold, { steps: 3 }), 0, 0.3 + h * 0.72, d / 2 + 0.32).rotation.x = Math.PI / 2;
		add(g, plain(mesh(new THREE.CylinderGeometry(0.52, 0.52, 0.12, 20), C.glowViolet, { flat: true })), 0, 0.3 + h * 0.72, d / 2 + 0.33).rotation.x = Math.PI / 2;
		for (let k = 0; k < 8; k++) {
			const a = (k / 8) * Math.PI * 2;
			add(g, plain(mesh(new THREE.BoxGeometry(0.04, 0.5, 0.02), C.gold, { flat: true })), Math.cos(a) * 0.25, 0.3 + h * 0.72 + Math.sin(a) * 0.25, d / 2 + 0.4).rotation.z = a + Math.PI / 2;
		}
		block(g, [-0.5, 0.3, d / 2 + 0.25], [0.5, 1.6, d / 2 + 0.36], C.ink, 0.1);
		block(g, [-0.62, 0.3, d / 2 + 0.3], [-0.5, 1.72, d / 2 + 0.42], C.gold, 0.2);
		block(g, [0.5, 0.3, d / 2 + 0.3], [0.62, 1.72, d / 2 + 0.42], C.gold, 0.2);
		block(g, [-0.62, 1.6, d / 2 + 0.3], [0.62, 1.72, d / 2 + 0.42], C.gold, 0.2);
		// Steps up to it, banners of the faction on the buttresses
		for (let k = 0; k < 3; k++) block(g, [-1.0 + k * 0.1, 0, d / 2 + 0.3 + k * 0.0], [1.0 - k * 0.1, 0.3 - k * 0.1, d / 2 + 0.95 - k * 0.2], C.paper, 0.15);
		for (const k of [-2, 2]) {
			block(g, [k * 1.2 - 0.22, h * 0.45, d / 2 + 0.3], [k * 1.2 + 0.22, h * 0.95, d / 2 + 0.34], C.gold, 0.1);
			block(g, [k * 1.2 - 0.12, h * 0.55, d / 2 + 0.33], [k * 1.2 + 0.12, h * 0.85, d / 2 + 0.36], C.slateDeep, 0.1);
		}
		return g;
	};
	// A small shrine of the frames : a gold frame on a plinth, a bowl of ink before it, lanterns
	const shrine = (parent, x, z) => {
		block(parent, [x - 0.8, 0, z - 0.4], [x + 0.8, 0.22, z + 0.4], C.stoneLight, 0.2);
		frame(parent, x, z, 1.1, 1.5, 0, 0.22);
		add(parent, mesh(new THREE.CylinderGeometry(0.22, 0.16, 0.14, 12), C.stone, { steps: 3 }), x, 0.29, z + 0.3);
		flat(parent, ellipse(x, z + 0.3, 0.17, 0.17, 0.02), mat(C.ink, { flat: true }), 0.37);
	};

	// (the structures of the game, a scene of structures : the kit alone)
	if (options.kit) return { kit: { C, rand, add, mesh, block, plain, flat, poly, ellipse, patch, flagPath, plaza, inkPond, canal, bridge, grassTuft, reeds, lavender, shroom, wisteria, willow, floating, frame, lantern, easel, canvasLine, jars, roof, house, mill, atelier, shrine } };

	// Plants scattered where free(x, z)
	const scatter = (parent, x0, z0, x1, z1, n, free, y = 0) => {
		for (let i = 0; i < n; i++) {
			const x = x0 + rand() * (x1 - x0), z = z0 + rand() * (z1 - z0);
			if (!free(x, z)) continue;
			const k = rand();
			if (k < 0.55) grassTuft(parent, x, z, 0.8 + rand() * 0.5, y);
			else if (k < 0.7) lavender(parent, x, z, 0.8 + rand() * 0.4, y);
			else if (k < 0.82) reeds(parent, x, z, 4, 0.8, y);
			else if (k < 0.9) shroom(parent, x, z, 0.8, y);
			else add(parent, S.clump(0.07 + rand() * 0.06, C.stone, rand, 0), x, y + 0.03, z);
		}
	};

	// ------------------------------------------------------------------ the village (the map, the diorama) : 16 x 12 blocks
	// A hamlet of painters around a pond of ink : two houses and a tall one, the pigment mill, the yard of easels and drying
	// canvases, the shrine of the frames, floating lanterns along the flagstone path, a wisteria over the pond
	const place = new THREE.Group();
	root.add(place);
	ground(place, 120, 120, C.grass);
	patch(place, -4.0, -3.5, 3.2, 1.6, C.grassDeep);
	patch(place, 5.2, 3.8, 2.4, 1.6, C.grassLight);
	patch(place, -6.6, 4.2, 1.8, 1.2, C.moss);
	patch(place, 2.0, -4.6, 2.6, 1.0, C.grassLight);
	inkPond(place, -3.6, 2.4, 2.4, 1.5);
	wisteria(place, -6.4, 1.4, 2.4, 0, 0.35);
	willow(place, -1.2, 4.6, 2.2);
	reeds(place, -5.6, 3.6, 7, 1.1);
	reeds(place, -1.8, 1.2, 5, 0.9);
	shroom(place, -6.9, 3.4, 1.0);
	// The houses at the back, the tall one in the middle ; the mill on the right
	house(place, -5.2, -3.6, 2.6, 1.8);
	house(place, -0.6, -4.0, 2.4, 2.0, true);
	house(place, 3.6, -3.3, 2.2, 1.7);
	mill(place, 6.6, -2.6, 2.6);
	// The path of flagstones : from the left past the doors, down the middle to the front, a branch to the yard
	flagPath(place, [[-8.5, -1.9], [-5.2, -2.1], [-0.6, -2.4], [3.6, -2.0], [6.4, -1.2]], 0.95);
	flagPath(place, [[-0.6, -2.4], [0.4, 0.4], [0.2, 3.0], [0.6, 6.5]], 0.95);
	flagPath(place, [[0.4, 0.4], [3.2, 1.0]], 0.8);
	// The yard of the painters : easels, a line of canvases, jars
	easel(place, 3.0, 2.2, -0.3, 0, 0);
	easel(place, 4.4, 1.6, 0.2, 0, 1);
	easel(place, 5.6, 2.6, -0.5, 0, 2);
	canvasLine(place, 3.0, 4.4, 6.8, 4.0);
	jars(place, 6.4, 1.2, 3);
	// The shrine of the frames by the pond, a frame standing out in the field, floating stones
	shrine(place, -1.6, -0.6);
	frame(place, 7.2, 5.4, 1.2, 1.6, -0.4);
	floating(place, 6.2, 5.6, 0.9, 0.4);
	floating(place, -7.2, -0.2, 1.1, 0.5);
	floating(place, 2.0, 5.6, 0.7, 0.3);
	// Lanterns along the path, floating by themselves
	lantern(place, -3.0, -1.4, 0, 1.3);
	lantern(place, 1.6, -1.6, 0, 1.4);
	lantern(place, 1.2, 2.0, 0, 1.25);
	lantern(place, -0.6, 5.0, 0, 1.35);
	const free = (x, z) => !(x > -6.4 && x < -0.9 && z > 0.6 && z < 4.2) && !(z > -5.2 && z < -1.4 && x < 7.8) && !(x > -1.3 && x < 1.6 && z > -2.6 && z < 6.6)
		&& !(x > 2.2 && x < 7.2 && z > 1.0 && z < 4.8) && !(x > -2.6 && x < -0.6 && z > -1.2 && z < 0.2) && !(x > 5.4 && x < 8 && z > 4.6);
	scatter(place, -8.5, -1.4, 8.5, 7, 140, free);
	wisteria(place, 7.8, 0.8, 2.2, 0, -0.3);
	const h = hero(THREE, S);
	h.pose({ row: 2, column: 1 });
	add(place, h.root, 0.35, 0.06, 3.6);

	// ------------------------------------------------------------------ the city : a hill wound by one street
	// The city of the painters, their capital : a round hill, its street climbing it in a spiral, three turns, houses on its
	// outer side, lanterns ; at the top the Grand Atelier under its glass roof ; at the foot a ring of ink canals with arched
	// bridges at the four gates, wisteria and willows on their banks ; frames standing on the terraces, stones floating
	const cityAt = [260, 0, 0];
	const city = new THREE.Group();
	city.position.set(...cityAt);
	root.add(city);
	{
		ground(city, 160, 160, C.grass);
		const cr = S.random(9);
		// The hill : stacked rings of ground, each a little higher, faced with pale stone
		const tiers = [[0, 16], [1.8, 13], [3.6, 10], [5.4, 7], [7.2, 4.2]];
		tiers.forEach(([y, r], i) => {
			if (i === 0) return;
			const wall = add(city, mesh(new THREE.CylinderGeometry(r, r + 0.15, y - tiers[i - 1][0] + 0.02, 48, 1, true), C.stoneLight, { steps: 3, pattern: "brick", scale: 3, side: THREE.DoubleSide }), 0, (y + tiers[i - 1][0]) / 2, 0);
			wall.userData.noShadow = false;
			const top = flat(city, poly(Array.from({ length: 64 }, (_, k) => [Math.cos((k / 64) * Math.PI * 2) * r, Math.sin((k / 64) * Math.PI * 2) * r])), mat(i % 2 ? C.grass : C.grassLight, { pattern: "grass", scale: 2 }), y + 0.01);
			top.userData.noShadow = false;
		});
		// The street : a band of flagstones along each tier (its outer edge), ramps between them (the spiral)
		tiers.forEach(([y, r], i) => {
			if (i === 0 || i === tiers.length - 1) return;
			const inner = tiers[i + 1][1];
			const mid = (r + inner) / 2;
			const band = new THREE.Shape(Array.from({ length: 64 }, (_, k) => new THREE.Vector2(Math.cos((k / 64) * Math.PI * 2) * (mid + 0.55), Math.sin((k / 64) * Math.PI * 2) * (mid + 0.55))));
			band.holes.push(new THREE.Path(Array.from({ length: 64 }, (_, k) => new THREE.Vector2(Math.cos(-(k / 64) * Math.PI * 2) * (mid - 0.55), Math.sin(-(k / 64) * Math.PI * 2) * (mid - 0.55)))));
			flat(city, band, mat(C.paper, { pattern: "cobble", scale: 3 }), y + 0.02);
			// Its ramp up to the next tier, turning
			const a = 0.8 + i * 2.1;
			const ramp = add(city, mesh(new THREE.BoxGeometry(1.3, 0.1, 4.0), C.paperDeep, { steps: 3 }), Math.cos(a) * (inner + 0.2), y + 0.9, Math.sin(a) * (inner + 0.2));
			ramp.rotation.y = -a;
			ramp.rotation.x = 0.5;
			// Houses on the tier, facing out, a gap at the ramp ; lanterns between them
			const n = Math.round(mid * 1.15);
			for (let k = 0; k < n; k++) {
				const b = (k / n) * Math.PI * 2;
				const off = Math.abs(((b - a + Math.PI * 3) % (Math.PI * 2)) - Math.PI);
				if (off < 0.45) continue;
				const rr = (r + mid) / 2 + 0.25;
				const hs = house(city, Math.cos(b) * (inner + 0.95), Math.sin(b) * (inner + 0.95), 1.7 + cr() * 0.5, 1.4, cr() < 0.3, Math.PI / 2 - b);
				hs.position.y = y;
				hs.scale.setScalar(0.62);
				if (k % 2 === 0) lantern(city, Math.cos(b + 0.12) * rr, Math.sin(b + 0.12) * rr, y, 1.0);
			}
			// Wisteria on the tier's edge, now and then
			for (let k = 0; k < 4; k++) {
				const b = cr() * Math.PI * 2;
				const tw = wisteria(city, Math.cos(b) * (r - 0.4), Math.sin(b) * (r - 0.4), 1.6, y, 0.1);
				tw.scale.setScalar(0.7);
			}
		});
		// The Grand Atelier at the top
		atelier(city, 0, -0.3, 0.62, 7.2);
		lantern(city, -1.6, 1.6, 7.2, 1.1);
		lantern(city, 1.6, 1.6, 7.2, 1.1);
		// The foot : the ring of ink canals, the bridges at the four gates, houses outside
		const ring = (r, w) => {
			const s = new THREE.Shape(Array.from({ length: 96 }, (_, k) => new THREE.Vector2(Math.cos((k / 96) * Math.PI * 2) * (r + w / 2), Math.sin((k / 96) * Math.PI * 2) * (r + w / 2))));
			s.holes.push(new THREE.Path(Array.from({ length: 96 }, (_, k) => new THREE.Vector2(Math.cos(-(k / 96) * Math.PI * 2) * (r - w / 2), Math.sin(-(k / 96) * Math.PI * 2) * (r - w / 2)))));
			return s;
		};
		flat(city, ring(17.2, 2.2), mat(C.stoneLight), 0.006);
		flat(city, ring(17.2, 1.6), mat(C.ink, { flat: true }), 0.012);
		flat(city, ring(16.9, 0.3), mat(C.inkSheen, { flat: true }), 0.014);
		for (let k = 0; k < 4; k++) {
			const a = Math.PI / 4 + (k / 4) * Math.PI * 2;
			const b = bridge(city, Math.cos(a) * 17.2, Math.sin(a) * 17.2, 2.8, 1.4);
			b.rotation.y = Math.PI / 2 - a;
			// The gate : a great frame over the road
			frame(city, Math.cos(a) * 15.6, Math.sin(a) * 15.6, 2.2, 2.6, Math.PI / 2 - a);
			flagPath(city, [[Math.cos(a) * 15.4, Math.sin(a) * 15.4], [Math.cos(a) * 13.4, Math.sin(a) * 13.4]], 1.2);
			flagPath(city, [[Math.cos(a) * 19.0, Math.sin(a) * 19.0], [Math.cos(a) * 26.0, Math.sin(a) * 26.0]], 1.2);
		}
		// The first tier : its plaza at the south gate (the healing centre, the market : two big houses), the gardens
		for (let k = 0; k < 26; k++) {
			const b = cr() * Math.PI * 2, rr = 13.8 + cr() * 1.6;
			const off = Math.min(...[0, 1, 2, 3].map((q) => Math.abs(((b - Math.PI / 4 - q * Math.PI / 2 + Math.PI * 3) % (Math.PI * 2)) - Math.PI)));
			if (off < 0.18) continue;
			const kk = cr();
			if (kk < 0.4) house(city, Math.cos(b) * rr, Math.sin(b) * rr, 2.0, 1.5, kk < 0.12, Math.PI / 2 - b).scale.setScalar(0.7);
			else if (kk < 0.6) wisteria(city, Math.cos(b) * rr, Math.sin(b) * rr, 2.0).scale.setScalar(0.8);
			else if (kk < 0.75) floating(city, Math.cos(b) * rr, Math.sin(b) * rr, 1.4, 0.6);
			else lavender(city, Math.cos(b) * rr, Math.sin(b) * rr, 1.6);
		}
		// Outside the canals : willows, reeds, frames in the fields
		for (let k = 0; k < 40; k++) {
			const b = cr() * Math.PI * 2, rr = 19.5 + cr() * 8;
			const off = Math.min(...[0, 1, 2, 3].map((q) => Math.abs(((b - Math.PI / 4 - q * Math.PI / 2 + Math.PI * 3) % (Math.PI * 2)) - Math.PI)));
			if (off < 0.12) continue;
			const kk = cr();
			if (kk < 0.3) willow(city, Math.cos(b) * rr, Math.sin(b) * rr, 2.6);
			else if (kk < 0.6) reeds(city, Math.cos(b) * rr, Math.sin(b) * rr, 8, 1.2);
			else if (kk < 0.75) wisteria(city, Math.cos(b) * rr, Math.sin(b) * rr, 2.4);
			else if (kk < 0.82) frame(city, Math.cos(b) * rr, Math.sin(b) * rr, 1.4, 1.8, cr() * 3);
			else grassTuft(city, Math.cos(b) * rr, Math.sin(b) * rr, 1.4);
		}
	}

	// ------------------------------------------------------------------ the plates, far away
	const plates = new THREE.Group();
	plates.position.set(120, 0, 0);
	root.add(plates);
	const plate = (x, z, w, d) => {
		const g = new THREE.Group();
		g.position.set(x, 0, z);
		ground(g, w + 6, d + 6, C.grass);
		plates.add(g);
		return g;
	};
	{
		// The grounds : the three lilacs, the flagstones, a plaza, the ink
		const g = plate(0, 0, 10, 4);
		patch(g, -4.0, 0, 0.9, 1.4, C.grassDeep);
		patch(g, -2.2, 0, 0.9, 1.4, C.grassLight);
		patch(g, -0.4, 0, 0.9, 1.4, C.moss);
		flagPath(g, [[1.0, -1.4], [1.0, 1.4]], 0.95);
		plaza(g, 2.0, -1.4, 3.4, 1.4, 0.46);
		inkPond(g, 4.4, 0, 0.6, 1.2);
	}
	{
		// The plants : wisteria, willow, reeds with brush tips, lavender, glowing mushrooms
		const g = plate(0, 6, 12, 5);
		wisteria(g, -4.4, 0.3, 2.4);
		willow(g, -1.4, 0.3, 2.4);
		reeds(g, 0.8, 0.6, 8, 1.1);
		lavender(g, 2.2, 0.6, 1.3);
		shroom(g, 3.4, 0.6, 1.3);
		grassTuft(g, 4.4, 0.6, 1.2);
	}
	{
		// The mystical : the floating stones, a frame in the field, the lanterns, the shrine
		const g = plate(0, 13, 12, 5);
		floating(g, -4.4, 0.4, 1.4, 0.5);
		floating(g, -3.4, 1.0, 0.8, 0.3);
		frame(g, -1.4, 0.4, 1.4, 1.8);
		lantern(g, 0.6, 0.6, 0, 1.3);
		lantern(g, 1.4, 0.2, 0, 1.5, C.glowViolet);
		shrine(g, 3.6, 0.2);
	}
	{
		// The buildings : a house, the tall one, the mill, the yard of the painters
		const g = plate(0, 21, 15, 7);
		house(g, -5.4, -0.6, 2.4, 1.8);
		house(g, -1.8, -0.8, 2.4, 2.0, true);
		mill(g, 2.0, -1.2, 2.6);
		easel(g, 4.6, 0.8, -0.2, 0, 1);
		canvasLine(g, 4.0, -1.6, 6.6, -1.2);
		jars(g, 6.0, 1.0, 3);
	}
	{
		// The Grand Atelier alone
		const g = plate(0, 30, 10, 7);
		atelier(g, 0, -0.6, 1);
		lantern(g, -2.4, 2.0, 0, 1.3);
		lantern(g, 2.4, 2.0, 0, 1.3);
		wisteria(g, -4.2, 0.6, 2.4);
		wisteria(g, 4.2, 0.6, 2.4, 0, -0.3);
	}

	S.ink(root);

	const views = [
		{ name: "map", size: [16 * 48, 12 * 48], oblique: OBLIQUE, target: [-0.2, -0.6], key: false, background: C.grass, ink: 1.6, wash: 0.5, supersample: 3, shadows: 16, shadowCenter: [0, 0, 0] },
		{ name: "diorama", size: [960, 600], perspective: true, fov: 34, target: [-0.4, 0.8, -0.8], elevation: 26, yaw: 20, distance: 21, background: "#e8def0", ink: 1.7, wash: 0.5, supersample: 3, shadows: 16, shadowCenter: [0, 0, 0] },
		{ name: "city", size: [1200, 800], perspective: true, fov: 34, target: [cityAt[0], 3.2, 2], elevation: 28, yaw: 18, distance: 46, background: "#e8def0", ink: 1.7, wash: 0.5, supersample: 3, shadows: 30, shadowCenter: [cityAt[0], 0, 0] },
		{ name: "city_plan", size: [900, 900], perspective: true, fov: 30, target: [cityAt[0], 0, 0], elevation: 89, yaw: 0, distance: 82, background: "#e8def0", ink: 1.5, wash: 0.45, supersample: 2, shadows: 30, shadowCenter: [cityAt[0], 0, 0] },
	];
	const plateView = (name, cx, cz, w, hgt) => views.push({ name, size: [w, hgt], oblique: OBLIQUE, target: [120 + cx, cz], key: false, background: C.grass, ink: 1.5, wash: 0.45, supersample: 3, shadows: 10, shadowCenter: [120 + cx, 0, cz] });
	plateView("plate_grounds", 0, -0.4, 10 * 48, 5 * 48);
	plateView("plate_plants", 0, 5.0, 12 * 48, 6 * 48);
	plateView("plate_mystic", 0, 12.2, 12 * 48, 6 * 48);
	plateView("plate_buildings", 0, 19.8, 15 * 48, 8 * 48);
	plateView("plate_atelier", 0, 28.6, 10 * 48, 8 * 48);
	return { root, views };
}
