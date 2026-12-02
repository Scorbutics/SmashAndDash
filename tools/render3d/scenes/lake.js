// The cave under the frozen lake (World/Dungeon/Lake, LakeCave ; SCRIPTING.md "The frozen lake") : its own tileset, as the tower has
// its own (tools/assets/lake3d.sh packs it into Resources/Dungeon/lac.png, a cell for each dungeon::Tile). 48 px a block, drawn 3 x 3 and
// cropped (what goes past its tile is not seen, the patterns repeat each tile).
//   the tiles of every dungeon (floor, knot, walltop, wallface, edge<k>, water<k>, log, up, down, mat, spring, mushroom) in the cave's own
//   stone : blue slate, black ice in its seams, cold water ; a pillar of ice (log), a frozen spring, a cluster of ice crystals (mushroom)
//   what the season makes of its water : ice, bed (drained in summer), lily (the water of spring up to a ledge), leaves (a channel of
//   autumn), icewall (a cascade frozen in winter, a wall)
//   its floors, one look a season and four of each (sfloor<season>_<v> : the first nearly bare) : spring wet moss, summer dry pale slate, autumn fallen leaves,
//   winter frost ; its wall faces a season (sface<season>) : moss dripping, sand at the foot, dead vines, icicles
//   mouth : the way down on the islet of the lake above (Resources/Etude/lake_mouth.png ; the colour key around : over its ground)
//   thinice : the lake above in winter (Resources/Etude/lake_thin_ice.png, World/WorldStreamer stageLake : a wall)
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const groups = {};
	const rand = S.random(41);
	const group = (name) => { const g = new THREE.Group(); groups[name] = g; root.add(g); return g; };
	const box = (g, x, y, z, w, h, d, color, round = 0.3, opts = { steps: 3 }) => { const m = S.box(w, h, d, color, round, opts); m.position.set(x, y, z); g.add(m); return m; };
	const ball = (g, x, y, z, rx, ry, rz, color, opts = {}) => { const m = S.blob(rx, ry, rz, color, opts); m.position.set(x, y, z); g.add(m); return m; };
	const flat = (g, x, z, w, d, color, y = 0.01, turn = 0) => { const m = S.part(new THREE.PlaneGeometry(w, d), color, { flat: true }); m.rotation.x = -Math.PI / 2; m.rotation.z = turn; m.position.set(x, y, z); m.userData.noInk = true; g.add(m); return m; };
	const disc = (g, x, z, r, color, y = 0.012) => { const m = S.part(new THREE.CircleGeometry(r, 20), color, { flat: true }); m.rotation.x = -Math.PI / 2; m.position.set(x, y, z); m.userData.noInk = true; g.add(m); return m; };
	const ground = (g, color, pattern = "cobbles") => { const m = S.part(new THREE.PlaneGeometry(4, 4), color, { flat: true, pattern, scale: 2, period: 1, patches: false }); m.rotation.x = -Math.PI / 2; m.userData.noInk = true; g.add(m); return m; };
	// Slabs of stone (2 x 2 a tile, each its shade), their seams : the floors (flat : their colour kept)
	const shade = (hex, k) => { const c = new THREE.Color(hex); c.offsetHSL(0, 0, k); return `#${c.getHexString()}`; };
	const slabs = (g, color, seed = 0) => { flat(g, 0, 0, 4, 4, shade(color, -0.12), 0); for (let i = -4; i < 4; i++) for (let k = -4; k < 4; k++) { const j = ((i * 7 + k * 13 + seed) % 5 + 5) % 5; flat(g, i * 0.5 + 0.25 + (j - 2) * 0.008, k * 0.5 + 0.25, 0.46, 0.45, shade(color, [-0.04, 0, 0.03, -0.02, 0.05][j]), 0.004); } };
	const cone = (g, x, y, z, r, h, color, down = false) => { const m = S.part(new THREE.ConeGeometry(r, h, 6), color); m.position.set(x, y, z); if (down) m.rotation.x = Math.PI; g.add(m); return m; };

	const STONE = "#8ea4b8", TOP = "#243248", SEAM = "#2a3850", ROCK = "#3f64a0", ROCK_LIGHT = "#5d84c0", ROCK_DARK = "#2c4878";
	const DEEP = "#1f5a86", LIGHT = "#86c4e0", RIM = "#9fb2c4", ICE = "#b4e4f8", ICE_DARK = "#7ab4d8", FROST = "#f2f8fc";
	const LEAVES = ["#d9822b", "#c0612e", "#e0a93a", "#b8452a", "#e6b84a"];
	const SEASON_FLOOR = ["#8ea89c", "#c9bea0", "#a49884", "#cfe0ea"];

	// The tiles of every dungeon
	slabs(group("floor"), STONE);
	{ const g = group("knot"); slabs(g, STONE, 2); disc(g, 0, 0, 0.26, ICE_DARK); disc(g, 0.04, -0.03, 0.18, ICE); flat(g, -0.05, 0.02, 0.22, 0.02, FROST, 0.014, 0.6); }
	ground(group("walltop"), TOP, "dirt");
	const face = (name, rock, more) => {
		const g = group(name); ground(g, rock);
		for (let k = -6; k <= 6; k++) box(g, k / 4, 0.62, 0, 0.24, 1.25, 0.3, [ROCK, ROCK_LIGHT, ROCK_DARK][(k + 9) % 3], 0.3);
		box(g, 0, 1.24, 0.03, 4, 0.1, 0.34, ROCK_DARK, 0.1);
		more?.(g);
	};
	face("wallface", STONE, (g) => { for (let k = -2; k <= 2; k++) cone(g, k * 0.24 + 0.05, 1.04, 0.2, 0.04, 0.22, ICE, true); });
	for (let k = 0; k < 8; k++) {
		const g = group(`edge${k}`); ground(g, TOP, "dirt");
		if (k & 1) { flat(g, 0, -0.44, 1, 0.1, SEAM); flat(g, 0, -0.39, 1, 0.03, ICE_DARK, 0.014); }
		if (k & 2) { flat(g, 0.46, 0, 0.08, 1, SEAM); flat(g, 0.41, 0, 0.03, 1, ICE_DARK, 0.014); }
		if (k & 4) { flat(g, -0.46, 0, 0.08, 1, SEAM); flat(g, -0.41, 0, 0.03, 1, ICE_DARK, 0.014); }
	}
	for (let k = 0; k < 16; k++) {
		const g = group(`water${k}`); const w = S.part(new THREE.PlaneGeometry(4, 4), DEEP, { flat: true }); w.rotation.x = -Math.PI / 2; w.userData.noInk = true; g.add(w);
		for (const [x, z, l] of [[-0.22, -0.18, 0.3], [0.2, 0.1, 0.34], [-0.1, 0.3, 0.2]]) flat(g, x, z, l, 0.04, LIGHT);
		// Its banks : a rim of frosted stone, its seam
		if (k & 1) { flat(g, 0, -0.39, 1, 0.22, RIM, 0.02); flat(g, 0, -0.27, 1, 0.04, SEAM, 0.03); flat(g, 0, -0.33, 1, 0.03, FROST, 0.025); }
		if (k & 2) { flat(g, 0.45, 0, 0.1, 1, RIM, 0.02); flat(g, 0.385, 0, 0.035, 1, SEAM, 0.03); }
		if (k & 4) { flat(g, 0, 0.45, 1, 0.1, RIM, 0.02); flat(g, 0, 0.385, 1, 0.035, SEAM, 0.03); }
		if (k & 8) { flat(g, -0.45, 0, 0.1, 1, RIM, 0.02); flat(g, -0.385, 0, 0.035, 1, SEAM, 0.03); }
	}
	// A pillar of ice (log : it blocks)
	{ const g = group("log"); box(g, 0, 0.08, 0.02, 0.7, 0.16, 0.5, ROCK_DARK, 0.15); box(g, 0, 0.56, 0.02, 0.46, 0.9, 0.34, ICE, 0.35); box(g, -0.08, 0.6, 0.18, 0.06, 0.6, 0.02, FROST, 0.3, { flat: true }); box(g, 0, 1.04, 0.02, 0.58, 0.12, 0.42, ICE_DARK, 0.3); }
	for (const [name, up] of [["up", true], ["down", false]]) {
		const g = group(name); up ? slabs(g, STONE) : flat(g, 0, 0, 4, 4, "#0e1626", 0);
		for (let k = 0; k < 4; k++) box(g, 0, up ? 0.06 + k * 0.1 : 0.02 - k * 0.05, 0.36 - k * 0.22, 0.86, 0.12, 0.22, up ? ["#3f64a0", "#5d84c0", "#7aa2d8", "#a8ccf0"][k] : ["#5d84c0", "#3f64a0", "#2c4878", "#1a2c50"][k], 0.15);
	}
	{ const g = group("mat"); slabs(g, STONE); flat(g, 0, 0, 0.86, 0.8, ICE_DARK, 0.03); flat(g, 0, 0, 0.6, 0.52, ICE, 0.05); }
	{ const g = group("spring"); ball(g, 0, 0.1, 0.02, 0.46, 0.2, 0.36, ROCK_LIGHT, { facets: true }); ball(g, 0, 0.26, 0.02, 0.34, 0.06, 0.24, ICE); cone(g, 0.06, 0.42, 0.04, 0.06, 0.3, FROST); }
	// A cluster of ice crystals (mushroom : it blocks)
	{ const g = group("mushroom"); ball(g, 0, 0.05, 0.04, 0.38, 0.06, 0.3, ROCK_DARK, { flat: true });
		[[0, 0.62, 0.11], [-0.2, 0.42, 0.08], [0.2, 0.48, 0.08], [-0.08, 0.3, 0.06], [0.12, 0.28, 0.06]].forEach(([x, h, r], k) => { const c = cone(g, x, h / 2 + 0.04, 0.04 + (k % 2) * 0.06, r, h, k % 2 ? ICE : "#a8d4ea"); c.rotation.z = -x * 0.9; }); }

	// What the season makes of its water
	{ const g = group("ice"); ground(g, ICE, "none"); for (let k = 0; k < 4; k++) flat(g, -0.3 + rand() * 0.6, -0.3 + rand() * 0.6, 0.3 + rand() * 0.3, 0.018, ICE_DARK, 0.012, rand() * Math.PI); flat(g, 0.15, -0.2, 0.34, 0.05, FROST, 0.014, 0.6); }
	{ const g = group("bed"); ground(g, "#a99a78", "dirt"); for (let k = 0; k < 6; k++) ball(g, -0.4 + rand() * 0.8, 0.03, -0.4 + rand() * 0.8, 0.04 + rand() * 0.04, 0.025, 0.035 + rand() * 0.03, k % 2 ? "#8a8276" : "#6e675d"); disc(g, -0.15, 0.2, 0.12, "#6f9fb8"); }
	{ const g = group("lily"); const w = S.part(new THREE.PlaneGeometry(4, 4), DEEP, { flat: true }); w.rotation.x = -Math.PI / 2; w.userData.noInk = true; g.add(w);
		for (let k = 0; k < 9; k++) { const p = ball(g, -0.33 + (k % 3) * 0.33, 0.025, -0.33 + Math.floor(k / 3) * 0.33, 0.16, 0.012, 0.14, k % 2 ? "#5f9a34" : "#4f8a2c"); p.rotation.y = rand() * Math.PI; }
		ball(g, 0.17, 0.06, -0.15, 0.05, 0.04, 0.05, "#f3d0e6"); }
	{ const g = group("leaves"); const w = S.part(new THREE.PlaneGeometry(4, 4), DEEP, { flat: true }); w.rotation.x = -Math.PI / 2; w.userData.noInk = true; g.add(w);
		for (let k = 0; k < 34; k++) { const l = ball(g, -0.44 + rand() * 0.88, 0.025 + k * 0.0015, -0.44 + rand() * 0.88, 0.11, 0.015, 0.07, LEAVES[k % LEAVES.length]); l.rotation.y = rand() * Math.PI; } }
	{ const g = group("icewall"); ground(g, ICE_DARK, "none"); for (let k = 0; k < 6; k++) { const h = 0.7 + rand() * 0.4; box(g, -0.4 + k * 0.16, h / 2, -0.05, 0.13, h, 0.18, k % 2 ? "#d8eef7" : "#b4dcec", 0.45); }
		for (let k = 0; k < 5; k++) cone(g, -0.36 + k * 0.18, 0.08, 0.12, 0.05, 0.16, FROST); }

	// Its floors, a look a season, four of each : the first nearly bare (most of the floor), the three others each its own marks
	for (let s = 0; s < 4; s++) for (let v = 0; v < 4; v++) {
		const g = group(`sfloor${s}_${v}`); slabs(g, SEASON_FLOOR[s], s * 5 + v);
		const r = S.random(100 + s * 11 + v * 3);
		const at = () => [-0.38 + r() * 0.76, -0.38 + r() * 0.76];
		if (s === 0) {
			// Spring : wet moss, a puddle, sprouts
			for (let k = 0; k < [1, 4, 2, 3][v]; k++) { const [x, z] = at(); disc(g, x, z, 0.04 + r() * 0.07, k % 2 ? "#6f9a3e" : "#8cbc4e"); }
			if (v === 2) { const [x, z] = at(); disc(g, x * 0.5, z * 0.5, 0.18, "#6fa0b8"); }
			if (v === 3) for (let k = 0; k < 4; k++) { const [x, z] = at(); cone(g, x, 0.07, z, 0.02, 0.14, "#7cbc44"); }
		}
		if (s === 1) {
			// Summer : the dry slate, its cracks, pebbles, a white crust of salt
			for (let k = 0; k < [1, 3, 0, 1][v]; k++) { const [x, z] = at(); flat(g, x, z, 0.2 + r() * 0.2, 0.015, "#968a6c", 0.012, r() * Math.PI); }
			if (v === 2) for (let k = 0; k < 5; k++) { const [x, z] = at(); ball(g, x, 0.03, z, 0.05, 0.03, 0.04, k % 2 ? "#9a9080" : "#7e766a"); }
			if (v === 3) { const [x, z] = at(); disc(g, x * 0.5, z * 0.5, 0.2, "#e8e2cc"); }
		}
		if (s === 2) {
			// Autumn : the leaves the wind brought in, few, a heap
			for (let k = 0; k < [1, 3, 9, 0][v]; k++) { const [x, z] = at(); const sp = v === 2 ? 0.45 : 1; const l = ball(g, x * sp, 0.02 + k * 0.002, z * sp, 0.09, 0.012, 0.055, LEAVES[(k + v) % LEAVES.length]); l.rotation.y = r() * Math.PI; }
			if (v === 3) { const [x, z] = at(); flat(g, x, z, 0.3, 0.02, "#7a6a54", 0.012, r() * Math.PI); }
		}
		if (s === 3) {
			// Winter : frost, its crystals, a patch of rime
			for (let k = 0; k < [3, 8, 2, 2][v]; k++) { const [x, z] = at(); disc(g, x, z, 0.015 + r() * 0.03, FROST); }
			if (v === 2) { const [x, z] = at(); for (let k = 0; k < 3; k++) flat(g, x * 0.5, z * 0.5, 0.42, 0.03, FROST, 0.014, k * Math.PI / 3); }
			if (v === 3) { const [x, z] = at(); disc(g, x * 0.5, z * 0.5, 0.24, "#e6f2f8"); }
		}
	}
	// Its wall faces, a season
	face("sface0", SEASON_FLOOR[0], (g) => { for (let k = -2; k <= 2; k++) box(g, k * 0.22 + 0.04, 0.95 - (k % 2) * 0.12, 0.17, 0.1, 0.35 + (k % 2) * 0.2, 0.05, k % 2 ? "#6f9a3e" : "#8cbc4e", 0.45); });
	face("sface1", SEASON_FLOOR[1], (g) => { box(g, 0, 0.1, 0.12, 4, 0.18, 0.2, "#c9b88a", 0.3); });
	face("sface2", SEASON_FLOOR[2], (g) => { for (let k = -2; k <= 2; k++) { box(g, k * 0.22, 0.85, 0.17, 0.03, 0.6, 0.03, "#7a5a3a", 0.3); ball(g, k * 0.22 + 0.04, 0.62, 0.19, 0.06, 0.02, 0.04, LEAVES[(k + 2) % 5]); } });
	face("sface3", SEASON_FLOOR[3], (g) => { for (let k = -4; k <= 4; k++) cone(g, k * 0.11, 1.02 - Math.abs(k % 3) * 0.06, 0.2, 0.04, 0.3 + Math.abs(k % 3) * 0.08, k % 2 ? ICE : FROST, true); box(g, 0, 1.26, 0.06, 4, 0.06, 0.36, FROST, 0.2); });

	// The lake above in winter : a skin of ice over dark water, its cracks and holes
	{ const g = group("thinice"); flat(g, 0, 0, 1.02, 1.02, "#2f6f94", 0); flat(g, 0, 0, 1.0, 1.0, "#9cc9df", 0.03);
		for (let k = 0; k < 3; k++) disc(g, -0.3 + rand() * 0.6, -0.3 + rand() * 0.6, 0.07 + rand() * 0.05, "#1f5576", 0.045);
		for (let k = 0; k < 7; k++) flat(g, -0.35 + rand() * 0.7, -0.35 + rand() * 0.7, 0.25 + rand() * 0.35, 0.02, "#2a5d7c", 0.05, rand() * Math.PI); }

	// The mouth of the cave on the islet of the lake above (Resources/Etude/lake_mouth.png, World/WorldStreamer stageLake) : a ring of frosted
	// rocks, the dark way down, icicles on its far rim
	{ const g = group("mouth");
		for (let k = 0; k < 10; k++) { const a = k / 10 * Math.PI * 2; ball(g, Math.cos(a) * 0.38, 0.06, Math.sin(a) * 0.34, 0.12, 0.09, 0.1, k % 2 ? ROCK_LIGHT : ROCK, { facets: true }); }
		ball(g, 0, 0.02, 0.02, 0.3, 0.01, 0.26, "#0b1220", { flat: true });
		ball(g, 0, 0.025, 0.08, 0.18, 0.01, 0.12, "#1a2a44", { flat: true });
		for (let k = -2; k <= 2; k++) cone(g, k * 0.09, 0.12, -0.24, 0.025, 0.12, FROST, true);
		for (const [x, z] of [[-0.3, -0.25], [0.32, 0.2], [-0.2, 0.33]]) disc(g, x, z, 0.04, FROST, 0.13); }

	S.ink(root);
	const views = [];
	const tile = (name, part, extra = {}) => views.push({ name, part, size: [144, 144], oblique: 0.8, supersample: 4, target: [0, 0], ink: 0.8, brush: Number(options.brush ?? 1), wash: 0.4, crop: [48, 48, 48, 48], period: 48, ...extra });
	for (const name of ["floor", "knot", "walltop", "up", "down", "mat", "ice", "bed", "lily", "leaves"]) tile(name, name);
	for (let k = 0; k < 8; k++) tile(`edge${k}`, `edge${k}`);
	for (let k = 0; k < 16; k++) tile(`water${k}`, `water${k}`);
	for (let s = 0; s < 4; s++) for (let v = 0; v < 4; v++) tile(`sfloor${s}_${v}`, `sfloor${s}_${v}`);
	for (const name of ["wallface", "sface0", "sface1", "sface2", "sface3", "icewall"]) tile(name, name, { target: [0, -0.5], shadows: 3 });
	tile("log", "log", { target: [0, -0.1] });
	for (const name of ["spring", "mushroom"]) tile(name, name, { target: [0, -0.12] });
	views.push({ name: "mouth", part: "mouth", size: [48, 48], oblique: 0.8, target: [0, 0], key: true, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1) });
	views.push({ name: "thinice", part: "thinice", size: [48, 48], oblique: 0.8, target: [0, 0], key: false, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1) });
	return { root, views, pose(view) { for (const [name, g] of Object.entries(groups)) g.visible = name === view.part; } };
}
