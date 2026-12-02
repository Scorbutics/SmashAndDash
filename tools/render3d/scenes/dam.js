// The dam (the Etude of the Racines and the Marees, the crossing between their lands : SCRIPTING.md "The borders"), in the projection of the
// map (page.html "oblique" : the ground from above, the heights up the screen ; 48 px a block), on the colour key of the chipsets. A wall of
// vertical planks between thick log posts, a deck on its crest with a railing on its far side, its sluice in the middle (a gate of boards
// banded with iron, raised a little, the water through) and the handwheel that turns it.
//   dam            the dam across a way of "blocks" blocks (option, 9), its sluice in the middle
//   lily, deck     a block : a lily pad (option "flower" : "false" none), a block of its deck (Resources/Etude : the game draws them as cells)
//   wall           a block of its wall, below its crest on the side of the Marees (Resources/Etude/dam_wall.png : a wall ; tools/assets/dam_cells.sh)
export function build(THREE, S, options = {}) {
	const P = S.PAL;
	const W = {
		planks: "#b87a4c", plank: "#c9905c", post: "#7c5a3a", dark: "#5e4430", deck: "#d0a06a", iron: "#4a4640", rust: "#8a5a3a",
		foam: "#eef6fb", water: "#7cc0e8", stone: "#b8b0a4",
	};
	const blocks = Number(options.blocks ?? 9);
	const root = new THREE.Group();
	const wood = (w, h, d, color, round = 0.04) => S.box(w, h, d, color, round, { pattern: "planks", period: 1 });
	const plain = (w, h, d, color, round = 0.04) => S.box(w, h, d, color, round);

	// The wall : a block deep (z from -0.45 to 0.35), 1.1 high ; its boards upright, its foot on a row of stones
	const height = 1.1;
	const half = blocks / 2;
	const gate = 1.6;
	for (const side of [-1, 1]) {
		const from = side < 0 ? -half : gate / 2, to = side < 0 ? -gate / 2 : half;
		for (let x = from; x < to - 0.01; x += 0.22) {
			const board = wood(0.21, height + (Math.abs(Math.sin(x * 7.3)) * 0.06), 0.16, x % 0.44 < 0.22 ? W.planks : W.plank);
			board.position.set(x + 0.11, height / 2, 0.28);
			root.add(board);
		}
		// Its back, and the stones at its foot
		const back = wood(to - from, height, 0.6, W.dark);
		back.position.set((from + to) / 2, height / 2, -0.12);
		root.add(back);
		for (let x = from; x < to; x += 0.42) {
			const stone = S.blob(0.2, 0.1, 0.14, W.stone);
			stone.position.set(x + 0.2, 0.06, 0.4);
			root.add(stone);
		}
	}
	// The posts : thick logs every 1.5 blocks and at the sluice, their tops rounded above the deck
	const posts = [-half, -half / 2, -gate / 2 - 0.12, gate / 2 + 0.12, half / 2, half];
	for (const x of posts) {
		const post = S.part(new THREE.CylinderGeometry(0.13, 0.15, height + 0.5, 12), W.post);
		post.position.set(x, (height + 0.5) / 2, 0.3);
		root.add(post);
		const cap = S.part(new THREE.SphereGeometry(0.13, 12, 8, 0, Math.PI * 2, 0, Math.PI / 2), W.post);
		cap.position.set(x, height + 0.5, 0.3);
		root.add(cap);
	}
	// The deck on its crest, its railing on the far side
	const deck = wood(blocks, 0.08, 0.8, W.deck);
	deck.position.set(0, height + 0.04, -0.05);
	root.add(deck);
	for (let x = -half + 0.25; x < half; x += 0.75) {
		const baluster = plain(0.06, 0.42, 0.06, W.dark);
		baluster.position.set(x, height + 0.29, -0.4);
		root.add(baluster);
	}
	const rail = plain(blocks, 0.07, 0.08, W.post);
	rail.position.set(0, height + 0.52, -0.4);
	root.add(rail);

	// The sluice : a gate of boards banded with iron, raised a little ; the water through below it
	const door = wood(gate - 0.1, height * 0.8, 0.14, W.planks);
	door.position.set(0, height * 0.62, 0.32);
	root.add(door);
	for (const y of [0.35, 0.75]) {
		const band = plain(gate - 0.06, 0.07, 0.17, W.iron, 0.01);
		band.position.set(0, height * 0.22 + y * height * 0.8, 0.33);
		root.add(band);
		for (const x of [-0.6, -0.2, 0.2, 0.6]) {
			const rivet = S.part(new THREE.SphereGeometry(0.025, 8, 6), W.rust);
			rivet.position.set(x, height * 0.22 + y * height * 0.8, 0.42);
			root.add(rivet);
		}
	}
	const spill = S.blob(0.7, 0.05, 0.25, W.foam);
	spill.position.set(0, 0.04, 0.5);
	root.add(spill);
	// The handwheel on its post, on the crest beside the sluice
	const shaft = plain(0.09, 0.5, 0.09, W.iron, 0.01);
	shaft.position.set(0, height + 0.3, 0.05);
	root.add(shaft);
	const wheel = new THREE.Group();
	wheel.add(S.part(new THREE.TorusGeometry(0.24, 0.04, 8, 24), W.iron));
	for (let k = 0; k < 4; k++) {
		const spoke = plain(0.46, 0.035, 0.035, W.iron, 0.005);
		spoke.rotation.z = k * Math.PI / 4;
		wheel.add(spoke);
	}
	wheel.position.set(0, height + 0.58, 0.05);
	wheel.rotation.x = -1.1;
	root.add(wheel);
	S.ink(root);

	// A lily pad (the high water painted spring : walked on), a block : a flat leaf, its notch, a flower on some
	const lily = new THREE.Group();
	const pad = S.part(new THREE.CylinderGeometry(0.34, 0.36, 0.05, 28, 1, false, 0.35, Math.PI * 2 - 0.7), "#6fae3c");
	pad.position.y = 0.03;
	lily.add(pad);
	const vein = S.part(new THREE.CylinderGeometry(0.2, 0.2, 0.052, 24, 1, false, 0.5, Math.PI * 2 - 1.0), "#88c450", { flat: true });
	vein.position.y = 0.035;
	vein.userData.noInk = true;
	lily.add(vein);
	if (options.flower !== "false") {
		for (let k = 0; k < 6; k++) {
			const petal = S.blob(0.07, 0.045, 0.035, k % 2 ? "#f7a8c8" : "#fbd2e2");
			petal.position.set(Math.cos(k * Math.PI / 3) * 0.07 - 0.05, 0.1, Math.sin(k * Math.PI / 3) * 0.07);
			petal.rotation.y = -k * Math.PI / 3;
			lily.add(petal);
		}
		const heart = S.blob(0.04, 0.04, 0.04, "#f8d94c");
		heart.position.set(-0.05, 0.13, 0);
		lily.add(heart);
	}
	S.ink(lily);
	lily.visible = false;
	root.add(lily);
	// A block of the deck on its crest (the game : the crest of the dam across a crossing, walked on), its planks across the way
	const deckBlock = new THREE.Group();
	for (let k = 0; k < 4; k++) {
		const plank = wood(1, 0.08, 0.235, k % 2 ? W.deck : W.plank, 0.02);
		plank.position.set(0, 0.04, -0.375 + k * 0.25);
		deckBlock.add(plank);
	}
	S.ink(deckBlock);
	deckBlock.visible = false;
	root.add(deckBlock);
	// A block of its wall (the game : the side of the Marees below its crest, Borders::etudeCell DamWall ; a wall) : its upright boards seen
	// from above, a thick log post
	const wallBlock = new THREE.Group();
	{
		const back = wood(1.02, 0.5, 1.02, W.dark);
		back.position.set(0, 0.25, 0);
		wallBlock.add(back);
		for (let k = 0; k < 5; k++) {
			const board = wood(0.2, 0.62 + Math.abs(Math.sin(k * 7.3)) * 0.05, 0.9, k % 2 ? W.planks : W.plank);
			board.position.set(-0.4 + k * 0.2, 0.31, 0);
			wallBlock.add(board);
		}
		const post = S.part(new THREE.CylinderGeometry(0.11, 0.12, 0.74, 10), W.post);
		post.position.set(0.42, 0.37, 0.3);
		wallBlock.add(post);
	}
	S.ink(wallBlock);
	wallBlock.visible = false;
	root.add(wallBlock);
	const wall = root.children.filter((c) => c !== lily && c !== deckBlock && c !== wallBlock);

	const U = 48;
	const w = (blocks + 1) * U, h = 4 * U, py0 = h - 30;
	return {
		root,
		views: [
			{ name: "dam", size: [w, h], oblique: 0.8, target: [0, -(py0 - h / 2) / U], key: true, ink: 1.2, wash: 0.4, supersample: 4, shadows: 4, shadowCenter: [0, 1, 0],
				brush: Number(options.brush ?? 1), part: "dam" },
			{ name: "lily", size: [U, U], oblique: 0.8, target: [0, 0], key: true, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1), part: "lily" },
			{ name: "deck", size: [U, U], oblique: 0.8, target: [0, 0.05], key: true, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1), part: "deck" },
			{ name: "wall", size: [U, U], oblique: 0.8, target: [0, -0.05], key: false, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1), part: "wall" },
		],
		pose(v) {
			lily.visible = v.part === "lily";
			deckBlock.visible = v.part === "deck";
			wallBlock.visible = v.part === "wall";
			for (const c of wall) c.visible = v.part === "dam";
		},
	};
}
