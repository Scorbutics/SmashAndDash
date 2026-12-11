// The structures of the Marées (their capital : Data/World/cities/marees.miniska ; their old ports : Data/World/villages/port.miniska ; their
// [Structure tide_*] in Data/World/biomes.ini), rendered into Resources/Worldgen/structures/<name>.png of this pack by
// tools/worldgen/city.sh packs/marees : 48 px a block, on the colour key (190 151 255), in the projection of the map (the base's
// scenes/tiles_village.js : the ground from above, the heights up the screen). A structure is w x h blocks : its last rows its walls (their
// footprint : the front of the building on the last row), its first row over the player ; its door in the column door= of its last row.
// The pieces are those of the approved design (scenes/proposal_marees.js city=1 : its kit).
//   node tools/render3d/render.mjs ../pack/marees/scenes/structures --option brush=1 --out <dir>
import { build as marees } from "./proposal_marees.js";

const OBLIQUE = 0.8;
const U = 48;

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const { kit: K } = marees(THREE, S, { ...options, city: 1, kit: 1 });
	const { C, add, mesh } = K;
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
	// The lights of the streets (City.lamp) : a glowing plant of the shore, its stalks curling up from a coral foot, luminous bulbs at their tips
	// and along them, two broad leaves at its foot
	structure("tide_lamp", 1, 2, (g) => {
		add(g, S.blob(0.2, 0.1, 0.17, C.coral[0]), 0, 0.05, -0.45);
		add(g, S.blob(0.12, 0.08, 0.1, C.coral[2]), 0.12, 0.08, -0.38);
		const stalks = [[[0, 0.05, -0.45], [-0.04, 0.5, -0.45], [0.06, 0.95, -0.45], [-0.02, 1.25, -0.45]],
			[[-0.03, 0.05, -0.45], [-0.16, 0.4, -0.45], [-0.24, 0.72, -0.45], [-0.17, 0.92, -0.45]],
			[[0.03, 0.05, -0.45], [0.15, 0.35, -0.45], [0.22, 0.6, -0.45], [0.16, 0.78, -0.45]]];
		stalks.forEach((points, k) => {
			const curve = new THREE.CatmullRomCurve3(points.map((p) => new THREE.Vector3(...p)));
			add(g, mesh(new THREE.TubeGeometry(curve, 16, k === 0 ? 0.035 : 0.026, 6), C.aquaDeep, { steps: 3 }));
			const tip = points[points.length - 1];
			const r = k === 0 ? 0.13 : 0.09;
			add(g, mesh(new THREE.SphereGeometry(r, 14, 10), C.glow, { flat: true }), tip[0], tip[1] + r * 0.6, tip[2]);
			add(g, mesh(new THREE.SphereGeometry(r * 0.55, 12, 8), C.glowCore, { flat: true }), tip[0], tip[1] + r * 0.7, tip[2] + r * 0.35);
			for (const t of [0.45, 0.7]) {
				const q = curve.getPointAt(t);
				add(g, mesh(new THREE.SphereGeometry(0.035, 8, 6), C.glow, { flat: true }), q.x + 0.05, q.y, q.z + 0.03);
			}
		});
		for (const side of [-1, 1]) {
			const leaf = S.blob(0.2, 0.03, 0.08, C.palm[1], { facets: true });
			leaf.rotation.set(0, 0, side * 0.5);
			add(g, leaf, side * 0.16, 0.16, -0.35);
		}
	});
	// The lights of the ports : a bent pole of driftwood, a scallop shell open upward holding a glowing pearl
	structure("tide_shell", 1, 2, (g) => {
		const curve = new THREE.CatmullRomCurve3([[0.1, 0, -0.45], [0.14, 0.5, -0.45], [0.04, 0.95, -0.45], [-0.06, 1.1, -0.45]].map((p) => new THREE.Vector3(...p)));
		add(g, mesh(new THREE.TubeGeometry(curve, 16, 0.045, 6), C.woodPale, { steps: 3 }));
		const cup = new THREE.Group();
		for (let k = 0; k < 7; k++) {
			const rib = mesh(new THREE.ConeGeometry(0.06, 0.3, 4), k % 2 ? C.shell : C.coral[1], { facets: true });
			rib.position.set(0, 0.13, 0);
			const arm = new THREE.Group();
			arm.add(rib);
			arm.rotation.z = (k - 3) * 0.26;
			cup.add(arm);
		}
		add(g, cup, -0.06, 1.08, -0.45);
		add(g, mesh(new THREE.SphereGeometry(0.09, 12, 8), C.glowCore, { flat: true }), -0.06, 1.24, -0.45);
		add(g, mesh(new THREE.CylinderGeometry(0.15, 0.19, 0.08, 10), C.rock, { steps: 3 }), 0.1, 0.04, -0.45);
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
