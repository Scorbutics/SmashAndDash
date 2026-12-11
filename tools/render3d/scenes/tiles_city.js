// The structures of the Marées (their capital : Data/World/cities/marees.miniska ; their old ports : Data/World/villages/port.miniska ; their
// [Structure tide_*] in Data/World/biomes.ini),
// rendered into Resources/Worldgen/structures/<name>.png by tools/worldgen/city.sh : 48 px a block, on the colour key (190 151 255),
// in the projection of the map (scenes/tiles_village.js : the ground from above, the heights up the screen). A structure is w x h
// blocks : its last rows its walls (their footprint : the front of the building on the last row), its first row over the player ;
// its door in the column door= of its last row. The pieces are those of the approved design (scenes/proposal_marees.js city=1 : its kit).
//   node tools/render3d/render.mjs tiles_city --option brush=1 --out <dir>
import { build as marees } from "./proposal_marees.js";
import { build as racines } from "./proposal_racines.js";

const OBLIQUE = 0.8;
const U = 48;

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const { kit: K } = marees(THREE, S, { ...options, city: 1, kit: 1 });
	const { C, add, mesh } = K;
	// (The kit of the Racines : scenes/proposal_racines.js, the approved design of their land)
	const { kit: R } = racines(THREE, S, { ...options, kit: 1 });
	const rand = S.random(41);
	const groups = {};
	const views = [];
	// A structure : its group drawn with "make" (the ground (0, 0) the middle of its front, its door at "doorX"), its view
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
	const at = (parent, x, z, make) => {
		const g = new THREE.Group();
		g.position.set(x, 0, z);
		parent.add(g);
		make(g);
		return g;
	};

	// A round house under its scallop dome, a slender tower beside it (4 x 3, its door in the column 1)
	structure("tide_drum", 4, 3, (g) => {
		const x = column(4, 1);
		K.drum(g, x, -0.82, 0, 0.8, 0.75);
		K.door(g, x, -0.01, 0.25, 0);
		K.drum(g, 1.25, -1.05, 0, 0.42, 1.25, false);
		add(g, mesh(new THREE.ConeGeometry(0.47, 0.45, 12), C.rib, { steps: 3 }), 1.25, 1.47, -1.05);
		K.lantern(g, 1.4, 0, -0.2, 0.45);
	});
	// A vaulted hall, its door in the middle of its long side (4 x 3, the column 2)
	structure("tide_hall", 4, 3, (g) => {
		at(g, column(4, 2) - 0.25, -0.85, (h) => K.hall(h, 3.4, 1.75, 0.85));
	});
	// The small hall : a short vault on its porch (3 x 3, the column 1)
	structure("tide_hall_small", 3, 3, (g) => {
		at(g, 0, -0.95, (h) => K.smallHall(h));
	});
	// A conch house : its spiral roof of shell (3 x 4, the column 1)
	structure("tide_conch", 3, 4, (g) => {
		K.conch(g, 0, -0.85, 0.82, 0.8);
		add(g, S.box(0.5, 0.06, 0.3, C.pearlShade, 0.3, { steps: 3 }), 0, 0.03, -0.02);
	});
	// A house of two storeys, its terrace railed in gold (4 x 3, the column 2)
	structure("tide_storeys", 4, 3, (g) => {
		at(g, 0.2, -1.0, (h) => K.storeys(h, 3.5, 2.1));
	});
	// The healing centre : a great drum under a coral dome, its sign a white cross (4 x 4, the column 2)
	structure("tide_centre", 4, 4, (g) => {
		const x = column(4, 2);
		K.drum(g, x - 0.1, -1.1, 0, 1.05, 0.95, false);
		const d = new THREE.Group();
		d.position.set(x - 0.1, 0, -1.1);
		g.add(d);
		const keep = [C.dome, C.rib];
		[C.dome, C.rib] = ["#f6b4b0", "#ec8a8c"];
		K.dome(d, 1.05, 0.75, 0.95);
		[C.dome, C.rib] = keep;
		K.door(g, x, -0.04, 0.25, 0);
		K.sign(g, -1.5, -0.3, "#ec7a80", C.foam, "heal");
	});
	// The shop : a vaulted hall, its striped stall and its sign (a gold shell) (4 x 3, the column 2)
	structure("tide_shop", 4, 3, (g) => {
		at(g, column(4, 2) - 0.2, -1.0, (h) => K.hall(h, 3.2, 1.9, 0.9));
		K.stall(g, -1.3, -0.3, C.stripe);
		K.sign(g, 1.6, -0.4, C.aquaDeep, C.gold, "shop");
	});
	// The temple at the top of the city : the pavilion of the tides on its round platforms, a tower and a crystal on each side (9 x 4, the
	// column 4 : the middle)
	structure("tide_temple", 9, 4, (g) => {
		for (const [r, y] of [[1.75, 0.1], [1.45, 0.3]]) add(g, mesh(new THREE.CylinderGeometry(r, r + 0.1, 0.2, 32), C.pearl, { steps: 3 }), 0, y, -1.25);
		K.pavilion(g, 0, -1.25, 0.4, 1.05);
		for (let k = 0; k < 3; k++) add(g, S.box(0.9, 0.12, 0.28, C.pearlShade, 0.2, { steps: 3 }), 0, 0.06 + k * 0.12, -0.12 - k * 0.22);
		for (const s of [-1, 1]) {
			K.drum(g, s * 3.6, -1.2, 0, 0.5, 1.6, false);
			add(g, mesh(new THREE.ConeGeometry(0.58, 0.6, 12), C.rib, { steps: 3 }), s * 3.6, 1.9, -1.2);
			K.crystal(g, s * 2.4, 0, -0.55, 0.9);
			K.lantern(g, s * 1.2, 0, -0.2, 0.5);
		}
	});
	// The pieces of the plazas : a fountain and its leaping fish (3 x 2), a crystal (1 x 2), a market stall (3 x 2)
	structure("tide_fountain", 3, 2, (g) => {
		K.basin(g, 0, 0, -0.5, 0.55);
		K.fish(g, 0, 0.45, -0.5, 0.8, C.pearl, 0.4);
	});
	structure("tide_crystal", 1, 2, (g) => {
		K.crystal(g, 0, 0, -0.45, 0.75);
	});
	structure("tide_stall", 3, 2, (g) => {
		K.stall(g, -0.55, -0.45, C.stripe);
		K.stall(g, 0.6, -0.5, C.aquaDeep);
	});
	// The old ports (scenes/proposal_marees.js port=1) : a round hut of planks on stilts under its cone of orange shingles, its ladder down
	// to the door (3 x 4, the column 1), a bigger one (4 x 4, the column 2), a rack of fish drying (2 x 2, a piece)
	structure("tide_hut", 3, 4, (g) => {
		K.roundHut(g, 0, -1.25, 0.82, 0.42);
	});
	structure("tide_hut_big", 4, 4, (g) => {
		K.roundHut(g, column(4, 2) - 0.3, -1.35, 1.0, 0.45);
	});
	structure("tide_rack", 2, 2, (g) => {
		K.rack(g, 0, -0.5);
	});
	// The pieces of the ports (Data/World/villages/port.miniska, its decoration) : a palm (3 x 4), a boat drawn up on the
	// sand (3 x 2), nets drying on their frame (2 x 2), a fire pit between two benches (3 x 2), barrels (1 x 2)
	structure("tide_palm", 3, 4, (g) => {
		K.palm(g, 0, 0, -0.5, 2.2, 0.2, false);
	});
	structure("tide_boat", 3, 2, (g) => {
		K.boat(g, 0, -0.55, 0.15);
	});
	structure("tide_nets", 2, 2, (g) => {
		K.nets(g, 0, 0, -0.5, 1.2);
	});
	structure("tide_fire", 3, 2, (g) => {
		K.firePit(g, 0, -0.6);
	});
	structure("tide_barrels", 1, 2, (g) => {
		K.barrel(g, -0.12, -0.35);
		K.barrel(g, 0.16, -0.62);
	});
	// The decks of the ports (layer=ground : a block each, walked on, over the sea too ; its huts on stilts) : planks across, the whole
	// block (no key), two variants (their joints shifted : the script alternates them, no grid)
	for (const [name, shift] of [["tide_deck", 0], ["tide_deck_b", 0.5]]) {
		structure(name, 1, 1, (g) => {
			// (the beams under them : no key between two planks)
			add(g, S.box(1.3, 0.04, 1.3, K.P.plankDeep, 0.25, { steps: 3 }), 0, -0.05, -0.5);
			for (let k = 0; k < 5; k++) {
				const z = -1.06 + k * 0.226 + 0.113;
				const joint = ((k * 0.37 + shift) % 1) - 0.5;
				for (const [x0, x1] of [[-0.62, joint], [joint, 0.62]]) {
					if (x1 - x0 < 0.05) continue;
					const tone = (k + (x0 < joint ? 0 : 1) + (shift ? 1 : 0)) % 3 ? K.P.plankPale : K.P.plank;
					add(g, S.box(x1 - x0 - 0.02, 0.06, 0.21, tone, 0.25, { steps: 3, pattern: "planks", scale: 4 }), (x0 + x1) / 2, 0.0, z);
				}
			}
		});
	}
	// The front of a deck over the sea (its block below not a deck) : its planks, the beam along its edge and the tops of its posts
	structure("tide_deck_edge", 1, 1, (g) => {
		add(g, S.box(1.3, 0.04, 1.3, K.P.plankDeep, 0.25, { steps: 3 }), 0, -0.05, -0.5);
		for (let k = 0; k < 4; k++) {
			const z = -1.06 + k * 0.226 + 0.113;
			const joint = ((k * 0.37 + 0.25) % 1) - 0.5;
			for (const [x0, x1] of [[-0.62, joint], [joint, 0.62]]) {
				if (x1 - x0 < 0.05) continue;
				const tone = (k + (x0 < joint ? 0 : 1)) % 3 ? K.P.plankPale : K.P.plank;
				add(g, S.box(x1 - x0 - 0.02, 0.06, 0.21, tone, 0.25, { steps: 3, pattern: "planks", scale: 4 }), (x0 + x1) / 2, 0.0, z);
			}
		}
		// (the beam : its face down to the water, the bottom of the block)
		add(g, S.box(1.3, 0.24, 0.2, K.P.plankDeep, 0.3, { steps: 3, pattern: "planks", scale: 3 }), 0, -0.06, -0.12);
		for (const x of [-0.3, 0.3]) add(g, mesh(new THREE.CylinderGeometry(0.08, 0.09, 0.3, 8), K.P.plank, { steps: 3 }), x, -0.02, -0.06);
	});
	// ------------------------------------------------------------------ the Racines (their capital : Data/World/cities/racines.miniska ;
	// [Structure root_*] in Data/World/biomes.ini) : the city of an old culture of carved stone in the jungle (scenes/proposal_racines.js)
	const RC = R.C;
	// (a group at x z, scaled)
	const scaled = (parent, x, z, scale, make) => {
		const g = at(parent, x, z, make);
		g.scale.setScalar(scale);
		return g;
	};
	// A sign of carved stone on its post : a disc and its emblem (heal : a cross ; else a round fruit)
	const stoneSign = (parent, x, z, disc, kindOf) => {
		R.block(parent, [x - 0.06, 0, z - 0.06], [x + 0.06, 1.0, z + 0.06], RC.stoneDeep, 0.2);
		add(parent, mesh(new THREE.CylinderGeometry(0.28, 0.28, 0.08, 20), disc, { steps: 3 }), x, 1.12, z + 0.02).rotation.x = Math.PI / 2;
		add(parent, mesh(new THREE.TorusGeometry(0.28, 0.04, 4, 20), RC.stoneLight, { steps: 3 }), x, 1.12, z + 0.07);
		if (kindOf === "heal") {
			for (const r of [0, Math.PI / 2]) add(parent, S.box(0.09, 0.3, 0.02, "#ffffff", 0.3, { flat: true }), x, 1.12, z + 0.08).rotation.z = r;
		} else {
			add(parent, S.blob(0.12, 0.12, 0.04, RC.flowers[2]), x, 1.12, z + 0.08);
		}
	};
	// A brazier : a carved pillar, its bowl, its fire
	const brazier = (parent, x, z, h = 0.75) => {
		R.block(parent, [x - 0.2, 0, z - 0.2], [x + 0.2, 0.12, z + 0.2], RC.stoneDeep, 0.2);
		R.block(parent, [x - 0.13, 0.12, z - 0.13], [x + 0.13, h, z + 0.13], RC.stone, 0.15);
		R.fretWall(parent, x - 0.12, h * 0.45, z + 0.13, 1, 0.24);
		add(parent, mesh(new THREE.CylinderGeometry(0.28, 0.16, 0.18, 14), RC.stoneLight, { steps: 3 }), x, h + 0.09, z);
		for (const [r, y, c] of [[0.17, 0.3, RC.flowers[0]], [0.12, 0.42, RC.flowers[1]], [0.07, 0.36, RC.flowers[2]]]) {
			R.plain(add(parent, mesh(new THREE.ConeGeometry(r, y, 7), c, { flat: true }), x + (r - 0.12) * 0.4, h + 0.18 + y / 2, z));
		}
		R.moss(parent, x + 0.1, h * 0.3, z + 0.12, 0.08);
	};
	// The houses : the house of the design (a platform of stone, oval walls of plaster and their red band, a steep thatch) (3 x 4, the
	// column 1) ; a big one (4 x 5, the column 2)
	structure("root_house", 3, 4, (g) => {
		scaled(g, 0, -1.1, 0.8, (h) => R.house(h, 0, 0));
	});
	structure("root_house_big", 4, 5, (g) => {
		scaled(g, column(4, 2), -1.4, 1.0, (h) => R.house(h, 0, 0));
		R.bigLeaf(g, -1.6, -0.3, 0.7);
	});
	// A shrine : a small stepped temple, its stair to its door (3 x 4, the column 1)
	structure("root_shrine", 3, 4, (g) => {
		R.temple(g, 0, -1.25, 2.7, 2.1, 2, 0.52, 0.42);
	});
	// The stepped temple at the top of the city : its tiers, its stair, its shrine under a roof comb ; a brazier on each side (7 x 7, the
	// column 3 : the middle)
	structure("root_temple", 7, 7, (g) => {
		R.temple(g, 0, -2.45, 5.4, 4.3, 4, 0.66, 0.55);
		for (const s of [-1, 1]) brazier(g, s * 3.0, -0.4, 0.7);
	});
	// The healing centre : a long house of plaster on a platform, its doorways, a roof of stone and its frieze, a roof comb ; its sign a white
	// cross on red (5 x 5, the column 2)
	structure("root_centre", 5, 5, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -1.6);
		g.add(h);
		R.block(h, [-2.2, 0, -1.2], [2.2, 0.32, 1.25], RC.stone, 0.06);
		for (let k = 0; k < 3; k++) R.block(h, [-0.45, 0, 1.25 + k * 0.13], [0.45, 0.32 - k * 0.1, 1.38 + k * 0.13], RC.stoneLight, 0.15);
		R.block(h, [-1.9, 0.32, -0.9], [1.9, 1.35, 0.85], RC.plaster, 0.06, { pattern: "plaster" });
		R.block(h, [-1.92, 0.62, -0.92], [1.92, 0.72, 0.87], RC.band, 0.1);
		for (const x of [-1.15, 0, 1.15]) R.block(h, [x - 0.22, 0.32, 0.84], [x + 0.22, 1.05, 0.88], RC.opening, 0.1, { flat: true });
		R.block(h, [-2.05, 1.35, -1.05], [2.05, 1.62, 1.0], RC.stoneDeep, 0.08);
		R.fretWall(h, -1.9, 1.36, 1.0, 12, 0.32);
		R.block(h, [-1.7, 1.62, -0.75], [1.7, 1.95, 0.6], RC.stone, 0.08);
		R.block(h, [-0.9, 1.95, -0.2], [0.9, 2.6, -0.05], RC.stoneLight, 0.08);
		for (const x of [-0.45, 0, 0.45]) R.block(h, [x - 0.1, 2.15, -0.05], [x + 0.1, 2.42, -0.03], RC.opening, 0.2, { flat: true });
		R.moss(h, -1.3, 1.95, 0.3, 0.16);
		R.moss(h, 1.5, 1.62, 0.8, 0.12);
		R.liana(h, [[1.95, 1.6, 0.9], [2.0, 1.1, 1.0], [1.9, 0.5, 1.0]]);
		stoneSign(g, -2.15, -0.25, RC.band, "heal");
	});
	// The shop : a market under a roof of thatch on posts, a counter of stone, its fruits and its baskets ; its sign (4 x 4, the column 2)
	structure("root_shop", 4, 4, (g) => {
		const h = new THREE.Group();
		h.position.set(column(4, 2) - 0.2, 0, -1.25);
		g.add(h);
		R.block(h, [-1.5, 0, -0.9], [1.5, 0.16, 0.95], RC.stone, 0.08);
		for (const [x, z] of [[-1.3, -0.7], [1.3, -0.7], [-1.3, 0.75], [1.3, 0.75]]) R.block(h, [x - 0.07, 0.16, z - 0.07], [x + 0.07, 1.25, z + 0.07], RC.trunk, 0.3);
		R.block(h, [-1.1, 0.16, -0.55], [1.1, 0.62, -0.1], RC.stoneLight, 0.08);
		R.fretWall(h, -1.0, 0.24, -0.1, 6, 0.32);
		for (let i = 0; i < 7; i++) add(h, S.blob(0.09, 0.09, 0.09, RC.flowers[i % 3]), -0.9 + i * 0.3, 0.7, -0.32);
		for (const [x, c] of [[-0.6, RC.thatch[1]], [0.75, RC.thatch[2]]]) {
			add(h, mesh(new THREE.CylinderGeometry(0.2, 0.15, 0.26, 12), c, { steps: 3, pattern: "planks" }), x, 0.29, 0.5);
			for (let k = 0; k < 3; k++) add(h, S.blob(0.07, 0.07, 0.07, RC.leaves[k]), x + (k - 1) * 0.08, 0.45, 0.5);
		}
		// (a roof of thatch in two rows : a pyramid on its four posts)
		for (const [r, y, tall, c] of [[2.05, 1.2, 0.75, RC.thatch[0]], [1.3, 1.62, 0.7, RC.thatch[1]]]) {
			const roof = mesh(new THREE.ConeGeometry(r, tall, 4), c, { steps: 3 });
			roof.rotation.y = Math.PI / 4;
			const wrap = new THREE.Group();
			wrap.add(roof);
			wrap.scale.set(1.0, 1, 0.68);
			add(h, wrap, 0, y + tall / 2, 0.02);
		}
		R.block(h, [-0.18, 2.28, -0.06], [0.18, 2.38, 0.06], RC.thatch[2], 0.4);
		stoneSign(g, 1.65, -0.2, RC.stoneDeep, "shop");
	});
	// The pieces : a stela and its altar (1 x 3), a brazier (1 x 2 : the lights of the city), a giant tree on its buttress roots (5 x 6, its
	// trunk alone a wall), a palm (3 x 4), the undergrowth (a fern and big leaves, red flowers : 1 x 2), fallen carved blocks (2 x 2)
	structure("root_stela", 1, 3, (g) => {
		scaled(g, 0, -0.7, 0.72, (h) => R.stela(h, 0, 0, 1.4));
	});
	structure("root_brazier", 1, 2, (g) => {
		brazier(g, 0, -0.45, 0.62);
	});
	structure("root_giant", 5, 6, (g) => {
		scaled(g, 0, -0.55, 0.82, (h) => R.giant(h, 0, 0, 4.4));
	});
	structure("root_palm", 3, 4, (g) => {
		R.palm(g, 0, -0.5, 2.3, 0.3);
	});
	structure("root_fern", 1, 2, (g) => {
		R.fern(g, -0.1, -0.45, 0.75);
		R.bigLeaf(g, 0.15, -0.35, 0.55);
	});
	structure("root_flowers", 1, 2, (g) => {
		R.flowers(g, 0, -0.45);
		R.fern(g, 0.2, -0.3, 0.5);
	});
	structure("root_fallen", 2, 2, (g) => {
		R.fallen(g, -0.35, -0.5, 0.4);
		R.fallen(g, 0.45, -0.35, -0.3);
	});
	// The ruins of the Racines (a region hook : Data/World/regions/ruins_racines.miniska, on a plaza of their flagstones) : what the jungle left
	// of the old culture. A stepped temple fallen in, a tree on its top (5 x 6) ; a corbel arch, its capstone (3 x 3) ; a stretch of carved
	// wall (3 x 2) ; a broken stela, its top in the grass (1 x 2) ; a great carved head half in the ground (2 x 2)
	const ruinTemple = (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -1.7);
		g.add(h);
		// (its lower tier whole, the upper one broken : blocks gone, a corner slumped)
		R.block(h, [-2.1, 0, -1.4], [2.1, 0.6, 1.4], RC.stone, 0.06);
		R.block(h, [-2.14, 0.52, -1.44], [2.14, 0.62, 1.44], RC.stoneLight, 0.1);
		R.fretWall(h, -1.9, 0.16, 1.4, 4, 0.32);
		R.fretWall(h, 0.62, 0.16, 1.4, 4, 0.32);
		R.block(h, [-1.6, 0.62, -1.0], [0.9, 1.22, 0.95], RC.stone, 0.06);
		R.block(h, [-1.64, 1.14, -1.04], [0.94, 1.24, 0.99], RC.stoneLight, 0.1);
		R.block(h, [-1.0, 1.24, -0.6], [0.2, 1.7, 0.4], RC.stoneDeep, 0.08);
		// (its stair, worn : every other step gone)
		for (let k = 0; k < 6; k++) {
			if (k % 3 === 2) continue;
			R.block(h, [-0.55, 0, 1.85 - (k + 1) * 0.08], [0.55, (k + 1) * 0.2, 1.85 - k * 0.08 + 0.02], k % 2 ? RC.stoneLight : RC.stone, 0.1);
		}
		// (the slumped corner : blocks tumbled down its side)
		for (const [x, z, r] of [[1.3, 0.7, 0.4], [1.75, 1.6, -0.5], [1.05, 1.75, 1.0], [2.2, 0.1, 0.2]]) R.fallen(h, x, z, r);
		// (a tree on its top, its roots down the face ; moss, ferns, lianas)
		R.palm(h, -0.5, -0.1, 1.6, 0.25);
		h.children[h.children.length - 1].position.y = 1.7;
		for (const x of [-1.3, 0.4]) R.liana(h, [[x, 1.22, 0.95], [x + 0.1, 0.8, 1.1], [x - 0.05, 0.3, 1.42], [x + 0.1, 0.02, 1.6]]);
		for (const [x, y, z] of [[-1.8, 0.62, 0.9], [0.6, 1.24, 0.5], [-0.3, 1.7, 0.2], [1.8, 0.62, -0.6], [-2.0, 0.62, -0.8]]) R.moss(h, x, y, z, 0.18);
		R.fern(h, 1.6, 1.3, 0.6);
		R.bigLeaf(h, -2.0, 1.7, 0.7);
	};
	structure("root_ruin_temple", 5, 6, ruinTemple);
	structure("root_ruin_arch", 3, 3, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.55);
		g.add(h);
		// (two jambs of stacked blocks, the courses stepping in to the capstone)
		for (const s of [-1, 1]) {
			for (let k = 0; k < 4; k++) R.block(h, [s * 0.75 - 0.3, k * 0.42, -0.3], [s * 0.75 + 0.3, (k + 1) * 0.42 - 0.03, 0.3], k % 2 ? RC.stoneLight : RC.stone, 0.08);
			for (let k = 0; k < 3; k++) R.block(h, [s < 0 ? -1.05 + k * 0.18 : 0.45 - k * 0.18 + 0.0, 1.68 + k * 0.3, -0.3], [s < 0 ? -0.45 + k * 0.18 : 1.05 - k * 0.18, 1.96 + k * 0.3, 0.3], RC.stone, 0.08);
		}
		R.block(h, [-0.5, 2.58, -0.32], [0.5, 2.86, 0.32], RC.stoneLight, 0.08);
		R.fretWall(h, -0.45, 2.6, 0.32, 3, 0.3);
		R.liana(h, [[0.9, 2.3, 0.32], [1.0, 1.6, 0.4], [0.85, 0.9, 0.38], [0.95, 0.1, 0.45]]);
		R.liana(h, [[-0.3, 2.86, 0.3], [-0.35, 2.3, 0.36], [-0.2, 1.8, 0.34]]);
		R.moss(h, 0, 2.86, 0, 0.2);
		R.moss(h, -0.75, 1.68, 0.1, 0.16);
		R.fallen(h, 1.5, 0.5, 0.7);
	});
	structure("root_ruin_wall", 3, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.45);
		g.add(h);
		R.wall(h, -1.35, 0.55, 0.2, 2, 0.34, 0.4, true);
		R.block(h, [0.6, 0, -0.2], [1.3, 0.34, 0.2], RC.stone, 0.1);
		R.fallen(h, 1.0, 0.55, 0.5);
		R.fern(h, 1.15, 0.1, 0.55);
	});
	structure("root_ruin_stela", 1, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.45);
		g.add(h);
		R.block(h, [-0.3, 0, -0.2], [0.3, 0.12, 0.2], RC.stoneDeep, 0.15);
		R.block(h, [-0.22, 0.12, -0.11], [0.22, 0.72, 0.11], RC.stone, 0.1);
		for (let r = 0; r < 2; r++) for (const sx of [-1, 1]) S.ink(R.block(h, [sx * 0.09 - 0.07, 0.24 + r * 0.2, 0.11], [sx * 0.09 + 0.07, 0.38 + r * 0.2, 0.13], RC.carve, 0.3), 0.4);
		const top = add(h, S.box(0.44, 0.5, 0.2, RC.stone, 0.1, { steps: 3 }), 0.25, 0.1, 0.32);
		top.rotation.set(-1.45, 0.4, 0);
		R.moss(h, 0, 0.72, 0, 0.12);
	});
	structure("root_ruin_head", 2, 2, (g) => {
		const h = new THREE.Group();
		h.position.set(0, 0, -0.55);
		g.add(h);
		// (a great head of stone sunk to its chin : its brow, its eyes, its broad nose, its lips ; a helmet, moss on it)
		const head = add(h, S.blob(0.68, 0.62, 0.55, RC.stone), 0, 0.42, 0);
		head.userData.facets = true;
		R.block(h, [-0.62, 0.86, -0.4], [0.62, 1.08, 0.45], RC.stoneDeep, 0.3);
		for (const s of [-1, 1]) {
			R.block(h, [s * 0.24 - 0.14, 0.6, 0.46], [s * 0.24 + 0.14, 0.7, 0.52], RC.carve, 0.4);
			R.block(h, [s * 0.24 - 0.06, 0.6, 0.5], [s * 0.24 + 0.06, 0.68, 0.54], RC.opening, 0.4, { flat: true });
		}
		R.block(h, [-0.12, 0.36, 0.48], [0.12, 0.56, 0.6], RC.stoneLight, 0.4);
		R.block(h, [-0.22, 0.2, 0.46], [0.22, 0.29, 0.52], RC.stoneDeep, 0.4);
		R.moss(h, -0.2, 1.08, 0.0, 0.2);
		R.moss(h, 0.45, 0.9, 0.2, 0.12);
		R.fern(h, -0.75, 0.3, 0.5);
	});
	void rand;

	return {
		root,
		views,
		pose(view) {
			for (const [name, g] of Object.entries(groups)) g.visible = name === view.part;
		},
	};
}
