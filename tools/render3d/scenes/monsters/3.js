// Florizarre (Venusaur), in the manner of Cube World : the quadruped of the line, heavy, its front legs thick, a stern
// brow, and its signature : the big pink flower open on its back (five petals spotted white, a yellow heart), on a
// brown trunk among drooping dark green fronds
import { sheet } from "./common.js";
import { quadruped, flat } from "./bulbasaur_line.js";

export function build(THREE, S, options = {}) {
	const m = quadruped(THREE, S, { k: 1.5, skin: "#56b2a4", spot: "#26766c", earInside: "#4a9e92", pale: "#8ed4c4", brow: "#24544e", headSize: 0.94, frontLegs: 1.25, legs: 1.15, ears: 1.2 });
	const { root, plant } = m;
	const leaf = "#3e9c34", leafDeep = "#2a6e24", trunk = "#8e5e3a";
	// The trunk
	const base = S.box(0.46, 0.12, 0.46, trunk, 0.45);
	base.position.y = 0.05;
	plant.add(base);
	const stem = S.box(0.26, 0.2, 0.26, trunk, 0.4);
	stem.position.y = 0.18;
	plant.add(stem);
	// The fronds : five dark leaves drooping over the back
	const fronds = [];
	for (let a = 0; a < 5; a++) {
		const g = new THREE.Group();
		g.rotation.y = (a + 0.5) * Math.PI * 2 / 5;
		g.position.y = 0.2;
		const inner = S.box(0.26, 0.045, 0.26, leaf, 0.4);
		inner.position.set(0, -0.02, 0.24);
		inner.rotation.x = 0.25;
		g.add(inner);
		const outer = S.box(0.2, 0.04, 0.16, leaf, 0.4);
		outer.position.set(0, -0.1, 0.4);
		outer.rotation.x = 0.6;
		g.add(outer);
		flat(S, g, 0.03, 0.01, 0.24, leafDeep, [0, 0.01, 0.24], [0.25, 0, 0]);
		plant.add(g);
		fronds.push(g);
	}
	// The flower : five wide pink petals, cupped up a little, white spots, the yellow heart
	const flower = new THREE.Group();
	flower.position.y = 0.32;
	plant.add(flower);
	const pink = "#f27494", pinkDeep = "#d04e74";
	for (let a = 0; a < 5; a++) {
		const g = new THREE.Group();
		g.rotation.y = a * Math.PI * 2 / 5;
		const petal = S.box(0.3, 0.06, 0.34, pink, 0.45);
		petal.position.set(0, 0.03, 0.24);
		petal.rotation.x = -0.28;
		g.add(petal);
		const tip = S.box(0.22, 0.05, 0.1, pink, 0.45);
		tip.position.set(0, 0.1, 0.43);
		tip.rotation.x = -0.5;
		g.add(tip);
		flat(S, g, 0.06, 0.01, 0.06, S.PAL.white, [-0.06, 0.08, 0.26], [-0.28, 0, 0]);
		flat(S, g, 0.05, 0.01, 0.05, S.PAL.white, [0.07, 0.1, 0.33], [-0.28, 0, 0]);
		flat(S, g, 0.03, 0.01, 0.2, pinkDeep, [0, 0.07, 0.18], [-0.28, 0, 0]);
		flower.add(g);
	}
	const heart = S.box(0.22, 0.14, 0.22, "#f2c43a", 0.5);
	heart.position.y = 0.06;
	flower.add(heart);
	const core = S.box(0.12, 0.08, 0.12, "#c9862a", 0.5);
	core.position.y = 0.14;
	flower.add(core);
	S.ink(root);

	const views = sheet(S, "florizarre", 40, options, { span: 1.9, y: 0.62 });
	return {
		root, views,
		pose(view) {
			m.pose(view);
			const s = view.column === 1 || view.column === undefined ? 0 : (view.column === 0 ? 1 : -1);
			fronds.forEach((g, i) => { g.rotation.x = (i % 2 ? 1 : -1) * s * 0.06; });
			flower.rotation.y = s * 0.05;
		},
	};
}
