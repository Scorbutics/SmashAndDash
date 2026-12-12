// The structures of the Pinceaux (their capital : Data/World/cities/pinceaux.miniska, the city of the spiral ; their villages : the
// biomes of their land, Data/World/biomes.ini ; their [Structure pinceaux_*] there), rendered into Resources/Worldgen/structures/<name>.png
// of this pack by tools/worldgen/city.sh packs/pinceaux : 48 px a block, on the colour key (190 151 255), in the projection of the map (as
// scenes/tiles_village.js : the ground from above, the heights up the screen). A structure is w x h blocks : its last rows its walls, its
// first row over the player ; its door in the column door= of its last row. The pieces are those of the approved design of the land
// (scenes/proposal_pinceaux.js : its kit ; the spiral city approved on the design board).
//   node tools/render3d/render.mjs ../pack/pinceaux/scenes/structures --option brush=1 --out <dir>
import { build as pinceaux } from "./proposal_pinceaux.js";

const OBLIQUE = 0.8;
const U = 48;

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const { kit: P } = pinceaux(THREE, S, { ...options, kit: 1 });
	const { add, mesh, block, plain } = P;
	const C = P.C;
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
	const scaled = (parent, x, z, scale, make) => {
		const g = new THREE.Group();
		g.position.set(x, 0, z);
		g.scale.setScalar(scale);
		parent.add(g);
		make(g);
		return g;
	};
	// A sign on its post : a gold frame, a canvas in it (heal : a white cross on violet ; else a palette)
	const sign = (parent, x, z, kindOf) => {
		block(parent, [x - 0.05, 0, z - 0.05], [x + 0.05, 1.0, z + 0.05], C.timber, 0.2);
		block(parent, [x - 0.3, 0.95, z - 0.04], [x + 0.3, 1.45, z + 0.04], C.gold, 0.2);
		block(parent, [x - 0.24, 1.0, z - 0.02], [x + 0.24, 1.4, z + 0.06], kindOf === "heal" ? C.wisteria[1] : C.canvas, 0.1, { flat: true });
		if (kindOf === "heal") {
			for (const r of [0, Math.PI / 2]) add(parent, plain(S.box(0.07, 0.26, 0.02, "#ffffff", 0.3, { flat: true })), x, 1.2, z + 0.08).rotation.z = r;
		} else {
			for (let k = 0; k < 3; k++) add(parent, S.blob(0.05, 0.05, 0.02, C.canvasWash[k]), x - 0.1 + k * 0.1, 1.2 + (k % 2) * 0.06, z + 0.07);
		}
	};

	// The houses : the painter's house of the design (timber frame, pale plaster, a steep slate roof, the round window of a palette) (3 x 4,
	// the column 1) ; a tall one, a floor more under its roof (3 x 5, the column 1)
	structure("pinceaux_house", 3, 4, (g) => {
		P.house(g, 0, -1.05, 2.5, 1.8, false, 0);
	});
	structure("pinceaux_house_tall", 3, 5, (g) => {
		P.house(g, 0, -1.05, 2.5, 1.8, true, 0);
	});
	// The Grand Atelier at the top of the spiral : the hall of pale stone, its long roof of glass on gold ribs (9 x 8, the column 4)
	structure("pinceaux_atelier", 9, 8, (g) => {
		P.atelier(g, 0, -2.35, 1.3);
		for (const s of [-1, 1]) P.lantern(g, s * 4.0, -0.5, 0, 1.2);
	});
	// The healing centre : a long house, its sign a white cross on violet, a dormer (5 x 5, the column 2)
	structure("pinceaux_centre", 5, 5, (g) => {
		P.house(g, 0, -1.25, 4.2, 2.2, true, 0);
		sign(g, -2.2, -0.25, "heal");
	});
	// The shop : a stall of canvases on posts under a slate roof, its jars of ink and pigments, an easel ; its sign (4 x 4, the column 2)
	structure("pinceaux_shop", 4, 4, (g) => {
		const h = new THREE.Group();
		h.position.set(column(4, 2) - 0.2, 0, -1.25);
		g.add(h);
		block(h, [-1.5, 0, -0.9], [1.5, 0.16, 0.95], C.stoneLight, 0.08);
		for (const [x, z] of [[-1.3, -0.7], [1.3, -0.7], [-1.3, 0.75], [1.3, 0.75]]) block(h, [x - 0.07, 0.16, z - 0.07], [x + 0.07, 1.35, z + 0.07], C.timber, 0.3);
		block(h, [-1.1, 0.16, -0.55], [1.1, 0.62, -0.1], C.timberLight, 0.08, { pattern: "planks" });
		P.jars(h, -0.5, -0.32, 3, 0.62);
		for (let i = 0; i < 4; i++) add(h, S.blob(0.1, 0.08, 0.1, C.canvasWash[i]), 0.35 + i * 0.2, 0.7, -0.3);
		P.easel(h, 1.0, 0.45, -0.3, 0.16, 2);
		P.canvasLine(h, -1.3, -0.75, 1.3, -0.75, 0.0);
		P.roof(h, 0, 0, 2.6, 1.9, 1.35, 0.9);
		sign(g, 1.65, -0.2, "shop");
	});
	// The haunted house (a hook of the regions, Data/World/regions/haunted.miniska : its door into the rooms of the ghosts) : the tall house of
	// a painter gone, bigger, left half a sketch (patches of bare paper on its plaster, its windows a cold violet), a torn canvas by its door,
	// a dead wisteria, restless stains of colour about it (5 x 6, the column 2)
	structure("pinceaux_demeure", 5, 6, (g) => {
		const h = scaled(g, 0, -1.45, 1.2, (k) => P.house(k, 0, 0, 3.4, 2.2, true, 0));
		const front = -1.45 + 1.1 * 1.2 + 0.03;
		// (The paper left bare : patches over the plaster, their edges torn)
		for (const [x, y, w, t] of [[-1.25, 1.05, 0.55, 0.7], [0.95, 0.55, 0.7, 0.45], [1.3, 1.75, 0.45, 0.5], [-0.6, 2.15, 0.5, 0.3]]) {
			block(g, [x - w / 2, y - t / 2, front], [x + w / 2, y + t / 2, front + 0.02], C.paper, 0.02, { flat: true });
		}
		// (Its windows cold)
		block(g, [0.75, 1.55, front + 0.01], [1.2, 1.95, front + 0.04], C.glowViolet, 0.05, { flat: true });
		// A torn canvas leaning by the door, a lantern gone out, a dead wisteria
		const c = add(g, S.box(0.7, 0.9, 0.05, C.canvas, 0.05, { flat: true }), -1.0, 0.45, front + 0.25);
		c.rotation.x = -0.25;
		c.rotation.z = 0.12;
		block(g, [-1.25, 0.4, front + 0.29], [-0.85, 0.75, front + 0.31], C.ink, 0.02, { flat: true });
		block(g, [1.6, 0, front + 0.1], [1.68, 1.2, front + 0.18], C.trunkDeep, 0.1);
		const branch = block(g, [1.2, 1.1, front + 0.1], [2.1, 1.16, front + 0.16], C.trunkDeep, 0.1);
		branch.rotation.z = 0.35;
		// (The stains : the restless colours of the rooms, out at its windows)
		for (const [x, y, k] of [[-1.7, 2.4, 0], [1.9, 2.0, 1], [0.2, 3.0, 2]]) add(g, S.blob(0.16, 0.13, 0.08, C.canvasWash[k]), x, y, front + 0.35);
		// (Over its roof : the paper torn open, the slates gone in patches)
		const eave = 0.2 + 1.7, ridge = 1.65;
		for (const [x, t, r] of [[-0.9, 0.35, 0.42], [0.7, 0.7, 0.34], [1.25, 0.2, 0.26], [-0.2, 0.85, 0.2]]) {
			// (t : up the front slope, 0 its eave, 1 its ridge ; in the house's own blocks, scaled)
			const z = -1.45 + 1.3 * (1 - t) * 1.2, y = (eave + t * ridge) * 1.2 + 0.08;
			// (a torn patch of bare paper laid on the slope)
			const patch = new THREE.Group();
			patch.position.set(x, y, z);
			patch.rotation.x = Math.atan2(ridge, 1.3);
			g.add(patch);
			P.flat(patch, P.ellipse(0, 0, r, r * 0.7, 0.28, 20), S.toon(C.paper, { flat: true }), 0);
		}
		return h;
	});
	// The ruins (Data/World/regions/ruins_pinceaux.miniska : the painters before, on plazas of mosaic) : an atelier fallen in (its back wall
	// broken, the stubs of its sides, the gold ribs of its glass roof down, an empty frame on its wall : 5 x 5), a wall of a fresco faded to
	// the paper in patches (4 x 3), a broken easel (1 x 2), a gold frame fallen back (3 x 2), a lantern gone out on the ground (1 x 2)
	const wash = (parent, x, y, z, w, h, k) => block(parent, [x - w / 2, y - h / 2, z], [x + w / 2, y + h / 2, z + 0.02], k < 0 ? C.paper : C.canvasWash[k], 0.02, { flat: true });
	structure("pinceaux_ruin_atelier", 5, 5, (g) => {
		block(g, [-2.45, 0, -2.95], [2.45, 0.2, -0.15], C.stoneDeep, 0.1);
		// (The back wall : broken at its top, a gap)
		for (const [x0, x1, h] of [[-2.4, -0.9, 1.9], [-0.9, 0.2, 1.2], [0.7, 2.4, 1.6]]) block(g, [x0, 0.2, -2.9], [x1, 0.2 + h, -2.5], C.plaster, 0.2, { pattern: "plaster" });
		for (const x of [-2.4, -0.9, 0.7, 2.25]) block(g, [x, 0.2, -2.95], [x + 0.15, 1.5, -2.45], C.timber, 0.2);
		P.frame(g, -1.65, -2.42, 0.9, 1.2);
		// (Its sides : stubs)
		for (const sx of [-1, 1]) block(g, [sx * 2.4 - 0.2, 0.2, -2.5], [sx * 2.4 + 0.2, 0.2 + (sx < 0 ? 0.9 : 0.6), -0.6], C.plaster, 0.25, { pattern: "plaster" });
		// (The ribs of its roof, fallen across)
		for (const [x, r] of [[-0.6, 0.5], [0.9, -0.35]]) {
			const rib = block(g, [x - 1.1, 0.25, -1.6], [x + 1.1, 0.33, -1.5], C.gold, 0.3);
			rib.rotation.y = r;
			rib.rotation.z = 0.25 * Math.sign(r);
		}
		wash(g, 1.5, 1.2, -2.48, 0.8, 0.5, -1);
	});
	structure("pinceaux_ruin_fresco", 4, 3, (g) => {
		block(g, [-1.95, 0, -1.85], [1.95, 0.15, -1.15], C.stoneDeep, 0.1);
		block(g, [-1.9, 0.15, -1.75], [1.9, 1.7, -1.3], C.plaster, 0.2, { pattern: "plaster" });
		block(g, [0.6, 1.4, -1.75], [1.9, 1.75, -1.3], C.paperDeep, 0.3);
		// (Its fresco : painters painting the sky, faded to the paper in patches)
		for (const [x, y, w, h, k] of [[-1.2, 0.9, 0.9, 0.9, 0], [-0.2, 1.05, 0.8, 0.6, 1], [0.75, 0.8, 0.7, 0.7, 2], [1.4, 1.0, 0.5, 0.5, 3], [-0.6, 0.55, 0.6, 0.35, -1], [0.4, 1.25, 0.5, 0.3, -1], [1.2, 0.55, 0.5, 0.3, -1]]) {
			wash(g, x, y, -1.28, w, h, k);
		}
		for (const [x, y] of [[-1.3, 0.75], [0.6, 0.65]]) block(g, [x - 0.05, y - 0.25, -1.26], [x + 0.05, y + 0.2, -1.24], C.ink, 0.1, { flat: true });
	});
	structure("pinceaux_ruin_easel", 1, 2, (g) => {
		const e = scaled(g, 0, -0.45, 1, (h) => P.easel(h, 0, 0, 0.3, 0, 3));
		e.rotation.z = 0.35;
		block(g, [-0.35, 0, -0.2], [0.1, 0.05, 0.0], C.wood, 0.3);
	});
	structure("pinceaux_ruin_frame", 3, 2, (g) => {
		const f = scaled(g, 0, -0.7, 1, (h) => P.frame(h, 0, 0, 2.2, 1.6, 0, 0));
		f.rotation.x = -1.15;
		f.position.y = 0.05;
	});
	structure("pinceaux_ruin_lantern", 1, 2, (g) => {
		const post = block(g, [-0.45, 0.04, -0.55], [0.35, 0.12, -0.47], C.timber, 0.3);
		post.rotation.y = 0.4;
		P.lantern(g, 0.15, -0.35, -0.95, 1.1, C.paperDeep);
	});
	// The pieces : a floating paper lantern (the lamps of the streets : 1 x 2), a gold frame standing in the fields (a gateway : 3 x 3), wisteria
	// (3 x 4, its trunk alone a wall), a willow (3 x 4), lavender (1 x 2), an easel and its canvas (1 x 2), a floating rock (2 x 2), a shrine of
	// the frames (2 x 2), a pigment mill (3 x 4)
	structure("pinceaux_lantern", 1, 2, (g) => {
		P.lantern(g, 0, -0.45, 0, 1.15);
	});
	structure("pinceaux_frame", 3, 3, (g) => {
		P.frame(g, 0, -0.5, 2.4, 2.2, 0, 0);
	});
	structure("pinceaux_wisteria", 3, 4, (g) => {
		P.wisteria(g, 0, -0.55, 2.4, 0, 0.15);
	});
	structure("pinceaux_willow", 3, 4, (g) => {
		P.willow(g, 0, -0.55, 2.4);
	});
	structure("pinceaux_lavender", 1, 2, (g) => {
		P.lavender(g, 0, -0.45, 1.7);
	});
	structure("pinceaux_easel", 1, 2, (g) => {
		P.easel(g, 0, -0.45, 0, 0, 1);
	});
	structure("pinceaux_rock", 2, 2, (g) => {
		P.floating(g, 0, -0.55, 2.4, 0.45);
	});
	structure("pinceaux_shrine", 2, 2, (g) => {
		scaled(g, 0, -0.55, 0.75, (h) => P.shrine(h, 0, 0));
	});
	structure("pinceaux_mill", 3, 4, (g) => {
		scaled(g, 0, -1.0, 0.85, (h) => P.mill(h, 0, 0, 2.4));
	});

	return {
		root,
		views,
		pose(view) {
			for (const [name, g] of Object.entries(groups)) g.visible = name === view.part;
		},
	};
}
