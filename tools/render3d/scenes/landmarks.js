// The other dungeons outside (Graphic/GUI/Landmarks), 10 x 11 blocks as the tree (landmark_tree.js), their hollow on their foot :
// the sunken forge, the cave of the tides, the workshop without colours
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const groups = {};
	const group = (name) => { const g = new THREE.Group(); groups[name] = g; root.add(g); return g; };
	const put = (g, m, x, y, z) => { m.position.set(x, y, z); g.add(m); return m; };
	const hollow = (g, rim, glow) => { put(g, S.blob(0.82, 1.1, 0.2, rim), 0, 0.94, -0.12); put(g, S.blob(0.6, 0.93, 0.16, "#1c1412", { flat: true }), 0, 0.82, 0.06); if (glow) put(g, S.blob(0.36, 0.18, 0.06, glow, { flat: true }), 0, 0.42, 0.2); };

	// The forge : a squat tower of bricks, its chimneys, its embers
	const forge = group("forge"); const brick = { pattern: "bricks", scale: 1.4 };
	put(forge, S.box(5.4, 3.6, 2.2, "#a3503a", 0.2, brick), 0, 1.8, -1.3); put(forge, S.box(4.4, 1.6, 2, "#8a3c2c", 0.2, brick), 0, 4.2, -1.5);
	put(forge, S.box(6, 0.5, 2.5, "#4a3a3c", 0.2), 0, 3.5, -1.2); put(forge, S.box(4.9, 0.45, 2.2, "#4a3a3c", 0.2), 0, 5.1, -1.4);
	for (const [x, h] of [[-1.5, 3.6], [1.4, 2.6]]) { put(forge, S.box(0.9, h, 0.9, "#7a3426", 0.2, brick), x, 5 + h / 2, -1.6); put(forge, S.box(1.15, 0.35, 1.15, "#33262a", 0.2), x, 5 + h, -1.6); put(forge, S.blob(0.36, 0.2, 0.3, "#f0a030", { flat: true }), x, 5.3 + h, -1.5); }
	for (const x of [-2, 2]) { put(forge, S.box(0.8, 0.9, 0.2, "#33262a", 0.2), x, 2.3, -0.15); put(forge, S.box(0.56, 0.66, 0.1, "#f0a030", 0.2, { flat: true }), x, 2.3, 0); }
	for (const [x, s] of [[-2.6, 0.6], [2.7, 0.7], [-1.7, 0.4]]) put(forge, S.blob(s, s * 0.6, s * 0.6, "#3c3436", { facets: true }), x, s * 0.4 + 0.1, -0.25);
	hollow(forge, "#4a3a3c", "#f08030");

	// The cave : an arch of wet rock, shells, the water at its foot
	const cave = group("grotte"); const tones = ["#8fb0b8", "#6a94a8", "#4a7a96", "#355d7c"];
	const rand = S.random(77);
	for (let i = 0; i < 46; i++) { const a = rand() * Math.PI, d = Math.sqrt(rand()); const x = Math.cos(a) * d * 3.4, y = Math.sin(a) * d * 5.6; const shade = Math.max(0, Math.min(3, Math.round((x + 3) / 2.4 + (4 - y) / 2.4))); put(cave, S.blob(0.8 + rand() * 0.5, 0.7 + rand() * 0.45, 0.6, tones[shade], { facets: true }), x, y + 0.5, -1.4 + rand() * 0.8); }
	for (const [x, y, c] of [[-1.5, 2.6, "#f2c8b8"], [1.6, 1.8, "#f6e6c4"], [0.6, 4.2, "#f2c8b8"], [-2.2, 1.1, "#f6e6c4"]]) put(cave, S.blob(0.24, 0.24, 0.14, c), x, y, 0.1);
	for (const x of [-2.3, 2.2]) put(cave, S.blob(1, 0.14, 0.5, "#4fa4e8"), x, 0.14, -0.2);
	hollow(cave, "#b8d2d8", "#4fa4e8");

	// The workshop : a tall house of parchment, an easel on its roof, a brush
	const shop = group("atelier"); const paper = "#f0e4c6", line = "#5a5348";
	put(shop, S.box(4.8, 4, 2, paper, 0.12), 0, 2, -1.3); for (const x of [-2.3, -0.95, 0.95, 2.3]) put(shop, S.box(0.24, 4, 0.2, line, 0.2), x, 2, -0.25); put(shop, S.box(4.8, 0.24, 0.2, line, 0.2), 0, 3.0, -0.25);
	for (const s of [-1, 1]) { const r = put(shop, S.box(3.6, 0.4, 2.4, "#a39880", 0.2), s * 1.45, 4.7, -1.2); r.rotation.z = -s * 0.5; }
	put(shop, S.box(2.3, 2.1, 0.2, "#faf4e2", 0.08), 0, 7.2, -1.2); for (const [x, y, w, h] of [[0, 8.3, 2.5, 0.2], [0, 6.1, 2.5, 0.2], [-1.2, 7.2, 0.2, 2.4], [1.2, 7.2, 0.2, 2.4]]) put(shop, S.box(w, h, 0.26, line, 0.2), x, y, -1.1);
	for (const s of [-1, 1]) put(shop, S.box(0.2, 2.2, 0.2, line, 0.2), s * 0.8, 5.4, -1.3).rotation.z = s * 0.22;
	put(shop, S.blob(0.5, 0.26, 0.08, "#2c261f", { flat: true }), -0.3, 7.4, -1); put(shop, S.blob(0.26, 0.4, 0.08, "#2c261f", { flat: true }), 0.4, 6.9, -1);
	const brush = put(shop, S.box(0.2, 3, 0.2, "#8a6a48", 0.3), 2.7, 2.2, 0); brush.position.y += 0.3; brush.rotation.z = -0.18; put(shop, S.blob(0.24, 0.5, 0.2, "#2c261f"), 2.96, 3.8, 0);
	for (const x of [-1.65, 1.65]) put(shop, S.box(0.7, 0.8, 0.1, "#c9bd9e", 0.15), x, 1.8, -0.2);
	hollow(shop, line, null);

	// The tower of the storms : a needle of slate on a bare rock, broken at its side, its tip a fork of copper that holds a light
	const tower = group("fleche"); const slate = { pattern: "bricks", scale: 1.6 };
	for (const [x, y, s] of [[-2.2, 0.3, 1.1], [2.1, 0.35, 1.2], [0, 0.4, 1.8], [-1.2, 0.5, 1.1], [1.1, 0.5, 1.1]]) put(tower, S.blob(s, s * 0.55, s * 0.6, "#4a4c64", { facets: true }), x, y, -0.9);
	[[2.9, 1.9, 1.4], [2.5, 2, 3.3], [2.1, 2, 5.2], [1.6, 1.7, 6.9], [1.1, 1.3, 8.2]].forEach(([w, h, y], k) => { put(tower, S.box(w, h, 1.6, k % 2 ? "#4c5074" : "#565b80", 0.14, slate), (k % 2) * 0.1, y, -1.1); put(tower, S.box(w + 0.25, 0.22, 1.8, "#2c2e48", 0.2), 0, y + h / 2, -1.1); });
	for (const [x, y, r] of [[1.5, 4.6, 0.5], [-1.1, 6.6, -0.4], [1.0, 7.6, 0.3]]) { const b = put(tower, S.box(0.7, 0.5, 0.5, "#3e4260", 0.2), x, y, -0.5); b.rotation.z = r; }
	for (const [y, on] of [[2.9, 0], [4.7, 0], [6.4, 0], [7.8, 1]]) put(tower, S.box(0.34, 0.6, 0.1, on ? "#fff2a8" : "#16182a", 0.3, { flat: true }), 0, y, -0.22);
	[-0.5, -0.25, 0, 0.25, 0.5].forEach((x, k) => { put(tower, S.box(0.09, 0.5, 0.08, k === 4 ? "#fff2a8" : "#8a8ca4", 0.2, { flat: true }), x, 1.98, -0.2); });
	for (const s of [-1, 1]) { const f = put(tower, S.box(0.14, 1.2, 0.14, "#c08a50", 0.3), s * 0.34, 9.4, -1); f.rotation.z = -s * 0.3; } put(tower, S.box(0.16, 0.9, 0.16, "#c08a50", 0.3), 0, 8.9, -1);
	put(tower, S.blob(0.26, 0.26, 0.22, "#fff2a8"), 0, 9.75, -0.95);
	hollow(tower, "#2c2e48", "#fff2a8");
	S.ink(root);
	const views = ["forge", "grotte", "atelier", "fleche"].map((name) => ({ name: `landmark_${name}`, part: name, size: [480, 528], tile: 48, oblique: 0.8, supersample: 3, target: [0, -5.3], ink: 1.6, brush: 1 }));
	return { root, views, pose(view) { for (const [name, g] of Object.entries(groups)) g.visible = name === view.part; } };
}
