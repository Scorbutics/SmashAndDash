// The charcoal kiln (the Etude of the Racines and the Forges, the crossing between their lands : SCRIPTING.md "The Etudes"), its cells in the
// projection of the map (page.html "oblique" ; 48 px a block), as the game draws them (Resources/Etude : chunks::Floor, each a whole cell, its
// ground replaced ; the ravine and the thicket solid) :
//   ravine   a block of the ravine on the side of the Racines : its dark far below, rubble at its bottom (a wall)
//   vines    a block of the bridge of vines over it, grown in spring (walked on)
//   thicket  a block of the thicket of brambles on the side of the Forges : thorny arches over dark earth, a few berries (a wall)
//   ashes    a block of the thicket burnt (walked on) : charred ground, a few embers
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const K = { rock: "#8a7f72", rockDark: "#3a342e", deep: "#020202", vine: "#5f9a34", vineDark: "#3e6e22", leaf: "#8cc84a", ash: "#57514b", ashPale: "#8a847c", ember: "#f08a3a" };
	const part = (group, mesh, x, y, z) => { mesh.position.set(x, y, z); group.add(mesh); return mesh; };

	// The ravine : its dark far below, rubble at its bottom (the same bottom as under the vines)
	const rand = S.random(7);
	const bottom = (group) => {
		part(group, S.box(1.02, 0.02, 1.02, "#141110", 0.01, { flat: true }), 0, -0.01, 0);
		for (let k = 0; k < 7; k++) {
			const stone = S.blob(0.06 + rand() * 0.07, 0.04, 0.05 + rand() * 0.05, k % 2 ? K.rockDark : "#35302b");
			stone.userData.noInk = true;
			part(group, stone, -0.42 + rand() * 0.84, 0.01, -0.42 + rand() * 0.84);
		}
	};
	const ravine = new THREE.Group();
	bottom(ravine);
	// The bridge of vines : ropes of twisted stems across, leaves along them
	const vines = new THREE.Group();
	bottom(vines);
	for (let k = 0; k < 5; k++) {
		const stem = S.part(new THREE.CylinderGeometry(0.045, 0.045, 1.02, 8), k % 2 ? K.vine : K.vineDark);
		stem.rotation.z = Math.PI / 2;
		part(vines, stem, 0, 0.07, -0.4 + k * 0.2);
	}
	for (let k = 0; k < 14; k++) {
		const leaf = S.blob(0.07, 0.02, 0.045, K.leaf);
		leaf.rotation.y = rand() * Math.PI;
		part(vines, leaf, -0.45 + rand() * 0.9, 0.12, -0.42 + rand() * 0.84);
	}
	// The ashes : charred ground, black stumps of the thicket, a few embers
	const ashes = new THREE.Group();
	part(ashes, S.box(1, 0.06, 1, K.ash, 0.05, { pattern: "dirt" }), 0, 0, 0);
	for (let k = 0; k < 6; k++) {
		const heap = S.blob(0.1 + rand() * 0.06, 0.03, 0.08, K.ashPale);
		part(ashes, heap, -0.4 + rand() * 0.8, 0.04, -0.4 + rand() * 0.8);
	}
	for (let k = 0; k < 3; k++) {
		const stump = S.part(new THREE.CylinderGeometry(0.03, 0.05, 0.16, 6), K.deep);
		part(ashes, stump, -0.3 + rand() * 0.6, 0.1, -0.3 + rand() * 0.6);
	}
	for (let k = 0; k < 4; k++) {
		const ember = S.blob(0.025, 0.02, 0.025, K.ember, { flat: true });
		ember.userData.noInk = true;
		part(ashes, ember, -0.35 + rand() * 0.7, 0.05, -0.35 + rand() * 0.7);
	}
	// The thicket : brambles arching over dark earth, their leaves, a few berries
	const thicket = new THREE.Group();
	part(thicket, S.box(1, 0.06, 1, "#3e3024", 0.05, { pattern: "dirt" }), 0, 0, 0);
	for (let k = 0; k < 12; k++) {
		const arch = S.part(new THREE.TorusGeometry(0.14 + rand() * 0.1, 0.034, 6, 14, Math.PI), k % 2 ? "#6a3a2a" : "#4e2c22");
		arch.rotation.y = rand() * Math.PI;
		part(thicket, arch, -0.32 + rand() * 0.64, 0.03, -0.32 + rand() * 0.64);
	}
	for (let k = 0; k < 30; k++) {
		const leaf = S.blob(0.065, 0.022, 0.045, k % 3 ? "#3f6a22" : "#5a8a30");
		leaf.rotation.y = rand() * Math.PI;
		part(thicket, leaf, -0.44 + rand() * 0.88, 0.06 + rand() * 0.12, -0.44 + rand() * 0.88);
	}
	for (let k = 0; k < 5; k++) {
		const berry = S.blob(0.03, 0.03, 0.03, "#7a1f3a");
		part(thicket, berry, -0.38 + rand() * 0.76, 0.16 + rand() * 0.08, -0.38 + rand() * 0.76);
	}
	const groups = { ravine, vines, ashes, thicket };
	for (const g of Object.values(groups)) {
		S.ink(g);
		root.add(g);
	}
	const U = 48;
	const view = (name) => ({ name, size: [U, U], oblique: 0.8, target: [0, 0], key: false, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1), part: name });
	return {
		root,
		views: ["ravine", "vines", "ashes", "thicket"].map(view),
		pose(v) {
			for (const [name, g] of Object.entries(groups)) g.visible = v.part === name;
		},
	};
}
