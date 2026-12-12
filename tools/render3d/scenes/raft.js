// A raft of the leaves of the autumn gathered on a water, in the projection of the map (page.html "oblique" ; 48 px a block) :
// Resources/Etude/gallery_raft.png (a cell of the Etudes the packs name, walked on ; the colour key around : over the water)
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const rand = S.random(23);
	const LEAVES = ["#d9822b", "#c0612e", "#e0a93a", "#b8452a", "#e6b84a"];
	// Leaves overlapping, flat on the water, packed in the middle
	for (let k = 0; k < 26; k++) {
		const r = Math.sqrt(rand()) * 0.42, a = rand() * Math.PI * 2;
		const leaf = S.blob(0.11, 0.015, 0.07, LEAVES[k % LEAVES.length]);
		leaf.rotation.y = rand() * Math.PI;
		leaf.position.set(Math.cos(a) * r, 0.02 + k * 0.002, Math.sin(a) * r * 0.9);
		root.add(leaf);
	}
	S.ink(root);
	return { root, views: [{ name: "raft", size: [48, 48], oblique: 0.8, target: [0, 0], key: true, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1) }] };
}
