// Herbizarre (Ivysaur), in the manner of Cube World : the quadruped of the line grown, bluer, a sterner brow, pointed
// ears, and its signature : the pink bud on a short trunk among four big leaves spread over its back
import { sheet } from "./common.js";
import { quadruped, flat } from "./bulbasaur_line.js";

export function build(THREE, S, options = {}) {
	const m = quadruped(THREE, S, { k: 1.22, skin: "#62bcae", spot: "#2a7e72", earInside: "#4aa494", pale: "#98dccc", brow: "#2a5e56", ears: 1.25, legs: 1.1 });
	const { root, plant } = m;
	const leaf = "#4fb03c", leafDeep = "#357e2a", trunk = "#9a6a44";
	// The trunk : a short brown block, wider at its root
	const base = S.box(0.34, 0.1, 0.34, trunk, 0.45);
	base.position.y = 0.04;
	plant.add(base);
	const stem = S.box(0.2, 0.16, 0.2, trunk, 0.4);
	stem.position.y = 0.14;
	plant.add(stem);
	// The four leaves : long flat blocks spread over the back, their tips drooping, a darker vein
	const leaves = [];
	for (const a of [0, 1, 2, 3]) {
		const g = new THREE.Group();
		g.rotation.y = a * Math.PI / 2 + Math.PI / 4;
		g.position.y = 0.12;
		const inner = S.box(0.32, 0.05, 0.28, leaf, 0.4);
		inner.position.set(0, 0.02, 0.2);
		inner.rotation.x = -0.12;
		g.add(inner);
		const outer = S.box(0.24, 0.045, 0.2, leaf, 0.4);
		outer.position.set(0, -0.04, 0.4);
		outer.rotation.x = 0.35;
		g.add(outer);
		flat(S, g, 0.035, 0.01, 0.3, leafDeep, [0, 0.05, 0.2], [-0.12, 0, 0]);
		plant.add(g);
		leaves.push(g);
	}
	// The bud : pink, its sepals green under it, closed to a point
	const bud = new THREE.Group();
	bud.position.y = 0.24;
	plant.add(bud);
	const pink = "#f07aa2", pinkDeep = "#c84e7c";
	const body = S.box(0.3, 0.26, 0.3, pink, 0.5);
	body.position.y = 0.13;
	bud.add(body);
	const top = S.box(0.18, 0.14, 0.18, pink, 0.5);
	top.position.y = 0.3;
	bud.add(top);
	const point = S.box(0.08, 0.08, 0.08, pinkDeep, 0.45);
	point.position.y = 0.39;
	bud.add(point);
	for (const a of [0, 1, 2, 3]) {
		const g = new THREE.Group();
		g.rotation.y = a * Math.PI / 2;
		flat(S, g, 0.03, 0.22, 0.02, pinkDeep, [0, 0.16, 0.152]);
		const sepal = S.box(0.14, 0.12, 0.06, leaf, 0.45);
		sepal.position.set(0, 0.04, 0.15);
		sepal.rotation.x = -0.25;
		g.add(sepal);
		bud.add(g);
	}
	S.ink(root);

	const views = sheet(S, "herbizarre", 40, options, { span: 1.55, y: 0.5 });
	return {
		root, views,
		pose(view) {
			m.pose(view);
			// The leaves flap a little with the steps
			const s = view.column === 1 || view.column === undefined ? 0 : 1;
			leaves.forEach((g, i) => { g.rotation.x = (i % 2 ? 1 : -1) * s * 0.06; });
		},
	};
}
