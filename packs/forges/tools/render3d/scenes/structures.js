// The structures of the Forges (their capital : Data/World/cities/forges.miniska ; their villages : Data/World/villages/forge.miniska ;
// their [Structure forge_*] in Data/World/biomes.ini), rendered into Resources/Worldgen/structures/<name>.png of this pack by
// tools/worldgen/city.sh packs/forges : 48 px a block, on the colour key (190 151 255), in the projection of the map (as
// scenes/tiles_village.js : the ground from above, the heights up the screen).
// A structure is w x h blocks : its last rows its walls, its first row over the player ; its door in the column door= of its last row.
// The pieces are those of the approved design of the land (scenes/proposal_forges.js : its kit) : rust stone, basalt in hexagonal
// columns, round doors banded with iron, roofs of copper gone green, chimneys that smoke, the glow of the forges.
//   node tools/render3d/render.mjs ../pack/forges/scenes/structures --option brush=1 --out <dir>
// (Append a new structure at the end : the dice are shared, a structure added before the others changes their pictures.)
import { build as forges } from "./proposal_forges.js";

const OBLIQUE = 0.8;
const U = 48;

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const { kit: F } = forges(THREE, S, { ...options, kit: 1 });
	const { C, add, mesh, block, plain, rand } = F;
	const groups = {};
	const views = [];
	// A structure : its group drawn with "make" (the ground (0, 0) the middle of its front), its view
	const structure = (name, w, h, make) => {
		const g = new THREE.Group();
		g.visible = false;
		root.add(g);
		make(g);
		S.ink(g);
		groups[name] = g;
		const height = h * U, py0 = height - 3;
		views.push({ name: `structure_${name}`, size: [w * U, height], oblique: OBLIQUE, target: [0, -(py0 - height / 2) / U], key: true, ink: 1.2, wash: 0.4,
			supersample: 4, part: name, shadows: 4, shadowCenter: [0, 1.5, -0.6] });
	};
	// (The middle of the column c of a structure w wide, from its middle)
	const column = (w, c) => c + 0.5 - w / 2;
	const scaled = (parent, x, z, scale, make) => {
		const g = new THREE.Group();
		g.position.set(x, 0, z);
		g.scale.setScalar(scale);
		parent.add(g);
		make(g);
		return g;
	};

	// ------------------------------------------------------------------ the pieces of their buildings
	// A round door banded with iron in its frame of cut stones, its foot at (x, z) on a face toward +z ; "s" its size
	const roundDoor = (parent, x, z, s = 1, y0 = 0) => {
		const g = new THREE.Group();
		g.position.set(x, y0, z);
		g.scale.setScalar(s);
		parent.add(g);
		const n = 7;
		for (let i = 0; i < n; i++) {
			const a = Math.PI * (i / (n - 1));
			const st = S.box(0.22, 0.17, 0.12, i % 2 ? C.earthLight : C.basaltLight, 0.15, { steps: 3 });
			st.position.set(Math.cos(a) * 0.4, 0.42 + Math.sin(a) * 0.4, 0.02);
			st.rotation.z = a - Math.PI / 2;
			g.add(st);
		}
		block(g, [-0.52, 0, -0.04], [-0.3, 0.44, 0.08], C.basaltLight, 0.12);
		block(g, [0.3, 0, -0.04], [0.52, 0.44, 0.08], C.basaltLight, 0.12);
		const door = new THREE.Shape();
		door.moveTo(-0.3, 0);
		door.lineTo(-0.3, 0.42);
		door.absarc(0, 0.42, 0.3, Math.PI, 0, true);
		door.lineTo(0.3, 0);
		door.lineTo(-0.3, 0);
		add(g, mesh(new THREE.ExtrudeGeometry(door, { depth: 0.04, bevelEnabled: false }), C.door, { pattern: "planks", scale: 0.4 }), 0, 0, 0.0).userData.noShadow = true;
		for (const y of [0.18, 0.5]) block(g, [-0.29, y - 0.025, 0.03], [0.29, y + 0.025, 0.05], C.iron, 0.3);
		add(g, mesh(new THREE.TorusGeometry(0.045, 0.012, 5, 12), C.brass, { steps: 3 }), 0.14, 0.34, 0.05);
		return g;
	};
	// A round window, lit, in its ring of stone
	const roundWindow = (parent, x, y, z, r = 0.14) => {
		add(parent, mesh(new THREE.TorusGeometry(r, r * 0.32, 6, 14), C.basaltLight, { steps: 3 }), x, y, z);
		plain(add(parent, mesh(new THREE.CircleGeometry(r * 0.9, 14), C.window, { flat: true }), x, y, z - 0.01));
		block(parent, [x - r, y - 0.015, z - 0.005], [x + r, y + 0.015, z + 0.01], C.iron, 0.3);
	};
	// A chimney of stacked stones, its smoke
	const chimney = (parent, x, y, z, n = 4, smoke = 3) => {
		for (let k = 0; k < n; k++) block(parent, [x - 0.17 + k * 0.01, y + k * 0.18, z - 0.17], [x + 0.17 - k * 0.01, y + (k + 1) * 0.18 - 0.02, z + 0.17], k % 2 ? C.basalt : C.earthDeep, 0.15);
		F.steam(parent, x, y + n * 0.18 + 0.3, z, smoke, C.smoke, 0.14);
	};
	// (the copper of the roofs, gone green : the metal of a folk of smiths ; two tones for the rows of its plates)
	const COPPER = ["#3f8f80", "#2e6e66"];
	// A roof of copper plates in two slopes along x, over a body w x d whose walls are hWall high (its front at z) : a low gable, an overhang, a ridge
	const roof = (parent, x, z, w, d, hWall, rise = 0.5, color = C.basaltDeep) => {
		const hd = d / 2 + 0.16;
		const tri = new THREE.Shape([new THREE.Vector2(-hd, 0), new THREE.Vector2(hd, 0), new THREE.Vector2(0, rise)]);
		const geometry = new THREE.ExtrudeGeometry(tri, { depth: w + 0.24, bevelEnabled: false });
		geometry.translate(0, 0, -(w + 0.24) / 2);
		const m = add(parent, mesh(geometry, C.joint, { steps: 3 }), x, hWall, z - d / 2);
		m.rotation.y = Math.PI / 2;
		m.userData.noInk = true;
		// (its plates : rows along each slope, overlapping, two tones)
		const slope = Math.atan2(rise, hd), length = Math.hypot(rise, hd), n = Math.max(2, Math.round(length / 0.2));
		for (const side of [1, -1]) {
			for (let k = 0; k < n; k++) {
				const t = (k + 0.5) / n;
				const row = S.box(w + 0.24 - (k % 2) * 0.04, 0.05, length / n + 0.06, k % 2 ? COPPER[1] : COPPER[0], 0.25, { steps: 3 });
				row.position.set(x, hWall + rise * t + 0.03, z - d / 2 + side * hd * (1 - t));
				row.rotation.x = side * slope;
				parent.add(row);
			}
		}
		// (its eaves : a thin edge of basalt along the front)
		block(parent, [x - w / 2 - 0.12, hWall - 0.04, z + 0.1], [x + w / 2 + 0.12, hWall + 0.02, z + 0.18], C.basalt, 0.3);
		block(parent, [x - w / 2 - 0.14, hWall + rise - 0.01, z - d / 2 - 0.06], [x + w / 2 + 0.14, hWall + rise + 0.08, z - d / 2 + 0.06], C.brass, 0.3);
		return m;
	};
	// A house of the Forges : a plinth of basalt, walls of rust stone, a column of basalt at each corner, a band under the roof ; its
	// front at z, "door" the x of its door (null : none), a window
	const house = (parent, x, z, w, d, hWall, door, windowX = null) => {
		block(parent, [x - w / 2 - 0.06, 0, z - d - 0.06], [x + w / 2 + 0.06, 0.14, z + 0.06], C.basalt, 0.1);
		block(parent, [x - w / 2, 0.14, z - d], [x + w / 2, hWall, z], C.earthDeep, 0.04, { pattern: "brick", scale: 0.45 });
		for (const cx of [x - w / 2, x + w / 2]) for (const cz of [z, z - d]) F.column(parent, cx, cz, hWall + 0.04, 0.13);
		block(parent, [x - w / 2 - 0.03, hWall - 0.14, z - d - 0.03], [x + w / 2 + 0.03, hWall, z + 0.03], C.basaltLight, 0.12);
		if (door !== null) roundDoor(parent, door, z + 0.01, 1, 0.14);
		if (windowX !== null) roundWindow(parent, windowX, hWall * 0.6, z + 0.02);
	};
	// A sign on its post of iron : a disc and its emblem (heal : a cross ; shop : an anvil)
	const sign = (parent, x, z, disc, kindOf) => {
		block(parent, [x - 0.05, 0, z - 0.05], [x + 0.05, 1.0, z + 0.05], C.iron, 0.3);
		add(parent, mesh(new THREE.CylinderGeometry(0.27, 0.27, 0.07, 6), disc, { steps: 3 }), x, 1.12, z + 0.02).rotation.x = Math.PI / 2;
		add(parent, mesh(new THREE.TorusGeometry(0.27, 0.035, 4, 6), C.ironLight, { steps: 3 }), x, 1.12, z + 0.06).rotation.z = Math.PI / 6;
		if (kindOf === "heal") {
			for (const r of [0, Math.PI / 2]) add(parent, S.box(0.09, 0.3, 0.02, "#ffffff", 0.3, { flat: true }), x, 1.12, z + 0.08).rotation.z = r;
		} else {
			block(parent, [x - 0.13, 1.12, z + 0.06], [x + 0.11, 1.18, z + 0.09], C.ironLight, 0.2);
			block(parent, [x - 0.05, 1.03, z + 0.06], [x + 0.05, 1.12, z + 0.09], C.ironLight, 0.2);
			block(parent, [x - 0.1, 1.0, z + 0.06], [x + 0.1, 1.04, z + 0.09], C.ironLight, 0.2);
		}
	};
	// An anvil on its block of basalt, a hammer and a glowing bar on it
	const anvil = (parent, x, z) => {
		F.column(parent, x, z, 0.42, 0.2);
		block(parent, [x - 0.12, 0.42, z - 0.08], [x + 0.12, 0.52, z + 0.08], C.iron, 0.2);
		block(parent, [x - 0.26, 0.52, z - 0.12], [x + 0.2, 0.64, z + 0.12], C.ironLight, 0.2);
		const horn = mesh(new THREE.ConeGeometry(0.1, 0.3, 8), C.ironLight, { steps: 3 });
		horn.rotation.z = Math.PI / 2;
		add(parent, horn, x + 0.33, 0.59, z);
		block(parent, [x - 0.2, 0.65, z - 0.02], [x + 0.08, 0.69, z + 0.02], C.wood, 0.3);
		block(parent, [x - 0.24, 0.64, z - 0.05], [x - 0.15, 0.74, z + 0.05], C.iron, 0.2);
		plain(block(parent, [x - 0.05, 0.645, z + 0.05], [x + 0.25, 0.675, z + 0.08], C.lava, 0.3, { flat: true }));
	};
	// A beacon : a tall column of basalt, a bowl of iron on it, its fire
	const beacon = (parent, x, z, h = 1.2) => {
		F.column(parent, x, z, h, 0.2);
		add(parent, mesh(new THREE.CylinderGeometry(0.26, 0.14, 0.16, 6), C.iron, { steps: 3 }), x, h + 0.08, z);
		plain(add(parent, mesh(new THREE.ConeGeometry(0.17, 0.36, 7), C.lava, { flat: true }), x, h + 0.33, z));
		plain(add(parent, mesh(new THREE.ConeGeometry(0.09, 0.22, 7), C.lavaCore, { flat: true }), x, h + 0.28, z + 0.06));
	};

	// ------------------------------------------------------------------ the buildings
	// The house (3 x 4, the column 1) : rust stone, its round door, a window, a roof of copper, a chimney ; a big one (4 x 5, the column 2)
	structure("forge_house", 3, 4, (g) => {
		const z = -0.45;
		house(g, 0, z, 2.4, 1.6, 1.05, column(3, 1), 0.8);
		roof(g, 0, z, 2.4, 1.6, 1.05, 0.5);
		chimney(g, -0.75, 1.2, z - 1.05, 3, 2);
	});
	structure("forge_house_big", 4, 5, (g) => {
		const z = -0.5;
		house(g, 0, z, 3.3, 2.0, 1.25, column(4, 2), -0.95);
		roundWindow(g, 1.15, 0.75, z + 0.02);
		roof(g, 0, z, 3.3, 2.0, 1.25, 0.62);
		chimney(g, 1.05, 1.5, z - 1.3, 4, 3);
		chimney(g, -1.1, 1.45, z - 1.2, 3, 0);
	});
	// The smithy (4 x 4, the column 1) : a house, its open forge on its side under a hood of iron, an anvil before it
	structure("forge_smithy", 4, 4, (g) => {
		const z = -0.45;
		house(g, -0.55, z, 2.5, 1.6, 1.05, column(4, 1), null);
		roof(g, -0.55, z, 2.5, 1.6, 1.05, 0.5);
		chimney(g, -1.25, 1.2, z - 1.0, 3, 2);
		// (the forge : a hearth of basalt glowing, its hood and its pipe)
		const hx = 1.35, hz = z - 0.75;
		block(g, [hx - 0.42, 0, hz - 0.4], [hx + 0.42, 0.5, hz + 0.4], C.basalt, 0.1);
		plain(add(g, mesh(new THREE.BoxGeometry(0.6, 0.04, 0.5), C.lava, { flat: true }), hx, 0.52, hz));
		plain(add(g, mesh(new THREE.BoxGeometry(0.32, 0.05, 0.24), C.lavaCore, { flat: true }), hx, 0.53, hz));
		for (const [px, pz] of [[-0.38, 0.36], [0.38, 0.36]]) add(g, mesh(new THREE.CylinderGeometry(0.03, 0.03, 0.8, 6), C.iron, { steps: 3 }), hx + px, 0.9, hz + pz);
		add(g, mesh(new THREE.CylinderGeometry(0.2, 0.55, 0.36, 4), C.ironLight, { steps: 3 }), hx, 1.42, hz).rotation.y = Math.PI / 4;
		add(g, mesh(new THREE.CylinderGeometry(0.1, 0.1, 0.6, 8), C.iron, { steps: 3 }), hx, 1.88, hz);
		F.steam(g, hx, 2.35, hz, 2, C.smoke, 0.14);
		anvil(g, hx - 0.1, z + 0.15);
	});
	// The healing centre (5 x 5, the column 2) : a long house of rust stone, two chimneys, its round door between two windows ; its sign a
	// white cross on red
	structure("forge_centre", 5, 5, (g) => {
		const z = -0.55;
		house(g, 0, z, 4.0, 2.1, 1.3, column(5, 2), -1.25);
		roundWindow(g, 1.25, 0.8, z + 0.02);
		roof(g, 0, z, 4.0, 2.1, 1.3, 0.62);
		chimney(g, -1.45, 1.55, z - 1.4, 3, 2);
		chimney(g, 1.45, 1.55, z - 1.4, 3, 2);
		sign(g, 2.25, -0.25, "#c8402c", "heal");
	});
	// The shop (4 x 4, the column 2) : a stall under a roof of copper on posts of iron, its counter of basalt, ingots and tools on it ; behind it
	// the shop's wall, its door ; its sign an anvil
	structure("forge_shop", 4, 4, (g) => {
		const z = -0.45;
		house(g, 0, z - 0.9, 3.0, 1.1, 1.15, column(4, 2), null);
		roof(g, 0, z - 0.9, 3.0, 1.1, 1.15, 0.42);
		roundDoor(g, column(4, 2), z - 0.89, 1, 0.14);
		// (the stall before it : posts, a lean-to of copper, the counter)
		for (const x of [-1.4, 1.4]) block(g, [x - 0.05, 0, z - 0.05], [x + 0.05, 1.0, z + 0.05], C.iron, 0.3);
		const lean = add(g, S.box(3.1, 0.08, 1.0, COPPER[0], 0.2, { steps: 3 }), 0, 1.02, z - 0.42);
		lean.rotation.x = 0.28;
		block(g, [-1.35, 0, z - 0.35], [-0.45, 0.5, z - 0.05], C.basaltLight, 0.1);
		block(g, [0.45, 0, z - 0.35], [1.35, 0.5, z - 0.05], C.basaltLight, 0.1);
		for (let i = 0; i < 3; i++) block(g, [-1.25 + i * 0.27, 0.5, z - 0.28], [-1.05 + i * 0.27, 0.58, z - 0.14], C.brass, 0.2);
		for (let i = 0; i < 3; i++) block(g, [0.55 + i * 0.27, 0.5, z - 0.28], [0.7 + i * 0.27, 0.56, z - 0.12], C.ironLight, 0.2);
		sign(g, 1.75, -0.2, C.basaltDeep, "shop");
	});
	// The Great Forge at the top of the city (7 x 6, the column 3 : the middle) : a hall of basalt over a row of columns, its great round
	// door, the glow of its furnace above it, two chimneys that smoke, a beacon on each side
	structure("forge_temple", 7, 6, (g0) => {
		const g = new THREE.Group();
		g.scale.setScalar(0.86);
		g0.add(g);
		const z = -0.75;
		// (its base : steps of basalt, columns along its front)
		block(g, [-3.0, 0, z - 3.2], [3.0, 0.3, z + 0.35], C.basalt, 0.06);
		for (let k = 0; k < 3; k++) block(g, [-0.75 + k * 0.05, 0, z + 0.35 + k * 0.15], [0.75 - k * 0.05, 0.3 - k * 0.1, z + 0.5 + k * 0.15], k % 2 ? C.basalt : C.basaltLight, 0.12);
		const g2 = new THREE.Group();
		g2.position.y = 0.3;
		g.add(g2);
		block(g2, [-2.6, 0, z - 3.0], [2.6, 2.0, z], C.basaltDeep, 0.03);
		for (let x = -2.45; x <= 2.46; x += 0.42) if (Math.abs(x) > 0.85) F.column(g2, x, z + 0.04, 1.85 + ((Math.round(x * 10) % 3) * 0.05), 0.2);
		block(g2, [-2.7, 1.9, z - 3.1], [2.7, 2.18, z + 0.18], C.basaltLight, 0.08);
		block(g2, [-2.4, 2.18, z - 2.8], [2.4, 2.5, z - 0.1], C.earthDeep, 0.06, { pattern: "brick", scale: 0.45 });
		// (the glow of the furnace : a slit of fire across its upper wall, bars of iron over it)
		plain(block(g2, [-1.8, 2.26, z - 0.12], [1.8, 2.4, z - 0.06], C.lava, 0.3, { flat: true }));
		for (let x = -1.7; x <= 1.71; x += 0.34) block(g2, [x - 0.025, 2.24, z - 0.07], [x + 0.025, 2.42, z - 0.03], C.iron, 0.3);
		roof(g2, 0, z - 0.05, 4.9, 2.8, 2.5, 0.8);
		roundDoor(g2, 0, z + 0.01, 1.7, 0);
		// (two chimneys at its back, hexagonal, their smoke)
		for (const sx of [-1.6, 1.6]) {
			add(g2, mesh(new THREE.CylinderGeometry(0.42, 0.5, 2.0, 6), C.basalt, { steps: 3 }), sx, 3.3, z - 2.0).rotation.y = Math.PI / 6;
			add(g2, mesh(new THREE.CylinderGeometry(0.5, 0.5, 0.14, 6), C.basaltLight, { steps: 3 }), sx, 4.32, z - 2.0).rotation.y = Math.PI / 6;
			plain(add(g2, mesh(new THREE.CylinderGeometry(0.36, 0.36, 0.02, 6), C.lava, { flat: true }), sx, 4.4, z - 2.0));
			F.steam(g2, sx, 4.75, z - 2.0, 3, C.smoke, 0.18);
		}
		for (const s of [-1, 1]) beacon(g, s * 3.05, -0.4, 1.0);
	});

	// ------------------------------------------------------------------ the pieces (door=-)
	// The lights of the streets (City.lamp) : the torch of the roads, a cage of iron on its post
	structure("forge_torch", 1, 2, (g) => {
		F.torch(g, 0, -0.45);
	});
	// A beacon (1 x 3 : the pieces of the plazas)
	structure("forge_beacon", 1, 3, (g) => {
		beacon(g, 0, -0.6, 1.5);
	});
	// The basin of lava (3 x 2 : the main plaza, as a fountain) : lava in a rim of basalt, crust at its edges, steam
	structure("forge_basin", 3, 2, (g) => {
		F.basin(g, 0, -0.85, 1.05, 0.5);
	});
	// The open hearth (3 x 3 : a plaza) : a hearth under its hood, the anvil, the bellows, the barrel, the rack of tools
	structure("forge_hearth", 3, 3, (g) => {
		scaled(g, 0, -1.25, 0.72, (h) => F.smithy(h, 0, 0));
	});
	// An anvil (1 x 2)
	structure("forge_anvil", 1, 2, (g) => {
		anvil(g, -0.05, -0.5);
	});

	// ------------------------------------------------------------------ the ruins (a region hook : Data/World/regions/ruins_forges.miniska)
	// What is left of the old smiths, their fires gone out : a furnace gone cold, its top fallen, a breach in its side (3 x 4) ; a gate of two
	// pillars of basalt, its lintel cracked, a hammer carved on it (3 x 3) ; a great anvil half sunk in the ground (2 x 2) ; a crucible tipped
	// over, its slag spilled and set as obsidian (2 x 2) ; a row of columns broken, one fallen (3 x 2) ; a pillar broken (1 x 2). No glow : ash,
	// rust, dry grass
	const SCORCH = "#5a4a4a";
	// A column of basalt lying in the grass, along the angle "a"
	const fallenColumn = (parent, x, z, length, a, r = 0.2) => {
		const c = add(parent, mesh(new THREE.CylinderGeometry(r, r, length, 6), C.basalt, { steps: 3 }), x, r * 0.85, z);
		c.rotation.set(0, a, Math.PI / 2);
		return c;
	};
	const dry = (parent, points) => { for (const [x, z, s] of points) F.grassTuft(parent, x, z, s); };
	structure("forge_ruin_furnace", 3, 4, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -1.1);
		g.add(h);
		// (its stack : rings of cut stones narrowing up, the upper ones gone on one side)
		const rings = 6;
		for (let k = 0; k < rings; k++) {
			const r = 1.0 - k * 0.1, y = k * 0.36;
			for (let i = 0; i < 10; i++) {
				const a = (i / 10) * Math.PI * 2;
				// (the breach in its front, the stones fallen from its top on the right)
				if (k < 3 && (i === 2 || i === 3)) continue;
				if (k >= rings - 2 && i >= 6) continue;
				if (k === rings - 1 && i < 2) continue;
				const st = S.box(0.62 * r, 0.32, 0.3, (k + i) % 3 ? C.earthDeep : C.basalt, 0.12, { steps: 3 });
				st.position.set(Math.cos(a) * r, y + 0.16, Math.sin(a) * r);
				st.rotation.y = -a + Math.PI / 2;
				h.add(st);
			}
		}
		// (inside : the cold hearth, ash and a crust where the fire was)
		plain(add(h, mesh(new THREE.CylinderGeometry(0.75, 0.75, 0.04, 14), C.crust, { steps: 3 }), 0, 0.03, 0));
		plain(add(h, mesh(new THREE.CylinderGeometry(0.45, 0.45, 0.05, 12), C.ash, { pattern: "dirt" }), 0.1, 0.05, 0.1));
		// (the stones fallen, a heap down its right side and before the breach)
		for (const [x, z, s] of [[1.35, 0.4, 0.32], [1.6, -0.3, 0.26], [1.1, 0.95, 0.22], [0.5, 1.25, 0.2], [1.8, 0.6, 0.18]]) {
			const b = add(h, S.box(s * 1.6, s, s, rand() < 0.5 ? C.earthDeep : C.basalt, 0.15, { steps: 3 }), x, s / 2, z);
			b.rotation.set(rand() * 0.6, rand() * 3, rand() * 0.5);
		}
		F.scree(h, 1.1, 0.6, 0.9, 0.7, 14);
		F.patch(h, 0.2, 0.9, 1.1, 0.5, SCORCH);
		dry(h, [[-1.25, 0.7, 0.6], [-0.9, 1.25, 0.5], [1.2, -0.9, 0.5]]);
	});
	structure("forge_ruin_gate", 3, 3, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.55);
		g.add(h);
		// (two pillars of stacked hexagons, the left one shorter : broken)
		for (const [x, n] of [[-0.95, 5], [0.95, 6]]) {
			for (let k = 0; k < n; k++) {
				const d = add(h, mesh(new THREE.CylinderGeometry(0.34 - k * 0.01, 0.35 - k * 0.01, 0.4, 6), k % 2 ? C.basaltLight : C.basalt, { steps: 3 }), x, k * 0.42 + 0.2, 0);
				d.rotation.y = Math.PI / 6 + k * 0.05;
			}
		}
		// (the lintel, cracked in two : one half on its pillar, the other slipped down onto the shorter one)
		block(h, [-0.1, 2.5, -0.3], [1.35, 2.82, 0.3], C.earthDeep, 0.08, { pattern: "brick", scale: 0.45 });
		const half = block(h, [-1.3, 2.2, -0.3], [-0.12, 2.5, 0.3], C.earthDeep, 0.08, { pattern: "brick", scale: 0.45 });
		half.rotation.z = -0.22;
		// (the hammer carved on its face, worn)
		S.ink(block(h, [0.25, 2.62, 0.3], [0.95, 2.7, 0.33], C.basaltDeep, 0.3), 0.4);
		S.ink(block(h, [0.25, 2.56, 0.3], [0.42, 2.78, 0.34], C.basaltDeep, 0.3), 0.4);
		fallenColumn(h, -1.55, 0.6, 0.7, 0.5, 0.18);
		F.scree(h, 0, 0.5, 1.2, 0.4, 10);
		dry(h, [[1.4, 0.5, 0.5], [-0.3, 0.7, 0.4]]);
	});
	structure("forge_ruin_anvil", 2, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(-0.1, 0, -0.55);
		h.rotation.set(0, -0.25, -0.12);
		h.scale.setScalar(0.85);
		g.add(h);
		// (a great anvil of the old smiths, sunk to its waist and leaning : its waist, its face, its horn ; rust streaks down its iron)
		block(h, [-0.32, -0.1, -0.26], [0.32, 0.3, 0.26], C.iron, 0.1);
		block(h, [-0.48, 0.3, -0.34], [0.42, 0.42, 0.34], C.iron, 0.1);
		block(h, [-0.62, 0.42, -0.3], [0.46, 0.66, 0.3], C.ironLight, 0.08);
		const horn = mesh(new THREE.ConeGeometry(0.2, 0.62, 8), C.ironLight, { steps: 3 });
		horn.rotation.z = -Math.PI / 2;
		add(h, horn, 0.76, 0.57, 0);
		block(h, [-0.62, 0.62, -0.3], [-0.5, 0.67, 0.3], C.leather, 0.2);
		for (const x of [-0.2, 0.15]) block(h, [x - 0.04, 0.12, 0.27], [x + 0.04, 0.6, 0.31], C.leather, 0.3);
		const ring = new THREE.Group();
		g.add(ring);
		F.patch(ring, 0, -0.45, 0.8, 0.4, C.earthDeep);
		F.scree(ring, 0.3, -0.25, 0.7, 0.35, 8);
		dry(ring, [[-0.75, -0.05, 0.45]]);
	});
	structure("forge_ruin_crucible", 2, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(-0.3, 0, -0.75);
		g.add(h);
		// (a crucible as tall as a man, a deep bowl of clay and iron, cracked and leaning ; its slag spilled before it, set as obsidian)
		const profile = [[0.0, 0.0], [0.34, 0.02], [0.46, 0.22], [0.5, 0.55], [0.48, 0.85], [0.54, 0.9], [0.5, 0.92], [0.42, 0.88], [0.4, 0.3]].map(([x, y]) => new THREE.Vector2(x, y));
		const pot = add(h, mesh(new THREE.LatheGeometry(profile, 10), C.earthDeep, { steps: 3 }), 0, 0, 0);
		pot.rotation.set(0.28, 0, -0.32);
		pot.material.side = THREE.DoubleSide;
		const band = add(h, mesh(new THREE.TorusGeometry(0.5, 0.035, 4, 12), C.iron, { steps: 3 }), 0.17, 0.52, 0.15);
		band.rotation.set(Math.PI / 2 + 0.28, 0.32, 0);
		plain(add(h, mesh(new THREE.CircleGeometry(0.36, 10), C.crust, { steps: 3 }), 0.3, 0.84, 0.25)).rotation.set(-Math.PI / 2 + 0.28, 0, -0.32);
		// (the slag : a black glassy tongue down its side and a pool before it, shards)
		plain(add(h, mesh(new THREE.CircleGeometry(0.55, 12), C.obsidian, { steps: 3 }), 0.75, 0.02, 0.55)).rotation.x = -Math.PI / 2;
		plain(add(h, mesh(new THREE.CircleGeometry(0.25, 9), C.obsidianLight, { steps: 3 }), 0.85, 0.03, 0.5)).rotation.x = -Math.PI / 2;
		F.obsidian(h, 0.9, 0.75, 0.8);
		F.obsidian(h, 0.5, 0.85, 0.6);
		dry(h, [[-0.65, 0.5, 0.45]]);
	});
	structure("forge_ruin_columns", 3, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.45);
		g.add(h);
		// (a colonnade broken off at varied heights ; one lying before it)
		for (const [x, ht] of [[-1.15, 1.1], [-0.45, 0.55], [0.3, 0.85], [1.1, 0.3]]) F.column(h, x, -0.1, ht, 0.22);
		fallenColumn(h, -0.2, 0.45, 1.0, 0.2, 0.2);
		F.scree(h, 0.6, 0.35, 0.8, 0.3, 8);
		dry(h, [[1.3, 0.4, 0.45], [-1.3, 0.45, 0.4]]);
	});
	structure("forge_ruin_pillar", 1, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.45);
		g.add(h);
		F.column(h, 0, 0, 0.75 + rand() * 0.3, 0.24);
		const top = add(h, mesh(new THREE.CylinderGeometry(0.22, 0.22, 0.4, 6), C.basalt, { steps: 3 }), 0.28, 0.18, 0.35);
		top.rotation.set(1.3, 0.4, 0);
		dry(h, [[-0.3, 0.3, 0.35]]);
	});

	// ------------------------------------------------------------------ the edges of their villages (Data/World/villages/forge.miniska)
	// An outcrop of basalt (2 x 2) : a knot of hexagonal columns, scree at its foot, dry grass
	structure("forge_outcrop", 2, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.4);
		g.add(h);
		F.outcrop(h, -0.15, -0.05, 5, 1.0);
		F.outcrop(h, 0.45, 0.15, 3, 0.6);
		F.scree(h, 0.1, 0.45, 0.7, 0.25, 7);
		dry(h, [[-0.75, 0.4, 0.45], [0.8, -0.2, 0.4]]);
	});
	// A charcoal mound (2 x 2) : the earth heaped over the wood that smoulders, its smoke ; logs stacked beside it
	structure("forge_charcoal", 2, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.4);
		g.add(h);
		const mound = add(h, mesh(new THREE.SphereGeometry(0.62, 12, 8, 0, Math.PI * 2, 0, Math.PI / 2), C.ash, { steps: 3, pattern: "dirt" }), -0.25, 0, -0.1);
		mound.scale.set(1, 0.85, 0.9);
		add(h, mesh(new THREE.CylinderGeometry(0.08, 0.1, 0.12, 8), C.crust, { steps: 3 }), -0.2, 0.55, -0.05);
		plain(add(h, mesh(new THREE.CircleGeometry(0.07, 8), C.lavaCore, { flat: true }), -0.2, 0.615, -0.05)).rotation.x = -Math.PI / 2;
		F.steam(h, -0.15, 0.85, -0.1, 3, C.smoke, 0.12);
		// (the logs lie across : three below, two over them)
		for (const [y, n] of [[0.085, 3], [0.235, 2]]) {
			for (let i = 0; i < n; i++) {
				const log = add(h, mesh(new THREE.CylinderGeometry(0.085, 0.085, 0.6, 8), (i + n) % 2 ? C.woodDeep : C.wood, { steps: 3 }), 0.5, y, 0.42 + (i - (n - 1) / 2) * 0.17);
				log.rotation.z = Math.PI / 2;
			}
		}
		dry(h, [[-0.8, 0.45, 0.4]]);
	});

	// ------------------------------------------------------------------ the crater of the volcano (Data/World/regions/vents_forges.miniska)
	// A fumarole (1 x 2) : a cone of crust, its mouth glowing, a column of steam up over it ; scorched ground and sulphur around
	structure("forge_vent", 1, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.45);
		g.add(h);
		plain(add(h, mesh(new THREE.CircleGeometry(0.42, 12), C.crust, { steps: 3 }), 0, 0.01, 0.05)).rotation.x = -Math.PI / 2;
		plain(add(h, mesh(new THREE.CircleGeometry(0.12, 8), "#d8c040", { steps: 3 }), 0.28, 0.02, 0.25)).rotation.x = -Math.PI / 2;
		F.vent(h, 0, 0, 1.1);
		F.steam(h, 0.05, 0.9, -0.05, 3, C.steam, 0.08);
		F.obsidian(h, -0.3, 0.25, 0.5);
	});

	return {
		root,
		views,
		pose(view) {
			for (const [name, g] of Object.entries(groups)) g.visible = name === view.part;
		},
	};
}
