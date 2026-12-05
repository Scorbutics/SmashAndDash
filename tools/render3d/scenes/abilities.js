// The exploration abilities (the design, "Exploration abilities"), what they open and where they come from, outside :
//   pnj1062            a bramble bush (Levels/bramble.miniska : a thicket is 8 of them around a clearing ; cut : the pruning hook and a Plante).
//                      Its own look, not the thicket of the kiln (which burns) : dark arching canes, thorns, black berries
//   pnj1063, pnj1064   a cracked boulder against the face of a cliff (Levels/boulder.miniska : broken, the hammer and a Combat or a Roche),
//                      the hollow it sealed, open : dark, a glint of what it hides
//   pnj1065            a fossil in the face of a cliff (Levels/fossil.miniska : dug, the trowel and a Sol) : a slab of rock, a spiral shell in it
//   pnj1066            the cairn on the summit of a peak (Levels/peak.miniska) : stones piled up, frost on them, a pennant
//   pnj1067            an updraft at the foot of a cliff (Levels/glide.miniska) : wind curling up, leaves carried in it
//   pnj1068            a dark burrow in a cliff (Levels/burrow.miniska) : a black hole, its rim of rock, roots hanging
//   pnj1069            a standing stone (Levels/spirit.miniska) : a tall weathered stone, faint marks carved on it, moss at its foot
//   pnj1070            an ice wall closing a way in a masterpiece (Levels/abilities.miniska, climb : the crampons) : a slab of blue ice, icicles, frost
//   pnj1071            the chain of a grate sunk into a basin (fish : the rod) : a round basin of stone, its water, an iron chain going down into it
//   pnj1073            a crevasse of a massif (WorldStreamer::crevasseAt : stepped on, the fall into its ice cave) : a jagged dark crack, lips of ice
//   pnj1072            a snowdrift of a massif (WorldStreamer : laid over its snowy ground, the walk slow there) : a soft low heap of snow
//   landmark_glace     the crevasse of an ice cave of a massif (Menu/landmarks/glace.png) : a crack across the snow, lips of blue ice, a glow in it
//   landmark_<kind>    the door of a small dungeon of a land (Graphic/GUI/Landmarks : Menu/landmarks/<kind>_petit.png), 5 x 6 blocks, its
//                      opening at its foot in the middle : a hollow stump (arbre), an iron door in a rock (forge), the mouth of a sea cave
//                      (grotte), a painter's hut (atelier)
//   landmark_poste     an old outpost (Levels/outpost.miniska : Menu/landmarks/poste.png), its crate in front a character : a weathered tent, crates,
//                      a pennant, a cold fire
//   landmark_campement a painter's camp (Levels/camp.miniska : Menu/landmarks/campement.png), its easel in front a character : a tarp on poles,
//                      a stool, pots of paint, rolled canvases
//   landmark_chateau, _mine, _tour, _champignons, _epave, _serre : the other neutral structures (Levels/structure.miniska : Menu/landmarks/<kind>.png) :
//                      a ruined castle, the timbered mouth of a mineshaft, a high stone tower, a cave mouth glowing with mushrooms, a wreck on its
//                      side in the shallows, a glasshouse overgrown with brambles
// tools/assets/abilities3d.sh renders and packs them.
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const groups = {};
	const group = (name) => { const g = new THREE.Group(); groups[name] = g; root.add(g); return g; };
	const put = (g, m, x, y, z) => { m.position.set(x, y, z); g.add(m); return m; };
	const rand = S.random(1062);

	// The bramble bush : a mound of leaves, canes arching out of it, thorns along them, a few black berries
	const bush = group("pnj1062");
	put(bush, S.blob(0.56, 0.42, 0.44, "#3c4e26", { facets: true }), 0, 0.36, -0.05);
	put(bush, S.blob(0.36, 0.32, 0.3, "#4a6030", { facets: true }), -0.24, 0.66, 0);
	put(bush, S.blob(0.34, 0.3, 0.3, "#33441f", { facets: true }), 0.26, 0.6, 0.02);
	for (let k = 0; k < 7; k++) {
		const a = -1.1 + k * 0.37;
		const cane = put(bush, S.box(0.08, 0.78, 0.08, k % 2 ? "#5a2a3c" : "#4a2232", 0.4), Math.sin(a) * 0.34, 0.62 + Math.cos(a) * 0.16, 0.16 + (k % 3) * 0.05);
		cane.rotation.z = -a * 0.9;
		for (let t = 0; t < 3; t++) {
			const thorn = S.part(new THREE.ConeGeometry(0.03, 0.1, 4), "#d8c8a0");
			const along = -0.2 + t * 0.2;
			thorn.position.set(cane.position.x + Math.sin(-cane.rotation.z) * along + 0.04, cane.position.y + Math.cos(cane.rotation.z) * along, cane.position.z + 0.04);
			thorn.rotation.z = -cane.rotation.z - 1.2;
			bush.add(thorn);
		}
	}
	for (let k = 0; k < 7; k++) put(bush, S.blob(0.07, 0.07, 0.06, "#2a1a30"), (rand() - 0.5) * 0.9, 0.3 + rand() * 0.55, 0.38);

	// The cracked boulder : a big rounded rock, a zigzag crack across its face, chips at its foot
	const boulder = group("pnj1063"); const grey = ["#a69a90", "#8f847c", "#7a6f68"];
	put(boulder, S.blob(0.5, 0.48, 0.4, grey[0], { facets: true }), 0, 0.46, -0.05);
	put(boulder, S.blob(0.3, 0.3, 0.28, grey[1], { facets: true }), -0.26, 0.3, 0.08);
	put(boulder, S.blob(0.28, 0.26, 0.26, grey[2], { facets: true }), 0.28, 0.26, 0.06);
	for (const [x, y, a] of [[-0.12, 0.82, -0.9], [0.0, 0.66, 0.7], [-0.08, 0.5, -0.8], [0.06, 0.34, 0.6], [-0.04, 0.2, -0.5]]) { const c = put(boulder, S.box(0.07, 0.24, 0.06, "#2a2226", 0.3, { flat: true }), x, y, 0.5 - Math.abs(y - 0.46) * 0.3); c.rotation.z = a; }
	for (const [x, s] of [[-0.42, 0.08], [0.4, 0.1], [0.18, 0.06]]) put(boulder, S.blob(s, s * 0.7, s, grey[2], { facets: true }), x, s * 0.5, 0.35);

	// Its hollow, open : a dark mouth in the rock, rubble around it, a glint inside
	const open = group("pnj1064");
	put(open, S.blob(0.46, 0.42, 0.2, "#7a6f68", { facets: true }), 0, 0.46, -0.2);
	put(open, S.blob(0.3, 0.3, 0.06, "#1c1618", { flat: true }), 0, 0.42, 0.02);
	put(open, S.blob(0.06, 0.06, 0.04, "#f6e6a0", { flat: true }), 0.08, 0.36, 0.08);
	for (const [x, s] of [[-0.38, 0.1], [0.36, 0.12], [-0.12, 0.07], [0.16, 0.08]]) put(open, S.blob(s, s * 0.7, s, "#8f847c", { facets: true }), x, s * 0.5, 0.3);

	// The fossil in the face of a cliff : a pale slab of rock, the spiral of a shell standing out of it, a few chips
	const fossil = group("pnj1065");
	put(fossil, S.blob(0.46, 0.4, 0.22, "#8f8278", { facets: true }), 0, 0.42, -0.15);
	for (let k = 0; k < 16; k++) { const a = k * 0.62, r = 0.02 + k * 0.014; put(fossil, S.blob(0.028 + k * 0.0025, 0.028 + k * 0.0025, 0.02, "#f2e8cc", { flat: true }), Math.cos(a) * r, 0.46 + Math.sin(a) * r * 0.9, 0.09); }
	for (const [x, s] of [[-0.34, 0.07], [0.32, 0.08]]) put(fossil, S.blob(s, s * 0.7, s, "#9a8c84", { facets: true }), x, s * 0.5, 0.2);

	// The cairn of a summit : flat stones piled up, frost on their tops, a pole and its pennant
	const cairn = group("pnj1066");
	for (const [y, r] of [[0.1, 0.36], [0.27, 0.3], [0.42, 0.24], [0.56, 0.18], [0.68, 0.12]]) { put(cairn, S.blob(r, 0.09, r * 0.8, "#8f8a90", { facets: true }), 0, y, 0); put(cairn, S.blob(r * 0.7, 0.03, r * 0.55, "#f4f8fc", { flat: true }), 0, y + 0.07, 0); }
	put(cairn, S.box(0.04, 0.55, 0.04, "#6a4c32", 0.3), 0.04, 0.98, 0);
	const pennant = put(cairn, S.box(0.26, 0.14, 0.02, "#5ab4e0", 0.2), 0.17, 1.17, 0); pennant.rotation.z = -0.1;

	// The updraft : arcs of pale wind rising, leaves caught in them
	const draft = group("pnj1067");
	for (let k = 0; k < 3; k++) { const arc = S.part(new THREE.TorusGeometry(0.22 + k * 0.06, 0.025, 5, 16, Math.PI * 1.3), "#e8f2f6", { flat: true }); arc.position.set((k - 1) * 0.1, 0.3 + k * 0.28, 0.2); arc.rotation.z = 0.4 + k * 0.6; draft.add(arc); }
	for (const [x, y, c] of [[-0.2, 0.5, "#d8a040"], [0.22, 0.8, "#a8c860"], [0.05, 1.05, "#c87838"]]) { const leaf = put(draft, S.blob(0.07, 0.035, 0.02, c, { flat: true }), x, y, 0.25); leaf.rotation.z = x * 3; }
	put(draft, S.blob(0.3, 0.06, 0.2, "#9a8c84", { facets: true }), 0, 0.04, 0.1);

	// The dark burrow : its rim of rock, the black inside, roots hanging over it
	const burrow = group("pnj1068");
	put(burrow, S.blob(0.46, 0.42, 0.22, "#857870", { facets: true }), 0, 0.44, -0.18);
	put(burrow, S.blob(0.28, 0.26, 0.05, "#0e0a0c", { flat: true }), 0, 0.38, 0.05);
	for (const x of [-0.16, 0.02, 0.18]) put(burrow, S.box(0.03, 0.22 + Math.abs(x) * 0.6, 0.03, "#5a4030", 0.3), x, 0.62, 0.08);
	for (const [x, s] of [[-0.36, 0.08], [0.34, 0.09]]) put(burrow, S.blob(s, s * 0.7, s, "#6e625c", { facets: true }), x, s * 0.5, 0.2);

	// The standing stone : tall, leaning a little, worn marks carved on it, moss at its foot
	const raised = group("pnj1069");
	const menhir = put(raised, S.blob(0.24, 0.62, 0.18, "#a8a29c", { facets: true }), 0, 0.62, 0); menhir.rotation.z = 0.06;
	for (const [y, w] of [[0.9, 0.14], [0.72, 0.2], [0.55, 0.12]]) put(raised, S.box(w, 0.025, 0.02, "#4a4652", 0.3, { flat: true }), 0.02, y, 0.18);
	put(raised, S.blob(0.3, 0.06, 0.22, "#5e8a34", { facets: true }), 0, 0.04, 0.02);

	// The ice wall : a tall slab of blue ice, facets, icicles along its top, frost at its foot
	const ice = group("pnj1070");
	put(ice, S.blob(0.5, 0.62, 0.24, "#a8d4ec", { facets: true }), 0, 0.62, -0.05);
	put(ice, S.blob(0.3, 0.42, 0.2, "#cce8f6", { facets: true }), -0.2, 0.5, 0.08);
	put(ice, S.blob(0.26, 0.36, 0.18, "#8cc0e0", { facets: true }), 0.24, 0.44, 0.06);
	for (const [x, l] of [[-0.3, 0.2], [-0.1, 0.28], [0.12, 0.18], [0.3, 0.24]]) { const icicle = S.part(new THREE.ConeGeometry(0.05, l, 5), "#e8f6fc"); icicle.position.set(x, 1.02 - l / 2, 0.2); icicle.rotation.x = Math.PI; ice.add(icicle); }
	put(ice, S.blob(0.5, 0.05, 0.3, "#f4f8fc", { flat: true }), 0, 0.03, 0.1);

	// The basin and its chain : a round rim of stone, dark water, an iron chain from a ring down into it
	const basin = group("pnj1071");
	put(basin, S.part(new THREE.CylinderGeometry(0.46, 0.5, 0.22, 14), "#8f847c"), 0, 0.11, 0);
	put(basin, S.part(new THREE.CylinderGeometry(0.38, 0.38, 0.02, 14), "#2e5a7a", { flat: true }), 0, 0.22, 0);
	put(basin, S.box(0.06, 0.9, 0.06, "#5a4e4c", 0.3), 0, 0.68, -0.32);
	for (let k = 0; k < 6; k++) { const link = S.part(new THREE.TorusGeometry(0.045, 0.015, 4, 8), "#4a4652", { flat: true }); link.position.set(0, 1.0 - k * 0.11, -0.22 + k * 0.03); link.rotation.y = k % 2 ? Math.PI / 2 : 0; basin.add(link); }
	put(basin, S.blob(0.1, 0.03, 0.1, "#a8d4ec", { flat: true }), 0.02, 0.24, -0.06);

	// The snowdrift of a massif (WorldStreamer : drawn over its snowy ground, the walk slow there) : a soft heap of snow, its shadows blue, low
	const drift = group("pnj1072");
	for (const [x, z, r, h] of [[-0.18, 0.05, 0.42, 0.2], [0.2, -0.05, 0.38, 0.17], [0.02, 0.16, 0.34, 0.14], [-0.3, -0.18, 0.22, 0.1], [0.32, 0.2, 0.2, 0.09]]) {
		put(drift, S.blob(r, h, r * 0.8, "#f4f8fc", { facets: true }), x, h * 0.6, z);
	}
	for (const [x, z] of [[-0.05, 0.3], [0.28, 0.32]]) put(drift, S.blob(0.12, 0.03, 0.08, "#c4d8ec", { flat: true }), x, 0.02, z);

	// A crevasse of a massif (WorldStreamer::crevasseAt : drawn over its snow, stepped on the trainer falls into its ice cave) : a jagged dark
	// crack across the block, its lips of blue ice, flat
	const crack = group("pnj1073");
	// (Big and raised in its frame : the whole frame is shrunk into a cell, chunks::CellOfSheet ; the crack fills its middle)
	for (const [x, z, w, a] of [[-0.48, -0.5, 0.45, 0.5], [-0.08, -0.29, 0.48, -0.4], [0.37, -0.14, 0.45, 0.45], [0.63, 0.13, 0.24, -0.3]]) {
		const lip = put(crack, S.box(w, 0.02, 0.24, "#8cc0e0", 0.1, { flat: true }), x, 0.02, z); lip.rotation.y = a;
		const gap = put(crack, S.box(w * 0.9, 0.03, 0.11, "#0e1a2a", 0.1, { flat: true }), x, 0.03, z); gap.rotation.y = a;
	}

	// The crevasse of an ice cave (a massif of the Beyond : Menu/landmarks/glace.png) : a crack across the snow, its lips of blue ice, dark
	// inside, a glow deep down, snow heaped along it
	const crevasse = group("glace");
	put(crevasse, S.blob(2.1, 0.28, 1.3, "#f4f8fc", { facets: true }), 0, 0.1, -0.4);
	put(crevasse, S.blob(1.15, 0.05, 0.42, "#0e1a2a", { flat: true }), 0, 0.3, 0.1);
	put(crevasse, S.blob(0.5, 0.03, 0.14, "#5ab4e0", { flat: true }), 0.1, 0.32, 0.12);
	for (const [x, z, r] of [[-1.05, 0.0, 0.32], [1.0, 0.2, 0.3], [-0.5, -0.38, 0.28], [0.55, 0.45, 0.26]]) put(crevasse, S.blob(r, r * 0.5, r * 0.8, "#a8d4ec", { facets: true }), x, 0.32, z);
	for (const [x, z, r] of [[-1.7, 0.4, 0.4], [1.6, -0.3, 0.42], [0.2, -0.9, 0.36]]) put(crevasse, S.blob(r, r * 0.55, r * 0.8, "#f4f8fc", { facets: true }), x, 0.2, z);

	// The hollow stump : a wide cut trunk, its roots, a door of planks in its foot
	const stump = group("arbre"); 
	const trunk = put(stump, S.part(new THREE.CylinderGeometry(1.25, 1.5, 2.4, 9), "#7a5a3c", { facets: true }), 0, 1.2, -1);
	put(stump, S.part(new THREE.CylinderGeometry(1.2, 1.2, 0.08, 9), "#c8a46c"), 0, 2.42, -1);
	for (const r of [0.45, 0.85]) put(stump, S.part(new THREE.TorusGeometry(r, 0.04, 4, 14), "#9a7444", { flat: true }), 0, 2.47, -1).rotation.x = Math.PI / 2;
	for (const [x, z, a] of [[-1.45, -0.5, 0.9], [1.45, -0.5, -0.9], [-1.1, 0.1, 0.4], [1.15, 0.1, -0.4]]) { const root = put(stump, S.blob(0.55, 0.22, 0.28, "#6a4c32", { facets: true }), x, 0.12, z); root.rotation.y = a; }
	put(stump, S.box(0.9, 1.25, 0.2, "#a8703f", 0.2, { pattern: "planks", scale: 2, steps: 3 }), 0, 0.62, 0.52);
	put(stump, S.blob(0.08, 0.08, 0.06, "#e8c050"), 0.28, 0.62, 0.65);
	put(stump, S.blob(0.45, 0.3, 0.3, "#5e8a34", { facets: true }), -0.9, 2.5, -0.6);

	// The iron door in a rock : boulders, a dark iron door, its rivets, a lamp
	const rock = group("forge"); const stone = ["#9a8c84", "#857870", "#6e625c"];
	for (let i = 0; i < 16; i++) { const a = rand() * Math.PI, d = 0.6 + rand() * 0.5; put(rock, S.blob(0.75 + rand() * 0.35, 0.65 + rand() * 0.3, 0.6, stone[i % 3], { facets: true }), Math.cos(a) * d * 1.8, Math.sin(a) * d * 2.2 + 0.3, -1 + rand() * 0.5); }
	put(rock, S.box(1.1, 1.8, 0.25, "#4a3c40", 0.2), 0, 0.9, 0.1);
	for (const [x, y] of [[-0.4, 1.6], [0.4, 1.6], [-0.4, 0.3], [0.4, 0.3], [-0.4, 0.95], [0.4, 0.95]]) put(rock, S.blob(0.05, 0.05, 0.04, "#c8a878"), x, y, 0.25);
	put(rock, S.box(1.2, 0.12, 0.3, "#33262a", 0.2), 0, 1.85, 0.1);
	put(rock, S.blob(0.16, 0.2, 0.12, "#f0a030", { flat: true }), 0.85, 1.6, 0.3);

	// The mouth of a sea cave : wet rocks in an arch, the water lapping in the dark, shells
	const cave = group("grotte"); const sea = ["#8fb0b8", "#6a94a8", "#4a7a96"];
	for (let i = 0; i < 22; i++) { const a = rand() * Math.PI, d = 0.75 + rand() * 0.35; put(cave, S.blob(0.6 + rand() * 0.3, 0.55 + rand() * 0.3, 0.5, sea[i % 3], { facets: true }), Math.cos(a) * d * 1.8, Math.sin(a) * d * 2.1 + 0.2, -1 + rand() * 0.6); }
	put(cave, S.blob(0.85, 1.05, 0.15, "#1c2830", { flat: true }), 0, 0.85, 0.05);
	put(cave, S.blob(0.75, 0.12, 0.35, "#4fa4e8"), 0, 0.12, 0.2);
	for (const [x, y, c] of [[-1.2, 1.9, "#f2c8b8"], [1.1, 1.4, "#f6e6c4"], [0.5, 2.6, "#f2c8b8"]]) put(cave, S.blob(0.16, 0.16, 0.1, c), x, y, 0.2);

	// The painter's hut : walls of parchment, a sloped roof, an easel by its door, a brush
	const hut = group("atelier"); const paper = "#f0e4c6", line = "#5a5348";
	put(hut, S.box(3, 2.1, 1.8, paper, 0.12), 0, 1.05, -1);
	for (const x of [-1.45, 1.45]) put(hut, S.box(0.2, 2.1, 0.2, line, 0.2), x, 1.05, -0.05);
	for (const s of [-1, 1]) { const r = put(hut, S.box(2.1, 0.3, 2.2, "#a39880", 0.2), s * 0.85, 2.55, -1); r.rotation.z = -s * 0.55; }
	put(hut, S.box(0.9, 1.4, 0.15, "#8a6a48", 0.2, { pattern: "planks", scale: 2, steps: 2 }), 0, 0.7, -0.05);
	const easel = new THREE.Group(); hut.add(easel); easel.position.set(1.95, 0, 0.2);
	for (const s of [-1, 1]) { const leg = put(easel, S.box(0.1, 1.5, 0.1, line, 0.3), s * 0.25, 0.75, 0); leg.rotation.z = s * 0.15; }
	put(easel, S.box(0.75, 0.6, 0.06, "#faf4e2", 0.08), 0, 1.15, 0.08);
	put(easel, S.blob(0.18, 0.1, 0.03, "#d86a50", { flat: true }), -0.1, 1.2, 0.13);
	put(easel, S.blob(0.12, 0.12, 0.03, "#4f8ac8", { flat: true }), 0.15, 1.05, 0.13);

	// The old outpost : a weathered tent behind, crates, a pennant on a pole, the stones of a cold fire
	const post = group("poste"); const canvas = "#c8b48c", wood = "#8a6a48";
	for (const s of [-1, 1]) { const side = put(post, S.box(1.6, 0.08, 1.4, canvas, 0.1, { pattern: "planks", scale: 3, steps: 6 }), s * 0.6, 0.75, -1.1); side.rotation.z = -s * 0.85; }
	put(post, S.box(0.08, 1.9, 0.08, wood, 0.3), 0, 0.95, -0.25);
	put(post, S.blob(0.5, 0.75, 0.05, "#3a3024", { flat: true }), 0, 0.6, -0.27);
	for (const [x, z, w] of [[-1.7, -0.4, 0.7], [-1.55, 0.25, 0.55], [1.65, -0.2, 0.65]]) put(post, S.box(w, w * 0.8, w, "#a8844e", 0.2, { pattern: "planks", scale: 2, steps: 2 }), x, w * 0.4, z);
	put(post, S.box(0.07, 2.6, 0.07, wood, 0.3), 2.1, 1.3, -0.9);
	const flag = put(post, S.box(0.7, 0.4, 0.03, "#a8324e", 0.2), 2.45, 2.35, -0.9); flag.rotation.z = -0.08;
	for (let k = 0; k < 7; k++) { const a = k * 0.9; put(post, S.blob(0.12, 0.08, 0.12, "#7a6f68", { facets: true }), -0.9 + Math.cos(a) * 0.3, 0.06, 0.6 + Math.sin(a) * 0.22); }
	put(post, S.blob(0.2, 0.04, 0.16, "#2a2226", { flat: true }), -0.9, 0.03, 0.6);

	// The painter's camp : a tarp on four poles, a stool, pots of paint, rolled canvases, a rag
	const camp = group("campement");
	for (const [x, z] of [[-1.5, -1.5], [1.5, -1.5], [-1.5, -0.3], [1.5, -0.3]]) put(camp, S.box(0.07, 1.9, 0.07, wood, 0.3), x, 0.95, z);
	const tarp = put(camp, S.box(3.3, 0.06, 1.6, "#d8c8a0", 0.1), 0, 1.95, -0.9); tarp.rotation.x = 0.18;
	for (const [x, c] of [[-1, "#c8321e"], [-0.7, "#2c6ad4"], [-0.4, "#e6a01e"]]) { put(camp, S.part(new THREE.CylinderGeometry(0.12, 0.12, 0.2, 12), "#e8e0d0"), x, 0.1, -1); put(camp, S.part(new THREE.CylinderGeometry(0.1, 0.1, 0.02, 12), c, { flat: true }), x, 0.21, -1); }
	for (const [x, z] of [[0.6, -1.2], [0.9, -1.05]]) { const roll = put(camp, S.part(new THREE.CylinderGeometry(0.09, 0.09, 1, 10), "#f0e8d6"), x, 0.09, z); roll.rotation.z = Math.PI / 2; roll.rotation.y = 0.3; }
	put(camp, S.box(0.5, 0.06, 0.5, wood, 0.2), 1.6, 0.45, 0.3); for (const [x, z] of [[1.4, 0.1], [1.8, 0.1], [1.4, 0.5], [1.8, 0.5]]) put(camp, S.box(0.05, 0.45, 0.05, wood, 0.3), x, 0.22, z);
	put(camp, S.blob(0.3, 0.05, 0.2, "#a8324e", { flat: true }), -1.4, 0.04, 0.4);

	// The ruined castle : a curtain wall, two towers (one broken), a gate, ivy
	const castle = group("chateau"); const wall = "#a8a098";
	put(castle, S.box(3.4, 1.8, 0.6, wall, 0.1, { pattern: "bricks", scale: 1.2 }), 0, 0.9, -1.4);
	for (const [x, h] of [[-1.85, 3.2], [1.85, 2.2]]) { put(castle, S.part(new THREE.CylinderGeometry(0.75, 0.85, h, 10), wall), x, h / 2, -1.3); put(castle, S.part(new THREE.CylinderGeometry(0.85, 0.85, 0.3, 10), "#8a827a"), x, h + 0.15, -1.3); }
	put(castle, S.blob(0.6, 0.75, 0.1, "#2a2226", { flat: true }), 0, 0.6, -1.05);
	for (const [x, y] of [[-1.2, 1.4], [1.4, 1.1], [-1.9, 2.4]]) put(castle, S.blob(0.35, 0.45, 0.15, "#4e7a2c", { facets: true }), x, y, -0.9);
	for (const [x, s] of [[1.2, 0.35], [1.6, 0.25]]) put(castle, S.blob(s, s * 0.6, s, wall, { facets: true }), x, s * 0.4, 0);

	// The mineshaft : a hill of rock, a timbered frame around a black mouth, a cart on its rails
	const mine = group("mine");
	put(mine, S.blob(2.2, 1.6, 1.2, "#8a7e74", { facets: true }), 0, 1.1, -1.3);
	put(mine, S.blob(0.65, 0.75, 0.1, "#140e10", { flat: true }), 0, 0.75, -0.2);
	for (const x of [-0.75, 0.75]) put(mine, S.box(0.18, 1.6, 0.18, "#7a5a3c", 0.3), x, 0.8, -0.1);
	put(mine, S.box(1.8, 0.2, 0.2, "#7a5a3c", 0.3), 0, 1.6, -0.1);
	for (const x of [-0.3, 0.3]) put(mine, S.box(0.06, 0.04, 1.6, "#5a5254", 0.3), x, 0.03, 0.6);
	put(mine, S.box(0.8, 0.45, 0.55, "#6a4c32", 0.3), 0, 0.35, 0.9);

	// The high tower : a tall round tower of stone, a roof of slates, frost on its steps, a window lit
	const tower = group("tour");
	put(tower, S.part(new THREE.CylinderGeometry(0.9, 1.05, 5, 12), "#b0a89c"), 0, 2.5, -1);
	const roof = put(tower, S.part(new THREE.ConeGeometry(1.15, 1.4, 12), "#4a5a74"), 0, 5.7, -1);
	for (const y of [1.6, 3.2]) put(tower, S.box(0.3, 0.45, 0.1, "#f0c060", 0.2, { flat: true }), 0, y, -0.02);
	put(tower, S.box(0.6, 0.9, 0.1, "#3a2e28", 0.2), 0, 0.45, -0.02);
	for (let k = 0; k < 4; k++) put(tower, S.box(0.9 - k * 0.1, 0.15, 0.3, "#e8f0f6", 0.2), 0, 0.075 + k * 0.15, 0.3 - k * 0.15);

	// The cave of glowing mushrooms : an arch of mossy rock, mushrooms glowing in its dark
	const shrooms = group("champignons");
	for (let i = 0; i < 18; i++) { const a = (i / 17) * Math.PI, d = 1.5; put(shrooms, S.blob(0.55, 0.5, 0.5, i % 3 ? "#6a7a5c" : "#7e8a68", { facets: true }), Math.cos(a) * d * 1.3, Math.sin(a) * d * 1.4 + 0.2, -1.1); }
	put(shrooms, S.blob(1.1, 1.1, 0.1, "#0e1214", { flat: true }), 0, 0.9, -0.85);
	for (const [x, y, c] of [[-0.5, 0.3, "#8ef0e0"], [0.3, 0.25, "#c8a0f8"], [0.05, 0.7, "#8ef0e0"], [-0.25, 1.2, "#c8a0f8"], [0.55, 0.9, "#a8f8b8"]]) { put(shrooms, S.blob(0.16, 0.08, 0.16, c, { flat: true }), x, y + 0.12, -0.7); put(shrooms, S.box(0.05, 0.12, 0.05, "#e8e0d0", 0.3), x, y, -0.7); }

	// The shipwreck : a hull on its side, broken ribs, a mast lying, the water around it
	const wreck = group("epave");
	const hull = put(wreck, S.blob(2.2, 0.7, 0.9, "#6a4a32", { facets: true }), 0, 0.5, -0.6); hull.rotation.z = 0.25;
	for (let k = 0; k < 4; k++) put(wreck, S.box(0.1, 0.9, 0.1, "#4a3424", 0.3), -1.2 + k * 0.7, 1.05, -0.4).rotation.z = 0.25;
	const mast = put(wreck, S.box(0.12, 2.6, 0.12, "#5a4030", 0.3), 1.1, 0.9, -0.2); mast.rotation.z = -1.1;
	put(wreck, S.box(0.9, 0.6, 0.03, "#e8dcc0", 0.2), 1.8, 1.05, -0.15).rotation.z = -0.6;
	put(wreck, S.blob(2.6, 0.08, 1.1, "#4fa4e8", { flat: true }), 0, 0.05, -0.4);

	// The greenhouse : a glasshouse of panes and iron, brambles climbing over it, a broken pane
	const glass = group("serre");
	put(glass, S.box(3, 1.6, 1.8, "#c8e8f0", 0.05), 0, 0.8, -1.2);
	for (const s2 of [-1, 1]) { const r = put(glass, S.box(1.8, 0.06, 1.9, "#d8f0f6", 0.05), s2 * 0.75, 1.95, -1.2); r.rotation.z = -s2 * 0.5; }
	for (const x of [-1.5, -0.5, 0.5, 1.5]) put(glass, S.box(0.06, 1.6, 0.06, "#4a5258", 0.3), x, 0.8, -0.28);
	for (const [x, y] of [[-1.1, 0.5], [0.9, 0.9], [1.3, 0.3], [-0.2, 1.3]]) put(glass, S.blob(0.45, 0.35, 0.25, "#3c4e26", { facets: true }), x, y, -0.2);
	for (const [x, y] of [[-0.9, 0.7], [1.1, 0.6]]) put(glass, S.blob(0.06, 0.06, 0.05, "#2a1a30"), x, y, 0.05);

	S.ink(root);
	const views = ["pnj1062", "pnj1063", "pnj1064", "pnj1065", "pnj1066", "pnj1067", "pnj1068", "pnj1069", "pnj1070", "pnj1071", "pnj1072", "pnj1073"].map((name) => ({ name, part: name, size: [72, 72], tile: 48, oblique: 0.8, supersample: 4, target: [0, -28 / 48 + 0.12], ink: 1.2, brush: 1 }));
	for (const kind of ["chateau", "mine", "champignons", "epave", "serre"]) views.push({ name: `landmark_${kind}`, part: kind, size: [288, 240], tile: 48, oblique: 0.8, supersample: 3, target: [0, -1.9], ink: 1.4, brush: 1 });
	views.push({ name: "landmark_tour", part: "tour", size: [192, 384], tile: 48, oblique: 0.8, supersample: 3, target: [0, -3.4], ink: 1.4, brush: 1 });
	for (const kind of ["poste", "campement"]) views.push({ name: `landmark_${kind}`, part: kind, size: [288, 240], tile: 48, oblique: 0.8, supersample: 3, target: [0, -1.9], ink: 1.4, brush: 1 });
	for (const kind of ["arbre", "forge", "grotte", "atelier"]) views.push({ name: `landmark_${kind}`, part: kind, size: [240, 288], tile: 48, oblique: 0.8, supersample: 3, target: [0, -2.5], ink: 1.4, brush: 1 });
	views.push({ name: "landmark_glace", part: "glace", size: [240, 192], tile: 48, oblique: 0.8, supersample: 3, target: [0, -1.4], ink: 1.4, brush: 1 });
	return { root, views, pose(view) { for (const [name, g] of Object.entries(groups)) g.visible = name === view.part; } };
}
