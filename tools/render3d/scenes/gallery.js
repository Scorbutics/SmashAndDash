// The drowned gallery (the Etude of the Pinceaux and the Marees, the crossing between their lands : SCRIPTING.md "The Etudes"), its cells in
// the projection of the map (page.html "oblique" ; 48 px a block), as the game draws them (Resources/Etude : chunks::Floor) :
//   raft     the leaves of the autumn gathered on its water, a raft along the way (walked on ; the colour key around : over the water)
//   canvas   a painting of the gallery lying in its drained bed, its frame (a wall ; a whole cell, its wet sand)
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const rand = S.random(23);
	const part = (group, mesh, x, y, z) => { mesh.position.set(x, y, z); group.add(mesh); return mesh; };
	const LEAVES = ["#d9822b", "#c0612e", "#e0a93a", "#b8452a", "#e6b84a"];

	// The raft : leaves overlapping, flat on the water, packed in the middle
	const raft = new THREE.Group();
	for (let k = 0; k < 26; k++) {
		const r = Math.sqrt(rand()) * 0.42, a = rand() * Math.PI * 2;
		const leaf = S.blob(0.11, 0.015, 0.07, LEAVES[k % LEAVES.length]);
		leaf.rotation.y = rand() * Math.PI;
		part(raft, leaf, Math.cos(a) * r, 0.02 + k * 0.002, Math.sin(a) * r * 0.9);
	}
	// The canvas : a painting of the gallery lying in its drained bed, its frame, a wash of the sea and of a sunset, the wet sand around
	const canvas = new THREE.Group();
	part(canvas, S.box(1.02, 0.06, 1.02, "#c9b48a", 0.02, { pattern: "dirt" }), 0, 0, 0);
	part(canvas, S.box(0.84, 0.06, 0.7, "#8a6a3a", 0.2), 0.02, 0.05, 0);
	part(canvas, S.box(0.72, 0.02, 0.28, "#e8a24a", 0.02, { flat: true }), 0.02, 0.085, -0.14);
	part(canvas, S.box(0.72, 0.02, 0.3, "#5fa0c8", 0.02, { flat: true }), 0.02, 0.085, 0.15);
	part(canvas, S.blob(0.08, 0.015, 0.08, "#f6e7a8", { flat: true }), 0.18, 0.095, -0.12);
	part(canvas, S.blob(0.14, 0.01, 0.07, "#9fd0e8", { flat: true }), -0.3, 0.03, 0.42);
	const groups = { raft, canvas };
	for (const g of Object.values(groups)) {
		S.ink(g);
		root.add(g);
	}
	const U = 48;
	return {
		root,
		views: [
			{ name: "raft", size: [U, U], oblique: 0.8, target: [0, 0], key: true, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1), part: "raft" },
			{ name: "canvas", size: [U, U], oblique: 0.8, target: [0, 0], key: false, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1), part: "canvas" },
		],
		pose(v) {
			for (const [name, g] of Object.entries(groups)) g.visible = v.part === name;
		},
	};
}
