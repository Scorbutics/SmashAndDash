// The title screen (StateTitle) in the look of the game : a meadow under a pale sky, rolling hills, trees, far mountains ;
// the clouds apart (a picture of their own, transparent : the game makes them drift over the sky). The hero over it is the
// big view of hero.js. tools/assets/title3d.sh writes them into Menu/title.
import { build as tree } from "./tree.js";
import { tuft } from "./grass.js";

export function build(THREE, S, options = {}) {
	const rand = S.random(23);
	const root = new THREE.Group();
	const land = new THREE.Group();
	const sky = new THREE.Group();
	root.add(land, sky);
	const add = (parent, m, x = 0, y = 0, z = 0) => { m.position.set(x, y, z); parent.add(m); return m; };

	// The meadow : a wide field of painted grass, its far edge under the hills
	const field = new THREE.Mesh(new THREE.PlaneGeometry(44, 40), S.toon("#8cc63a", { pattern: "grass", patches: true }));
	field.rotation.x = -Math.PI / 2;
	field.userData.noInk = true;
	add(land, field, 0, 0, -2);
	// A worn path towards the hills
	const path = new THREE.Shape();
	path.moveTo(-1.6, 7);
	path.bezierCurveTo(-0.6, 3, 1.8, 1, 0.6, -8);
	path.lineTo(1.2, -8);
	path.bezierCurveTo(2.6, 1, 0.6, 3, 0.4, 7);
	const dirt = new THREE.Mesh(new THREE.ShapeGeometry(path, 32), S.toon("#e0b066", { pattern: "dirt", side: THREE.DoubleSide }));
	dirt.rotation.x = Math.PI / 2;
	dirt.userData.noInk = true;
	add(land, dirt, 0, 0.01, 0);

	// The hills : two rows of soft green mounds, the far ones paler ; the mountains far behind, blue in the haze
	for (const [x, z, rx, ry, color] of [[-11, -9, 5, 2.2, "#7cba3a"], [-3, -10, 4.5, 1.6, "#86c240"], [5, -9.5, 5.5, 2.4, "#78b436"], [13, -10, 4.5, 1.9, "#82be3c"],
		[-7, -13, 6, 3.4, "#a6cf6a"], [3, -14, 7, 3.0, "#aed472"], [12, -13, 5, 3.6, "#a2cc66"]]) {
		add(land, S.blob(rx, ry, 3, color, { pattern: "grass" }), x, 0, z);
	}
	for (const [x, rx, ry] of [[-9, 3.6, 2.6], [1, 4.4, 3.4], [10, 3.8, 2.4]]) {
		const mountain = S.blob(rx, ry, 2.5, "#9cb8d8", { facets: true });
		mountain.userData.noInk = true;
		add(land, mountain, x, 0, -18);
		const snow = S.blob(rx * 0.32, ry * 0.18, 1.2, "#f4f6fa", { facets: true });
		snow.userData.noInk = true;
		add(land, snow, x, ry * 0.86, -17.4);
	}

	// Trees : a wood on the left hills, a few on the right, one tall near the hero
	const trees = [[-8.5, -7.2, 3.6, "green"], [-10.4, -8, 4.2, "gold"], [-6.6, -8.4, 3.2, "green"], [-12.5, -6.4, 4.6, "green"],
		[7.4, -7.6, 3.4, "orange"], [9.6, -8.2, 3.8, "green"], [-5.2, -2.6, 4.8, "green"], [11.5, -4.5, 4.4, "gold"]];
	trees.forEach(([x, z, height, kind], i) => {
		const t = tree(THREE, S, { seed: 31 + i * 7, height, kind }).root;
		add(land, t, x, 0, z);
	});
	// Tufts and rocks on the meadow
	for (let i = 0; i < 34; i++) {
		const t = tuft(THREE, S, rand, 7);
		t.scale.setScalar(0.7 + rand() * 0.5);
		add(land, t, (rand() - 0.5) * 22, 0, -6 + rand() * 11);
	}
	for (const [x, z, r] of [[3.4, 1.2, 0.45], [4.1, 1.6, 0.28], [-3.8, -4.4, 0.35]]) {
		const rock = S.clump(r, "#dcd4c2", rand, 0);
		rock.scale.y = 0.7;
		add(land, rock, x, r * 0.3, z);
	}

	// The clouds : puffs of white clumps, flat beneath
	const cloud = (x, y, size) => {
		const group = new THREE.Group();
		const puffs = 4 + Math.floor(rand() * 3);
		for (let i = 0; i < puffs; i++) {
			const r = size * (0.5 + rand() * 0.5) * (i === Math.floor(puffs / 2) ? 1.3 : 1);
			const puff = S.blob(r, r * 0.8, r * 0.7, "#ffffff", { flat: true });
			add(group, puff, (i - puffs / 2) * size * 0.7, rand() * size * 0.3, 0);
		}
		add(sky, group, x, y, 0);
	};
	cloud(-10, 1.2, 0.9);
	cloud(-3, 2.4, 0.7);
	cloud(4, 0.8, 1.0);
	cloud(11, 2.0, 0.8);
	S.ink(root);

	const brush = Number(options.brush ?? 1);
	return {
		root,
		views: [
			// The backdrop : the size of the screen of the game (gamesettings.ini : 35 x 20 blocks of 32 px)
			{ name: "backdrop", size: [1120, 640], span: 9.5, target: [0, 3.2, 0], elevation: 9, background: "#a9d6f2", ink: 1.4, brush, supersample: 2, shadows: 24 },
			// The clouds : a band as wide as the screen, transparent around them
			{ name: "clouds", size: [1120, 220], span: 4.2, target: [0, 1.6, 0], elevation: 0, ink: 1.2, brush, supersample: 2 },
		],
		pose(view) {
			land.visible = view.name === "backdrop";
			sky.visible = view.name === "clouds";
		},
	};
}
