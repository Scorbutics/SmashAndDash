// The cave under the frozen lake (World/Dungeon/Lake : what the season makes of its water ; SCRIPTING.md "The frozen lake"), its tiles in
// the projection of the map (page.html "oblique" ; 48 px a block), a whole cell each, added to the chipset of the cave (tools/assets/lake3d.sh :
// Resources/Dungeon/lac.png, dungeon::Tile LakeIce ...) :
//   ice      the water frozen : pale, its cracks, a sheen (walked on)
//   bed      a basin drained in summer : wet sand, pebbles, a puddle (walked on)
//   lily     the water of spring up to a ledge, lily pads packed over it (walked on)
//   leaves   a channel of autumn, its leaves heaped over the water (walked on)
//   icewall  a cascade frozen in winter : columns of ice from the rock (a wall)
//   thinice  the lake above in winter (Resources/Etude/lake_thin_ice.png, World/WorldStreamer stageLake) : a skin of ice, the dark water
//            under it, its cracks and holes (a wall : neither walked on nor sailed)
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const rand = S.random(31);
	const part = (group, mesh, x, y, z) => { mesh.position.set(x, y, z); group.add(mesh); return mesh; };
	const WATER = "#3e80a7", LEAVES = ["#d9822b", "#c0612e", "#e0a93a", "#b8452a", "#e6b84a"];

	const ice = new THREE.Group();
	part(ice, S.box(1.02, 0.05, 1.02, "#bfe0ee", 0.01, { flat: true }), 0, 0, 0);
	for (let k = 0; k < 4; k++) {
		const crack = S.box(0.3 + rand() * 0.3, 0.012, 0.018, "#7fb2cc", 0.01, { flat: true });
		crack.rotation.y = rand() * Math.PI;
		crack.userData.noInk = true;
		part(ice, crack, -0.3 + rand() * 0.6, 0.03, -0.3 + rand() * 0.6);
	}
	const sheen = S.box(0.34, 0.01, 0.06, "#f4fbff", 0.01, { flat: true });
	sheen.rotation.y = 0.6;
	sheen.userData.noInk = true;
	part(ice, sheen, 0.15, 0.035, -0.2);

	const bed = new THREE.Group();
	part(bed, S.box(1.02, 0.05, 1.02, "#a99a78", 0.01, { pattern: "dirt" }), 0, 0, 0);
	for (let k = 0; k < 7; k++) {
		const pebble = S.blob(0.04 + rand() * 0.04, 0.025, 0.035 + rand() * 0.03, k % 2 ? "#8a8276" : "#6e675d");
		part(bed, pebble, -0.42 + rand() * 0.84, 0.03, -0.42 + rand() * 0.84);
	}
	const puddle = S.blob(0.16, 0.008, 0.09, "#6f9fb8", { flat: true });
	puddle.userData.noInk = true;
	part(bed, puddle, -0.15, 0.03, 0.2);

	const lily = new THREE.Group();
	part(lily, S.box(1.02, 0.03, 1.02, WATER, 0.01, { flat: true }), 0, 0, 0);
	for (let k = 0; k < 9; k++) {
		const pad = S.blob(0.17, 0.012, 0.15, k % 2 ? "#5f9a34" : "#4f8a2c");
		pad.rotation.y = rand() * Math.PI;
		part(lily, pad, -0.33 + (k % 3) * 0.33 + (rand() - 0.5) * 0.08, 0.025, -0.33 + Math.floor(k / 3) * 0.33 + (rand() - 0.5) * 0.08);
	}
	part(lily, S.blob(0.05, 0.04, 0.05, "#f3d0e6"), 0.17, 0.06, -0.15);

	const leaves = new THREE.Group();
	part(leaves, S.box(1.02, 0.03, 1.02, WATER, 0.01, { flat: true }), 0, 0, 0);
	for (let k = 0; k < 34; k++) {
		const leaf = S.blob(0.11, 0.015, 0.07, LEAVES[k % LEAVES.length]);
		leaf.rotation.y = rand() * Math.PI;
		part(leaves, leaf, -0.44 + rand() * 0.88, 0.025 + k * 0.0015, -0.44 + rand() * 0.88);
	}

	const icewall = new THREE.Group();
	part(icewall, S.box(1.02, 0.04, 1.02, "#9fc8dc", 0.01, { flat: true }), 0, 0, 0);
	for (let k = 0; k < 6; k++) {
		const h = 0.5 + rand() * 0.5;
		const column = S.part(new THREE.CylinderGeometry(0.07 + rand() * 0.04, 0.12, h, 7), k % 2 ? "#d8eef7" : "#b4dcec");
		part(icewall, column, -0.4 + k * 0.16, h / 2, -0.15 + (rand() - 0.5) * 0.2);
	}

	const thinice = new THREE.Group();
	part(thinice, S.box(1.02, 0.03, 1.02, "#2f6f94", 0.01, { flat: true }), 0, 0, 0);
	part(thinice, S.box(1.0, 0.02, 1.0, "#9cc9df", 0.01, { flat: true }), 0, 0.03, 0);
	for (let k = 0; k < 3; k++) {
		const hole = S.blob(0.08 + rand() * 0.06, 0.01, 0.06 + rand() * 0.05, "#1f5576", { flat: true });
		part(thinice, hole, -0.3 + rand() * 0.6, 0.045, -0.3 + rand() * 0.6);
	}
	for (let k = 0; k < 7; k++) {
		const crack = S.box(0.25 + rand() * 0.35, 0.012, 0.02, "#2a5d7c", 0.01, { flat: true });
		crack.rotation.y = rand() * Math.PI;
		crack.userData.noInk = true;
		part(thinice, crack, -0.35 + rand() * 0.7, 0.05, -0.35 + rand() * 0.7);
	}

	const groups = { ice, bed, lily, leaves, icewall, thinice };
	for (const g of Object.values(groups)) {
		S.ink(g);
		root.add(g);
	}
	const U = 48;
	return {
		root,
		views: Object.keys(groups).map((name) => ({ name, size: [U, U], oblique: 0.8, target: [0, 0], key: name === "icewall", ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1), part: name })),
		pose(v) {
			for (const [name, g] of Object.entries(groups)) g.visible = v.part === name;
		},
	};
}
