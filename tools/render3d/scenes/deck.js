// A block of a deck of planks across the way, in the projection of the map (page.html "oblique" ; 48 px a block) : Resources/Etude/deck.png
// (a cell of the Etudes : borders::Cell "deck", walked on ; its planks the deck of the boat in a battle on the water, tools/assets/deck.py)
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const wood = (w, h, d, color, round = 0.04) => S.box(w, h, d, color, round, { pattern: "planks", period: 1 });
	const deck = new THREE.Group();
	for (let k = 0; k < 4; k++) {
		const plank = wood(1, 0.08, 0.235, k % 2 ? "#d0a06a" : "#c9905c", 0.02);
		plank.position.set(0, 0.04, -0.375 + k * 0.25);
		deck.add(plank);
	}
	S.ink(deck);
	root.add(deck);
	return { root, views: [{ name: "deck", size: [48, 48], oblique: 0.8, target: [0, 0.05], key: true, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1) }] };
}
