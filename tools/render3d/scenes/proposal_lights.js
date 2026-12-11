// A design proposal : the lights of the streets of the Racines and of the Marées in place of the game's iron lamp (renders only) : three
// options each, a view a light, 1 x 2 blocks at the camera of the map, on the colour key, from the kits of the lands' approved designs.
//   node tools/render3d/render.mjs proposal_lights --option brush=1 --out build/design/lights
import { build as racines } from "../pack/racines/scenes/proposal_racines.js";
import { build as marees } from "../pack/marees/scenes/proposal_marees.js";

const OBLIQUE = 0.8;
const U = 48;

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const { kit: R } = racines(THREE, S, { ...options, kit: 1 });
	const { kit: M } = marees(THREE, S, { ...options, city: 1, kit: 1 });
	const RC = R.C, MC = M.C;
	const { add, mesh } = R;
	const groups = {};
	const views = [];
	const light = (name, w, h, make) => {
		const g = new THREE.Group();
		g.visible = false;
		root.add(g);
		make(g);
		S.ink(g);
		groups[name] = g;
		const height = h * U, py0 = height - 3;
		views.push({ name, size: [w * U, height], oblique: OBLIQUE, target: [0, -(py0 - height / 2) / U], key: true, ink: 1.2, wash: 0.4,
			supersample: 4, part: name, shadows: 4, shadowCenter: [0, 1.5, -0.6] });
	};
	// Flames : three cones, red, orange, yellow
	const flames = (parent, x, y, z, s = 1) => {
		for (const [r, hgt, c, dx] of [[0.17, 0.34, RC.flowers[0], -0.03], [0.12, 0.46, RC.flowers[1], 0.04], [0.07, 0.38, RC.flowers[2], 0]]) {
			R.plain(add(parent, mesh(new THREE.ConeGeometry(r * s, hgt * s, 7), c, { flat: true }), x + dx * s, y + hgt * s / 2, z));
		}
	};

	// ---- the Racines
	// A torch : a tall pole of dark wood, a liana around it, a basket of fire on top
	light("racines_torch", 1, 2, (g) => {
		const h = 1.25;
		add(g, mesh(new THREE.CylinderGeometry(0.05, 0.07, h, 8), RC.bark, { steps: 3 }), 0, h / 2, -0.45);
		for (let k = 0; k < 3; k++) R.block(g, [-0.075, 0.3 + k * 0.32, -0.52], [0.075, 0.36 + k * 0.32, -0.38], RC.band, 0.3);
		add(g, mesh(new THREE.CylinderGeometry(0.17, 0.08, 0.16, 10), RC.thatch[2], { steps: 3 }), 0, h + 0.05, -0.45);
		flames(g, 0, h + 0.12, -0.45, 0.8);
		R.liana(g, [[0.02, h - 0.1, -0.4], [0.08, 0.8, -0.38], [-0.06, 0.45, -0.38], [0.05, 0.05, -0.36]]);
		R.block(g, [-0.16, 0, -0.6], [0.16, 0.08, -0.3], RC.stoneDeep, 0.3);
	});
	// A fire bowl : a wide basin of carved stone on its foot, its fire low
	light("racines_bowl", 1, 2, (g) => {
		R.block(g, [-0.16, 0, -0.6], [0.16, 0.12, -0.3], RC.stoneDeep, 0.2);
		R.block(g, [-0.1, 0.12, -0.52], [0.1, 0.62, -0.38], RC.stone, 0.15);
		R.fretWall(g, -0.09, 0.3, -0.37, 1, 0.18);
		add(g, mesh(new THREE.CylinderGeometry(0.22, 0.1, 0.2, 14), RC.stoneLight, { steps: 3 }), 0, 0.72, -0.45);
		flames(g, 0, 0.78, -0.45, 1.35);
		R.moss(g, 0.1, 0.5, -0.38, 0.06);
	});
	// A stone lantern : a carved block, a window of fire in it, a stepped cap
	light("racines_lantern", 1, 2, (g) => {
		R.block(g, [-0.2, 0, -0.65], [0.2, 0.12, -0.25], RC.stoneDeep, 0.2);
		R.block(g, [-0.1, 0.12, -0.55], [0.1, 0.62, -0.35], RC.stone, 0.15);
		R.block(g, [-0.22, 0.62, -0.62], [0.22, 1.02, -0.28], RC.stone, 0.1);
		R.block(g, [-0.15, 0.67, -0.29], [0.15, 0.97, -0.25], RC.opening, 0.2, { flat: true });
		R.block(g, [-0.12, 0.69, -0.26], [0.12, 0.95, -0.23], RC.flowers[1], 0.3, { flat: true });
		R.block(g, [-0.07, 0.72, -0.24], [0.07, 0.9, -0.21], RC.flowers[2], 0.3, { flat: true });
		R.block(g, [-0.26, 1.02, -0.66], [0.26, 1.1, -0.24], RC.stoneDeep, 0.15);
		R.block(g, [-0.18, 1.1, -0.58], [0.18, 1.18, -0.32], RC.stoneLight, 0.15);
		R.block(g, [-0.09, 1.18, -0.5], [0.09, 1.26, -0.4], RC.stone, 0.2);
		R.moss(g, -0.15, 1.1, -0.45, 0.08);
	});

	// ---- the Marées
	// The pearl lantern of their design : a slender post, a gold cup, a glowing orb
	light("marees_lantern", 1, 2, (g) => {
		M.lantern(g, 0, 0, -0.45, 1.15);
		add(g, mesh(new THREE.CylinderGeometry(0.16, 0.2, 0.08, 12), MC.pearlShade, { steps: 3 }), 0, 0.04, -0.45);
		add(g, mesh(new THREE.TorusGeometry(0.05, 0.018, 6, 12), MC.aqua, { steps: 3 }), 0, 0.6, -0.45).rotation.x = Math.PI / 2;
	});
	// A crystal on a pillar : a short pillar of pearl stone, an aqua band, the glowing crystals on top
	light("marees_crystal", 1, 2, (g) => {
		add(g, mesh(new THREE.CylinderGeometry(0.13, 0.17, 0.7, 10), MC.pearl, { steps: 3 }), 0, 0.35, -0.45);
		add(g, mesh(new THREE.CylinderGeometry(0.15, 0.15, 0.08, 10), MC.aqua, { steps: 3 }), 0, 0.5, -0.45);
		add(g, mesh(new THREE.CylinderGeometry(0.2, 0.14, 0.08, 12), MC.gold, { steps: 3 }), 0, 0.74, -0.45);
		M.crystal(g, 0, 0.78, -0.45, 0.6);
	});
	// A shell lamp : a curved pole of driftwood, a scallop shell hanging from it, its glow
	light("marees_shell", 1, 2, (g) => {
		const curve = new THREE.CatmullRomCurve3([[0.1, 0, -0.45], [0.14, 0.5, -0.45], [0.04, 0.95, -0.45], [-0.06, 1.1, -0.45]].map((p) => new THREE.Vector3(...p)));
		add(g, mesh(new THREE.TubeGeometry(curve, 16, 0.045, 6), MC.woodPale, { steps: 3 }));
		// (a scallop shell open upward, its ribs, holding a glowing pearl)
		const cup = new THREE.Group();
		for (let k = 0; k < 7; k++) {
			const rib = mesh(new THREE.ConeGeometry(0.06, 0.3, 4), k % 2 ? MC.shell : MC.coral[1], { facets: true });
			rib.position.set(0, 0.13, 0);
			const arm = new THREE.Group();
			arm.add(rib);
			arm.rotation.z = (k - 3) * 0.26;
			cup.add(arm);
		}
		add(g, cup, -0.06, 1.08, -0.45);
		add(g, mesh(new THREE.SphereGeometry(0.09, 12, 8), MC.glowCore, { flat: true }), -0.06, 1.24, -0.45);
		add(g, mesh(new THREE.CylinderGeometry(0.15, 0.19, 0.08, 10), MC.rock, { steps: 3 }), 0.1, 0.04, -0.45);
	});

	return {
		root,
		views,
		pose(view) {
			for (const [name, g] of Object.entries(groups)) g.visible = name === view.part;
		},
	};
}
