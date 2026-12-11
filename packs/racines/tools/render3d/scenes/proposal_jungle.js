// A design proposal : the tiles a jungle land of an old culture could draw in place of the meadow's (the look of the Racines,
// tools/worldgen/looks/racines.json, today the meadow's shapes in its colours). Renders only, no tile : a plate a family, 5 x 4 blocks
// in the projection of the map, from the kit of the approved design of the Racines (scenes/proposal_racines.js).
//   node tools/render3d/render.mjs proposal_jungle --option brush=1 --out build/design/jungle
import { build as racines } from "./proposal_racines.js";

const OBLIQUE = 0.8;

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const { kit: R } = racines(THREE, S, { ...options, kit: 1 });
	const { C, add, mesh, block, plain, flat, ellipse, poly } = R;
	const rand = S.random(77);
	const mat = (color, o = {}) => S.toon(color, o);
	const ground = (parent, w, d, color, pattern = "grass") => {
		const m = new THREE.Mesh(new THREE.PlaneGeometry(w, d), mat(color, { pattern }));
		m.rotation.x = -Math.PI / 2;
		m.userData.noInk = true;
		m.userData.noShadow = true;
		parent.add(m);
		return m;
	};
	const water = (parent, shape, color = C.water, y = 0.012) => {
		const m = flat(parent, shape, mat(color, { flat: true }), y);
		return m;
	};
	const views = [];
	let slot = 0;
	const plate = (name, w = 5, d = 4, tz = 0) => {
		const g = new THREE.Group();
		const x = 100 + slot * 20;
		slot++;
		g.position.set(x, 0, 0);
		ground(g, w + 6, d + 6, C.ground);
		root.add(g);
		views.push({ name, size: [w * 48, d * 48], oblique: OBLIQUE, target: [x, tz], key: false, background: C.ground, ink: 1.5, wash: 0.45,
			supersample: 3, shadows: 8, shadowCenter: [x, 0, 0] });
		return g;
	};
	// Leaf litter : flat patches of brown and deep green on the floor of the forest
	const litter = (g, n, rx = 2.4, rz = 1.8) => {
		for (let i = 0; i < n; i++) {
			const x = (rand() - 0.5) * rx * 2, z = (rand() - 0.5) * rz * 2;
			flat(g, ellipse(x, z, 0.08 + rand() * 0.12, 0.05 + rand() * 0.07, 0.2, 8), mat(rand() < 0.5 ? "#8a6a32" : "#3f862c", { flat: true }), 0.006);
		}
	};

	// 1. The ceiba (in place of the broadleaf tree) : the giant tree on its fins, a strangler fig's roots down its trunk
	{
		const g = plate("ceiba", 5, 6, -1.0);
		flat(g, ellipse(0, 0.3, 2.2, 1.4, 0.15), mat(C.groundDeep, { pattern: "grass" }), 0.003);
		litter(g, 30);
		R.giant(g, 0, 0.5, 4.2);
		for (let k = 0; k < 4; k++) {
			const a = k * 1.6 + 0.4;
			R.liana(g, [[Math.cos(a) * 0.3, 2.6, 0.5 + Math.sin(a) * 0.3], [Math.cos(a + 0.8) * 0.36, 1.7, 0.5 + Math.sin(a + 0.8) * 0.36], [Math.cos(a + 1.6) * 0.4, 0.8, 0.5 + Math.sin(a + 1.6) * 0.4], [Math.cos(a + 1.9) * 0.7, 0.02, 0.5 + Math.sin(a + 1.9) * 0.6]], false);
		}
		R.fern(g, -1.6, 1.3, 0.9);
		R.bigLeaf(g, 1.7, 1.2, 0.9);
	}
	// 2. The undergrowth (in place of the tall grass, where the wild chromis hide) : ferns, big leaves, a bromeliad
	{
		const g = plate("undergrowth");
		litter(g, 20);
		for (let i = 0; i < 4; i++) for (let j = 0; j < 3; j++) {
			const x = -1.8 + i * 1.2 + (rand() - 0.5) * 0.3, z = -1.0 + j * 1.0 + (rand() - 0.5) * 0.3;
			const r = rand();
			if (r < 0.45) R.fern(g, x, z, 0.85);
			else if (r < 0.8) R.bigLeaf(g, x, z, 0.8);
			else {
				// a bromeliad : a rosette of stiff leaves, its red heart
				R.crown(g, x, 0.02, z, 10, 0.42, 0.07, ["#6aae34", "#3f9a30"], 1.2, 0.6);
				add(g, S.blob(0.08, 0.12, 0.08, "#e8463c"), x, 0.14, z);
			}
		}
	}
	// 3. The sacbe (in place of the dirt path) : a raised white causeway of lime, its kerbs of stone
	{
		const g = plate("sacbe");
		litter(g, 16);
		block(g, [-3, 0, -0.75], [3, 0.16, 0.75], "#f2e8cc", 0.04, { pattern: "dirt" });
		for (const s of [-1, 1]) for (let k = 0; k < 12; k++) block(g, [-3 + k * 0.5, 0, s * 0.75 - 0.1], [-2.52 + k * 0.5, 0.22, s * 0.75 + 0.1], k % 2 ? C.stone : C.stoneLight, 0.15);
		R.moss(g, -1.2, 0.22, 0.75, 0.12);
		R.fern(g, 1.6, 1.5, 0.7);
		R.fern(g, -2.0, -1.5, 0.7);
		R.flowers(g, 0.4, -1.4);
	}
	// 4. The karst cliff (in place of the cliff) : squared limestone in courses, a frieze, lianas and roots over its face, ferns on its rim
	{
		const g = plate("karst", 5, 4, -0.5);
		const top = 1.2;
		block(g, [-3, top - 0.02, -3], [3, top, -0.6], C.ground, 0.02, { pattern: "grass" });
		for (let c = 0; c < 3; c++) for (let k = 0; k < 7; k++) {
			const x0 = -3 + k * 0.86 + (c % 2) * 0.43 - 0.43;
			block(g, [x0, c * 0.4, -0.75 - rand() * 0.05], [x0 + 0.84, c * 0.4 + 0.39, -0.6 + rand() * 0.06], rand() < 0.3 ? C.stoneLight : C.stone, 0.1);
		}
		R.fretWall(g, -2.4, 0.86, -0.56, 5, 0.34);
		R.liana(g, [[-1.6, top, -0.55], [-1.5, 0.8, -0.5], [-1.7, 0.4, -0.48], [-1.55, 0.02, -0.4]]);
		R.liana(g, [[0.9, top, -0.55], [1.0, 0.7, -0.5], [0.85, 0.2, -0.45]]);
		R.moss(g, -0.4, top, -0.62, 0.2);
		R.moss(g, 2.1, 0.8, -0.55, 0.14);
		R.fern(g, -2.4, -1.0, 0.8);
		R.crown(g, 1.8, top, -1.0, 8, 0.7, 0.13, C.fern, 0.9, 1.1);
		R.fern(g, 0.2, 1.0, 0.7);
		litter(g, 10, 2.4, 0.6);
	}
	// 5. The cenote (a new water) : a round well in the limestone, its water deep and clear, lianas hanging in it
	{
		const g = plate("cenote");
		litter(g, 16);
		const rx = 1.5, rz = 1.1;
		water(g, ellipse(0, 0.1, rx, rz, 0.06), "#2c3a8c", 0.01);
		water(g, ellipse(0.2, 0.3, rx * 0.6, rz * 0.5, 0.1), "#4a7ad8", 0.014);
		water(g, ellipse(0.35, 0.4, rx * 0.25, rz * 0.2, 0.1), "#8fd0e8", 0.018);
		const n = 26;
		for (let i = 0; i < n; i++) {
			const a = (i / n) * Math.PI * 2;
			const b = S.box(0.42, 0.34, 0.3, rand() < 0.3 ? C.stoneLight : C.stone, 0.25, { steps: 3 });
			b.rotation.y = -a;
			add(g, b, Math.cos(a) * (rx + 0.15), 0.12, 0.1 + Math.sin(a) * (rz + 0.15));
			if (rand() < 0.35) R.moss(g, Math.cos(a) * (rx + 0.15), 0.29, 0.1 + Math.sin(a) * (rz + 0.15), 0.1);
		}
		for (const [x, z] of [[-0.6, -0.9], [0.5, -1.0], [1.1, -0.6]]) R.liana(g, [[x, 0.3, z - 0.15], [x + 0.05, 0.12, z + 0.05], [x, 0.03, z + 0.25]]);
		R.fern(g, -2.0, -1.2, 0.8);
		R.bigLeaf(g, 2.1, 1.3, 0.8);
	}
	// 6. The swamp shore (in place of the bank) : water lilies, the arching roots of a mangrove, reeds
	{
		const g = plate("mangrove");
		water(g, poly([[-3, -0.3], [3, -0.6], [3, 3], [-3, 3]]), C.water, 0.01);
		for (let i = 0; i < 9; i++) {
			const x = -2.2 + rand() * 4.4, z = 0.3 + rand() * 1.4, r = 0.14 + rand() * 0.1;
			const pts = [];
			for (let k = 0; k <= 14; k++) { const a = 0.4 + (k / 14) * (Math.PI * 2 - 0.5); pts.push([x + Math.cos(a) * r, z + Math.sin(a) * r * 0.8]); }
			pts.push([x, z]);
			S.ink(flat(g, poly(pts), mat(rand() < 0.5 ? "#6aae34" : "#4f9a2c", { flat: true }), 0.02), 0.4);
			if (rand() < 0.35) add(g, S.blob(0.05, 0.04, 0.05, "#f4b8d0"), x + 0.04, 0.05, z);
		}
		// the mangrove : a trunk raised on arching roots in the water
		const tree = new THREE.Group();
		for (let k = 0; k < 7; k++) {
			const a = (k / 7) * Math.PI * 2;
			const curve = new THREE.QuadraticBezierCurve3(new THREE.Vector3(0, 0.9, 0), new THREE.Vector3(Math.cos(a) * 0.55, 0.9, Math.sin(a) * 0.45), new THREE.Vector3(Math.cos(a) * 0.75, 0, Math.sin(a) * 0.6));
			tree.add(mesh(new THREE.TubeGeometry(curve, 10, 0.045, 5), C.bark, { steps: 3 }));
		}
		add(tree, mesh(new THREE.CylinderGeometry(0.12, 0.16, 1.0, 8), C.trunk, { steps: 3 }), 0, 1.35, 0);
		for (let k = 0; k < 6; k++) add(tree, S.blob(0.5, 0.3, 0.45, C.leaves[k % 3]), Math.cos(k) * 0.4, 1.9 + (k % 2) * 0.25, Math.sin(k) * 0.3);
		add(g, tree, 1.2, 0, 0.6);
		for (let i = 0; i < 6; i++) add(g, mesh(new THREE.CylinderGeometry(0.012, 0.018, 0.5 + rand() * 0.3, 4), "#8a9a3c", { steps: 3 }), -2.4 + rand() * 1.2, 0.3, 0.0 + rand() * 0.4);
		R.fern(g, -1.4, -1.3, 0.8);
	}
	// 7. The objects : a cacao tree with its pods, a stone jaguar on its altar, a low wall with its frieze
	{
		const g = plate("objects");
		litter(g, 18);
		// the cacao : a short trunk, a dark crown, its pods on the trunk
		const cacao = new THREE.Group();
		add(cacao, mesh(new THREE.CylinderGeometry(0.08, 0.11, 1.2, 8), C.bark, { steps: 3 }), 0, 0.6, 0);
		for (let k = 0; k < 5; k++) add(cacao, S.blob(0.42, 0.28, 0.38, k % 2 ? C.leaves[2] : C.leaves[1]), Math.cos(k * 1.3) * 0.3, 1.35 + (k % 2) * 0.15, Math.sin(k * 1.3) * 0.25);
		for (let k = 0; k < 4; k++) {
			const pod = S.blob(0.06, 0.11, 0.06, k % 2 ? "#e8a032" : "#c8563c");
			add(cacao, pod, Math.cos(k * 1.7) * 0.12, 0.55 + k * 0.12, Math.sin(k * 1.7) * 0.12 + 0.04);
		}
		add(g, cacao, -1.8, 0, 0.2);
		// the jaguar : a crouching beast of stone on a plinth, its spots carved
		const jag = new THREE.Group();
		block(jag, [-0.45, 0, -0.3], [0.45, 0.3, 0.3], C.stoneDeep, 0.1);
		R.fretWall(jag, -0.4, 0.06, 0.31, 3, 0.26);
		add(jag, S.blob(0.36, 0.2, 0.18, C.stone), 0, 0.48, 0);
		add(jag, S.blob(0.17, 0.16, 0.16, C.stone), 0.34, 0.66, 0.02);
		for (const s of [-1, 1]) add(jag, S.blob(0.05, 0.05, 0.03, C.stone), 0.34, 0.8, s * 0.09);
		for (const [x, z] of [[-0.25, 0.12], [0.2, 0.12]]) block(jag, [x - 0.05, 0.3, z - 0.05], [x + 0.05, 0.4, z + 0.05], C.stone, 0.3);
		for (let k = 0; k < 6; k++) add(jag, S.blob(0.03, 0.02, 0.03, C.joint), -0.25 + k * 0.09, 0.6, 0.12 + (k % 2) * 0.03);
		R.moss(jag, -0.2, 0.62, 0, 0.1);
		add(g, jag, 0.2, 0, -0.2);
		// the wall : low courses and their frieze, broken at one end
		R.wall(g, 0.9, 2.8, 1.2, 1, 0.4, 0.4, true);
		R.moss(g, 2.6, 0.42, 1.2, 0.12);
		R.flowers(g, -0.6, 1.3);
	}
	// 8. The village ground (in place of the cobbles) : stucco floors cracked by the roots, a hearth of three stones, a grinding stone
	{
		const g = plate("stucco");
		flat(g, ellipse(0, 0, 2.3, 1.6, 0.08), mat("#efe2c0", { pattern: "plaster", flat: true }), 0.004);
		for (let k = 0; k < 4; k++) {
			const a = k * 1.4;
			const curve = new THREE.CatmullRomCurve3([[Math.cos(a) * 2.4, 0, Math.sin(a) * 1.7], [Math.cos(a + 0.2) * 1.5, 0.03, Math.sin(a + 0.2) * 1.0], [Math.cos(a + 0.5) * 0.9, 0, Math.sin(a + 0.5) * 0.6]].map((p) => new THREE.Vector3(...p)));
			add(g, mesh(new THREE.TubeGeometry(curve, 12, 0.05, 5), C.trunk, { steps: 3 }));
		}
		for (let k = 0; k < 3; k++) add(g, S.box(0.22, 0.16, 0.2, C.stoneDeep, 0.3, { steps: 3 }), -0.8 + Math.cos(k * 2.1) * 0.22, 0.08, 0.2 + Math.sin(k * 2.1) * 0.2);
		add(g, S.blob(0.12, 0.05, 0.12, "#3a2a1e"), -0.8, 0.03, 0.2);
		block(g, [0.6, 0, -0.1], [1.2, 0.16, 0.25], C.stoneDeep, 0.2);
		add(g, S.blob(0.18, 0.05, 0.06, C.stone), 0.9, 0.2, 0.07);
		add(g, S.blob(0.14, 0.12, 0.14, "#c8563c"), 1.5, 0.12, -0.6);
		add(g, S.blob(0.11, 0.1, 0.11, "#9a3e2c"), 1.75, 0.1, -0.35);
		R.fern(g, -2.3, -1.4, 0.7);
		R.bigLeaf(g, 2.3, 1.4, 0.7);
	}

	S.ink(root);
	void plain;
	return { root, views };
}
