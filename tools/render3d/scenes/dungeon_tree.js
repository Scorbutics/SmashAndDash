// The inside of the giant tree (World/Dungeon/Floors.h) : its tiles (48 px a block, in the order of dungeon::Tile) and what
// stands in its rooms (72 px, the feet on the row 64 : the characters of Levels/dungeon.miniska). tools/assets/dungeon3d.sh
// packs them into Resources/Dungeon and Sprites/Charsets/pnj91*.png. A kind of a pack : its own scene, packs/<pack>/tools/render3d/scenes/dungeon_<kind>.js,
// which gives its theme to buildDungeon (its tiles, and the characters its theme adds : more)
import { MATERIALS as M } from "./tones.js";

// A theme : colors (the floor, the walls, their shade, the pattern of the ground, the ribs), water (its deep, its light), knot (d) : the mark
// of a place, shroom (d) : what lies in the rooms (none : the plain wood's), more (d) : the characters it adds (d.envoy). d : the helpers
// (group, box, ball, disc, the groups knot and shroom). The plain wood : the pictures of the characters of the rooms
export const WOOD_THEME = { colors: ["#c08a50", "#6e4a30", "#4a3226", "planks", "#7d563a"], water: ["#d89a28", "#f0c860"] };
// The themes of the base's kinds (--option theme=<kind>)
const THEMES = {
	wood: WOOD_THEME,
	atelier: { colors: ["#e6dabc", "#a39880", "#5a5348", "planks", "#b8ad94"], water: ["#5a4a7a", "#9a86c0"],
		knot: ({ disc }) => { disc(0, 0, 0.17, "#d8705a"); disc(0.22, 0.12, 0.07, "#d8705a"); disc(-0.2, 0.18, 0.06, "#d8705a"); disc(0.08, -0.22, 0.09, "#6a9cd0"); disc(-0.26, -0.12, 0.04, "#e0b840"); },
		shroom: ({ shroom, box, ball }) => ["#d8423a", "#4fa4e8", "#f0c830"].forEach((c, k) => { const x = (k - 1) * 0.27, z = k === 1 ? 0.2 : 0; box(shroom, x, 0.18, z, 0.26, 0.36, 0.24, "#d8d0bc", 0.35); ball(shroom, x, 0.38, z, 0.13, 0.06, 0.12, c, { flat: true }); }) },
	fleche: { colors: ["#6478b4", "#2c3878", "#18205c", "cobbles", "#44549c"], water: ["#1c2464", "#f4ecb4"],
		knot: ({ THREE, S, knot }) => [-0.24, -0.12, 0, 0.12, 0.24].forEach((x, k) => { const m = S.part(new THREE.PlaneGeometry(0.05, 0.5), k === 4 ? "#f4ecb4" : "#5a5c78", { flat: true }); m.rotation.x = -Math.PI / 2; m.rotation.z = (k - 2) * 0.06; m.position.set(x, 0.01, 0); m.userData.noInk = true; knot.add(m); }),
		shroom: ({ shroom, box, ball }) => { box(shroom, 0, 0.06, 0.04, 0.5, 0.12, 0.4, "#2c2e48", 0.2); for (let k = 0; k < 4; k++) ball(shroom, 0, 0.2 + k * 0.12, 0.04, 0.2 - k * 0.02, 0.06, 0.18, k % 2 ? "#c08a50" : "#8a5a32"); ball(shroom, 0, 0.74, 0.04, 0.14, 0.14, 0.14, "#f4ecb4"); } },
	hantee: { colors: ["#a49cb0", "#5e5470", "#2e283c", "cobbles", "#7a6e8c"], water: ["#2c2840", "#a89cc8"],
		knot: ({ disc }) => { disc(-0.08, 0.04, 0.22, "#8a809c"); disc(0.18, -0.06, 0.12, "#8a809c"); disc(0.02, -0.2, 0.05, "#d6d0e4", 0.02); },
		shroom: ({ shroom, box }) => { for (let k = 0; k < 5; k++) { const b = box(shroom, (k % 3 - 1) * 0.17, 0.22 + (k % 2) * 0.08, 0.06 + Math.floor(k / 3) * 0.12, 0.1, 0.46, 0.1, k % 2 ? "#c8c0dc" : "#e8e4f4", 0.45); b.rotation.z = (k % 3 - 1) * -0.4; } } },
};
let WOOD = "#c08a50", BARK = "#6e4a30", DARK = "#4a3226", RIB = "#7d563a", GROUND = "planks";
const LEAF = "#86c22c", GOLD = "#f0c830", RED = "#d8423a", BLUE = "#4fa4e8";

export function build(THREE, S, options = {}) {
	return buildDungeon(THREE, S, options, THEMES[options.theme ?? "wood"]);
}

export function buildDungeon(THREE, S, options, theme) {
	[WOOD, BARK, DARK, GROUND, RIB] = theme.colors;
	const root = new THREE.Group();
	const groups = {};
	const group = (name) => { const g = new THREE.Group(); groups[name] = g; root.add(g); return g; };
	const box = (g, x, y, z, w, h, d, color, round = 0.3, opts = { steps: 3 }) => { const m = S.box(w, h, d, color, round, opts); m.position.set(x, y, z); g.add(m); return m; };
	const ball = (g, x, y, z, rx, ry, rz, color, opts = {}) => { const m = S.blob(rx, ry, rz, color, opts); m.position.set(x, y, z); g.add(m); return m; };
	const plane = (g, color, opts) => { const m = S.part(new THREE.PlaneGeometry(4, 4), color, opts); m.rotation.x = -Math.PI / 2; m.userData.noInk = true; g.add(m); return m; };
	const planks = { pattern: GROUND, scale: 2, period: 1, patches: false };
	const ring = (g, r, color) => { const m = new THREE.Mesh(new THREE.RingGeometry(r - 0.025, r, 24), S.toon(color, { flat: true })); m.rotation.x = -Math.PI / 2; m.position.y = 0.01; m.userData.noInk = true; g.add(m); };

	// The ground tiles
	plane(group("floor"), WOOD, planks);
	const knot = group("knot"); const d = { THREE, S, group, box, ball, knot }; plane(knot, WOOD, planks); 
	// (The mark of a place : a knot of the wood, a grate, a puddle, a splash of paint)
	{ const disc = (x, z, r, color, y = 0.01) => { const m = S.part(new THREE.CircleGeometry(r, 20), color, { flat: true }); m.rotation.x = -Math.PI / 2; m.position.set(x, y, z); m.userData.noInk = true; knot.add(m); };
	d.disc = disc;
	if (theme.knot) theme.knot(d);
	else for (const r of [0.1, 0.2, 0.3]) ring(knot, r, "#96683a"); }
	plane(group("walltop"), DARK, { pattern: "dirt", period: 1, patches: false });
	// The face of a wall : bark, in ribs
	const face = group("wallface"); plane(face, WOOD, planks);
	for (let k = -6; k <= 6; k++) box(face, k / 4, 0.62, 0, 0.23, 1.25, 0.3, k % 2 ? BARK : RIB, 0.35);
	// The top of a wall, inked along the floor beside it (above, on the right, on the left) : Floors.h Tile::Edge
	for (let k = 0; k < 8; k++) { const g = group(`edge${k}`); plane(g, DARK, { pattern: "dirt", period: 1, patches: false });
		const line = (x, z, w, d) => { const m = S.part(new THREE.PlaneGeometry(w, d), "#241813", { flat: true }); m.rotation.x = -Math.PI / 2; m.position.set(x, 0.01, z); m.userData.noInk = true; g.add(m); };
		if (k & 1) line(0, -0.45, 1, 0.1); if (k & 2) line(0.46, 0, 0.08, 1); if (k & 4) line(-0.46, 0, 0.08, 1); }
	// The water of the place (the sap, the molten metal, the tide, the ink) and its banks : Tile::Water
	const [DEEP, LIGHT] = theme.water;
	for (let k = 0; k < 16; k++) { const g = group(`water${k}`); plane(g, DEEP, { flat: true });
		const flat = (x, y, z, w, d, color) => { const m = S.part(new THREE.PlaneGeometry(w, d), color, { flat: true }); m.rotation.x = -Math.PI / 2; m.position.set(x, y, z); m.userData.noInk = true; g.add(m); };
		for (const [x, z, w] of [[-0.22, -0.2, 0.3], [0.2, 0.08, 0.36], [-0.12, 0.3, 0.22]]) flat(x, 0.01, z, w, 0.05, LIGHT);
		if (k & 1) { flat(0, 0.02, -0.39, 1, 0.22, RIB); flat(0, 0.03, -0.26, 1, 0.05, "#241813"); }
		if (k & 2) { flat(0.45, 0.02, 0, 0.1, 1, RIB); flat(0.385, 0.03, 0, 0.04, 1, "#241813"); }
		if (k & 4) { flat(0, 0.02, 0.45, 1, 0.1, RIB); flat(0, 0.03, 0.385, 1, 0.04, "#241813"); }
		if (k & 8) { flat(-0.45, 0.02, 0, 0.1, 1, RIB); flat(-0.385, 0.03, 0, 0.04, 1, "#241813"); } }
	const log = group("log"); ball(log, 0, 0.32, 0.02, 0.4, 0.5, 0.3, BARK, { facets: true }); ball(log, 0, 0.7, 0.02, 0.3, 0.1, 0.22, "#d8a868");
	for (const [name, up] of [["up", true], ["down", false]]) {
		const g = group(name); plane(g, up ? WOOD : "#2a1c18", up ? planks : { flat: true });
		for (let k = 0; k < 4; k++) box(g, 0, up ? 0.06 + k * 0.1 : 0.02 - k * 0.05, 0.36 - k * 0.22, 0.86, 0.12, 0.22, up ? ["#8a5a32", "#a8703f", "#c08a50", "#dcae74"][k] : ["#a8703f", "#8a5a32", "#6a4426", "#4a3020"][k], 0.2);
	}
	const mat = group("mat"); plane(mat, WOOD, planks); box(mat, 0, 0.02, 0, 0.86, 0.04, 0.8, "#f4e2a0", 0.4);
	const spring = group("spring"); ball(spring, 0, 0.1, 0.02, 0.46, 0.2, 0.36, "#b8b0a0", { facets: true }); ball(spring, 0, 0.26, 0.02, 0.34, 0.06, 0.24, BLUE);
	// What lies in the rooms : mushrooms, an anvil, a coral, pots of paint
	const shroom = group("mushroom");
	d.shroom = shroom;
	if (theme.shroom) theme.shroom(d);
	else { box(shroom, 0, 0.18, 0.1, 0.2, 0.36, 0.18, "#f0e6d0", 0.45); ball(shroom, 0, 0.42, 0.08, 0.34, 0.2, 0.26, RED);
	for (const x of [-0.14, 0.02, 0.18]) ball(shroom, x, 0.54, 0.16 - Math.abs(x) * 0.4, 0.05, 0.04, 0.05, "#fff6e8"); }

	// The tower : its own tiles (Floors.h, Tile::Tower) : slabs of slate, some cracked, inlaid with copper, a rune ; walls with runes, pipes, a coil, riveted plates
	if (options.theme === "fleche") {
		const SLATES = ["#5d6a9e", "#54608f", "#6672a6", "#4c588c"], EDGE = "#232a5a", COPPER = "#b87a44", BRIGHT = "#e8b070", LIGHT = "#fff2a8", DIM = "#8f9cd0";
		const at = (g, w, d, x, z, color, y = 0.01, turn = 0) => { const m = S.part(new THREE.PlaneGeometry(w, d), color, { flat: true }); m.rotation.x = -Math.PI / 2; m.rotation.z = turn; m.position.set(x, y, z); m.userData.noInk = true; g.add(m); return m; };
		const again = (name) => { const g = groups[name] ?? group(name); g.clear(); return g; };
		// (Drawn 3 x 3 : what goes past its tile is not seen)
		const slabs = (g, seed) => { at(g, 4, 4, 0, 0, EDGE, 0); for (let i = -2; i <= 2; i++) for (let k = -2; k <= 2; k++) { const t = SLATES[(i * 3 + k * 5 + seed + 40) % 4]; at(g, 0.46, 0.45, i * 0.5 + 0.25 - 0.5, k * 0.5 + 0.25 - 0.5, t, 0.004); } };
		const big = (g, t) => { at(g, 4, 4, 0, 0, EDGE, 0); at(g, 0.95, 0.94, 0, 0, SLATES[t], 0.004); at(g, 0.82, 0.8, 0, 0, SLATES[(t + 2) % 4], 0.006); };
		slabs(again("floor"), 0);
		{ const g = again("knot"); big(g, 0); [-0.24, -0.12, 0, 0.12, 0.24].forEach((x, k) => at(g, 0.05, 0.5 - Math.abs(x) * 0.5, x, 0, k === 4 ? LIGHT : DIM, 0.012, (k - 2) * 0.06)); }
		slabs(again("t0"), 1);
		{ const g = again("t1"); big(g, 1); for (const [x, z, r] of [[-0.2, -0.2, 0.5], [0, 0.02, 1.1], [0.22, 0.2, 0.4]]) at(g, 0.035, 0.3, x, z, EDGE, 0.012, r); }
		{ const g = again("t2"); slabs(g, 2); at(g, 4, 0.11, 0, 0, "#6a4630", 0.01); at(g, 4, 0.06, 0, -0.01, BRIGHT, 0.012); }
		{ const g = again("t3"); big(g, 3); const ring = new THREE.Mesh(new THREE.RingGeometry(0.26, 0.31, 28), S.toon(COPPER, { flat: true })); ring.rotation.x = -Math.PI / 2; ring.position.y = 0.012; ring.userData.noInk = true; g.add(ring); at(g, 0.06, 0.3, 0, 0, LIGHT, 0.014, 0.3); }
		{ const g = again("t4"); at(g, 4, 4, 0, 0, "#12142c", 0); for (let k = -3; k <= 3; k++) at(g, 0.07, 0.9, k * 0.15, 0, "#6a7088", 0.006); for (const z of [-0.43, 0.43]) at(g, 1, 0.08, 0, z, "#8a90a8", 0.008); for (const [x, z] of [[-0.42, -0.42], [0.42, -0.42], [-0.42, 0.42], [0.42, 0.42]]) at(g, 0.07, 0.06, x, z, BRIGHT, 0.01); }
		// The faces : bricks of slate, a base and a head of darker stone
		const wall = (name, more) => { const g = again(name); at(g, 4, 4, 0, 0, EDGE, 0); for (let r = 0; r < 5; r++) for (let i = -4; i <= 4; i++) box(g, i * 0.34 + (r % 2) * 0.17, 0.14 + r * 0.25, 0, 0.32, 0.235, 0.3, SLATES[(i * 3 + r * 5 + 60) % 4], 0.08); box(g, 0, 1.22, 0.04, 4, 0.14, 0.34, "#2c336a", 0.08); box(g, 0, 0.05, 0.06, 4, 0.12, 0.36, "#2c336a", 0.08); more?.(g); };
		const stroke = (g, x, y, h, color, r) => { const m = box(g, x, y, 0.17, 0.07, h, 0.05, color, 0.2, { flat: true }); m.rotation.z = r; m.userData.noInk = true; };
		wall("wallface");
		wall("t5", (g) => stroke(g, 0, 0.62, 0.62, LIGHT, 0.08));
		wall("t6", (g) => { stroke(g, -0.13, 0.62, 0.56, DIM, -0.05); stroke(g, 0.13, 0.62, 0.56, DIM, 0.1); });
		wall("t7", (g) => { for (const x of [-0.2, 0.06]) { box(g, x, 0.6, 0.2, 0.12, 1.2, 0.12, COPPER, 0.4); for (const y of [0.3, 0.86]) box(g, x, y, 0.22, 0.19, 0.08, 0.16, BRIGHT, 0.3); } });
		wall("t8", (g) => { box(g, 0, 0.6, 0.16, 0.6, 0.86, 0.08, "#12142c", 0.2, { flat: true }); for (let k = 0; k < 4; k++) ball(g, 0, 0.34 + k * 0.15, 0.24, 0.2, 0.065, 0.14, k % 2 ? BRIGHT : COPPER); ball(g, 0, 0.94, 0.24, 0.11, 0.1, 0.1, LIGHT); });
		wall("t9", (g) => { box(g, 0, 0.6, 0.17, 0.86, 0.8, 0.06, "#6a7088", 0.1); for (const [x, y] of [[-0.34, 0.3], [0.34, 0.3], [-0.34, 0.9], [0.34, 0.9]]) ball(g, x, y, 0.22, 0.05, 0.05, 0.03, "#a8aec4", { flat: true }); box(g, 0.08, 0.56, 0.21, 0.04, 0.42, 0.02, "#b5603c", 0.1, { flat: true }); });
		// A pillar, bound with copper ; the grate of the way out ; the stairs
		{ const g = again("log"); box(g, 0, 0.1, 0.02, 0.7, 0.2, 0.5, "#2c336a", 0.12); box(g, 0, 0.56, 0.02, 0.5, 0.8, 0.36, SLATES[0], 0.14); box(g, 0, 0.42, 0.03, 0.55, 0.11, 0.4, COPPER, 0.12); box(g, 0, 0.98, 0.02, 0.64, 0.16, 0.46, "#2c336a", 0.12); stroke(g, 0, 0.7, 0.26, DIM, 0.06); }
		{ const g = again("mat"); slabs(g, 0); box(g, 0, 0.02, 0, 0.86, 0.05, 0.8, COPPER, 0.15); at(g, 0.66, 0.6, 0, 0, "#e0a860", 0.06); at(g, 0.08, 0.4, 0, 0, LIGHT, 0.07, 0.1); }
		for (const [name, up] of [["up", true], ["down", false]]) { const g = again(name); up ? slabs(g, 0) : at(g, 4, 4, 0, 0, "#0e1026", 0); for (let k = 0; k < 4; k++) { box(g, 0, up ? 0.06 + k * 0.1 : 0.02 - k * 0.05, 0.36 - k * 0.22, 0.86, 0.12, 0.22, up ? ["#3c4680", "#4c588c", "#5d6a9e", "#7684bc"][k] : ["#4c588c", "#3c4680", "#2c336a", "#1c2050"][k], 0.12); } }
	}
	// What stands in the rooms
	const door = group("pnj910"); box(door, 0, 0.5, 0, 0.94, 1, 0.24, "#a8703f", 0.2, { pattern: "planks", scale: 2, steps: 3 }); box(door, 0, 0.5, 0.15, 0.2, 0.28, 0.08, GOLD, 0.3); box(door, 0, 0.48, 0.2, 0.05, 0.12, 0.03, DARK, 0.3);
	const big = group("pnj911"); box(big, 0, 0.56, 0, 1, 1.12, 0.28, "#5a3a2c", 0.2); box(big, 0, 0.56, 0.17, 0.44, 0.5, 0.08, RED, 0.45); box(big, 0, 0.56, 0.22, 0.12, 0.24, 0.05, GOLD, 0.4);
	const brambles = group("pnj912"); for (let k = 0; k < 9; k++) { const b = box(brambles, (k % 3 - 1) * 0.28, 0.2 + Math.floor(k / 3) * 0.27, (k % 2) * 0.1, 0.5, 0.13, 0.13, k % 2 ? "#5e7a2c" : "#466024", 0.45); b.rotation.z = (k % 2 ? 0.7 : -0.7) + k * 0.08; }
	for (let k = 0; k < 8; k++) { const t = S.part(new THREE.ConeGeometry(0.05, 0.16, 5), RED); t.position.set((k % 4 - 1.5) * 0.24, 0.3 + (k % 3) * 0.24, 0.16); t.rotation.x = 1.1; brambles.add(t); }
	const dry = group("pnj913"); ball(dry, 0, 0.24, 0, 0.5, 0.32, 0.34, "#c8a878", { facets: true }); for (let k = 0; k < 5; k++) { const r = box(dry, (k - 2) * 0.2, 0.5, 0.02, 0.1, 0.7, 0.1, "#a88a68", 0.45); r.rotation.z = (k - 2) * -0.22; }
	const bud = group("pnj914"); for (let k = 0; k < 6; k++) { const p = ball(bud, Math.sin(k * 1.05) * 0.22, 0.46, Math.cos(k * 1.05) * 0.16, 0.2, 0.42, 0.14, k % 2 ? "#e88ab0" : "#d86a98"); p.rotation.z = -Math.sin(k * 1.05) * 0.3; } for (const s of [-1, 1]) ball(bud, s * 0.34, 0.12, 0.1, 0.26, 0.08, 0.16, LEAF);
	const web = group("pnj915"); for (let k = 0; k < 6; k++) { const s = box(web, 0, 0.5, 0, 1.15, 0.05, 0.05, "#f2f2ee", 0.4, { flat: true }); s.rotation.z = k * Math.PI / 6; } for (const r of [0.18, 0.32, 0.46]) { const t = S.part(new THREE.TorusGeometry(r, 0.022, 5, 12), "#f2f2ee", { flat: true }); t.position.set(0, 0.5, 0.04); web.add(t); }
	const chest = group("pnj916"); box(chest, 0, 0.24, 0, 0.66, 0.42, 0.44, "#b8783c", 0.2); box(chest, 0, 0.52, 0, 0.7, 0.26, 0.48, "#d09048", 0.45); box(chest, 0, 0.42, 0.25, 0.14, 0.2, 0.06, GOLD, 0.3);
	const gate = group("pnj917"); for (let k = -2; k <= 2; k++) { const v = box(gate, k * 0.21, 0.55, 0, 0.16, 1.1, 0.16, k % 2 ? "#4e8f1c" : "#3c6e18", 0.45); v.rotation.z = k * 0.1; } box(gate, 0, 0.5, 0.1, 0.96, 0.12, 0.1, BARK, 0.4);
	const keyOf = (g, color, s) => { const t = S.part(new THREE.TorusGeometry(0.15 * s, 0.05 * s, 8, 16), color); t.position.set(0, 0.62, 0); g.add(t); box(g, 0, 0.32, 0, 0.09 * s, 0.4, 0.08, color, 0.3); box(g, 0.09 * s, 0.2, 0, 0.16 * s, 0.08, 0.08, color, 0.3); };
	keyOf(group("pnj918"), GOLD, 1.1); keyOf(group("pnj919"), RED, 1.5);
	// The puzzles : a lantern (dark, lit), a singing flower (closed, open ; three colours)
	for (const [n, lit] of [[922, false], [923, true]]) {
		const g = group(`pnj${n}`); box(g, 0, 0.1, 0, 0.36, 0.2, 0.3, BARK, 0.4); box(g, 0, 0.28, 0, 0.1, 0.3, 0.1, BARK, 0.4);
		ball(g, 0, 0.62, 0, 0.3, 0.34, 0.26, lit ? "#ffe27a" : "#5c6470", lit ? { flat: true } : {}); box(g, 0, 0.94, 0, 0.34, 0.1, 0.28, DARK, 0.4);
	}
	const flower = (n, color, open) => { const g = group(`pnj${n}`); box(g, 0, 0.26, 0, 0.1, 0.5, 0.1, "#4e8f1c", 0.45); for (const s of [-1, 1]) ball(g, s * 0.2, 0.12, 0.04, 0.2, 0.07, 0.12, LEAF);
		for (let k = 0; k < 6; k++) ball(g, Math.sin(k * 1.05) * (open ? 0.3 : 0.1), 0.66, Math.cos(k * 1.05) * (open ? 0.24 : 0.08), open ? 0.2 : 0.13, open ? 0.1 : 0.26, 0.14, color); if (open) ball(g, 0, 0.72, 0, 0.14, 0.12, 0.12, "#ffe27a", { flat: true }); };
	flower(924, "#e8463c", false); flower(925, "#4fa4e8", false); flower(926, "#f0c830", false); flower(927, "#f6f0e0", true);
	// The way in, outside : the foot of the hollow tree
	// A heap of leaves (the autumn : Levels/leaves.miniska)
	const heap = group("pnj928"); ball(heap, 0, 0.06, 0, 0.44, 0.3, 0.32, "#a8482c");
	for (let k = 0; k < 60; k++) { const a = k * 2.4, u = Math.sqrt((k + 0.5) / 60); const l = box(heap, Math.cos(a) * u * 0.46, 0.1 + 0.3 * Math.sqrt(1 - u * u * 0.96), Math.sin(a) * u * 0.34, 0.17, 0.035, 0.1, ["#e8a030", "#d8642c", "#f0c830", "#b8482c", "#c87a28"][k % 5], 0.45); l.rotation.y = k * 1.7; l.rotation.z = -Math.cos(a) * u * 0.7; l.rotation.x = Math.sin(a) * u * 0.7 + 0.2; }
	// A fossil (the dry beds : Levels/fossil.miniska) : a spiral shell in a slab
	const fossil = group("pnj929"); ball(fossil, 0, 0.36, 0, 0.42, 0.4, 0.16, "#8e7a60", { facets: true });
	for (let k = 0; k < 90; k++) { const a = k * 0.16, r = 0.02 + k * 0.0027, w = 0.016 + k * 0.0004; ball(fossil, Math.cos(a) * r, 0.5 + Math.sin(a) * r, 0.2, w, w, 0.02, "#f8ecc8", { flat: true }); }
	// The envoys of the factions (Levels/faction.miniska) : a hooded robe, a banner ; the base's (pnj930), a pack's in its theme (more : d.envoy)
	d.envoy = (name, color) => {
		const g = group(name);
		const robe = S.part(new THREE.ConeGeometry(0.34, 0.8, 10), color); robe.position.set(-0.06, 0.4, -0.05); robe.scale.z = 0.45; g.add(robe);
		ball(g, -0.06, 0.86, 0, 0.27, 0.27, 0.16, color); ball(g, -0.06, 0.94, 0.14, 0.17, 0.16, 0.05, "#f2c8a0", { flat: true });
		for (const s of [-1, 1]) ball(g, -0.06 + s * 0.07, 0.97, 0.2, 0.025, 0.04, 0.02, "#241c18", { flat: true });
		box(g, 0.36, 0.7, 0, 0.06, 1.4, 0.06, "#6e4a30", 0.3); box(g, 0.2, 1.18, 0.03, 0.34, 0.4, 0.04, "#f2e2bc", 0.1); ball(g, 0.2, 1.18, 0.08, 0.1, 0.12, 0.02, color, { flat: true });
	};
	d.envoy("pnj930", "#8a5ab8");
	// The other obstacles : a rock (Combat), a slide of sand (Sol), a machine (Electrique), a mist (Psy)
	const rock = group("pnj934"); ball(rock, 0, 0.42, 0, 0.5, 0.48, 0.36, "#9a9488", { facets: true }); ball(rock, 0.26, 0.16, 0.16, 0.22, 0.18, 0.16, "#82796c", { facets: true });
	const sand = group("pnj935"); for (let k = 0; k < 4; k++) ball(sand, (k - 1.5) * 0.24, 0.14 + (k % 2) * 0.16, 0, 0.36, 0.26, 0.28, k % 2 ? "#e2c286" : "#cfa868");
	const machine = group("pnj936"); box(machine, 0, 0.5, 0, 0.9, 0.9, 0.26, "#5a6470", 0.15); for (const x of [-0.24, 0, 0.24]) box(machine, x, 0.5, 0.16, 0.07, 0.76, 0.06, "#8d98a4", 0.3); ball(machine, 0, 0.86, 0.2, 0.1, 0.1, 0.05, "#3a3430", { flat: true });
	const mist = group("pnj937"); for (let k = 0; k < 7; k++) ball(mist, Math.sin(k * 2.1) * 0.26, 0.2 + k * 0.11, Math.cos(k * 1.7) * 0.06, 0.34 - k * 0.015, 0.14, 0.14, k % 2 ? "#cdb8e6" : "#e6dcf2");
	// The puzzles of the other dungeons : a basin (empty, low, high, full), a crate, a canvas (white, painted)
	[0, 0.18, 0.34, 0.46].forEach((water, k) => {
		const g = group(`pnj${938 + k}`); ball(g, 0, 0.2, 0, 0.46, 0.3, 0.34, "#b8b0a0", { facets: true }); ball(g, 0, 0.44, 0, 0.36, 0.06, 0.26, "#4a4640", { flat: true });
		if (water) { ball(g, 0, 0.5, 0.02, 0.12 + water * 0.5, 0.06, 0.08 + water * 0.38, "#4fa4e8", { flat: true }); }
		if (k === 3) ball(g, 0, 0.5, 0, 0.36, 0.1, 0.26, "#7cc0f0");
	});
	const crate = group("pnj942"); box(crate, 0, 0.42, 0, 0.8, 0.8, 0.5, "#8a6a48", 0.1, { pattern: "planks", scale: 2, steps: 3 }); for (const y of [0.1, 0.74]) box(crate, 0, y, 0.02, 0.86, 0.12, 0.54, "#4a4650", 0.2); for (const x of [-0.36, 0.36]) box(crate, x, 0.42, 0.02, 0.12, 0.8, 0.54, "#4a4650", 0.2);
	for (const [n, done] of [[943, false], [944, true]]) {
		const g = group(`pnj${n}`); for (const s of [-1, 1]) box(g, s * 0.24, 0.3, 0, 0.08, 0.7, 0.08, BARK, 0.3).rotation.z = s * 0.18;
		box(g, 0, 0.64, 0.04, 0.76, 0.62, 0.08, "#8a7a60", 0.1); box(g, 0, 0.64, 0.1, 0.64, 0.5, 0.04, done ? "#f0c040" : "#f8f2e2", 0.05, { flat: true });
		if (done) { ball(g, -0.14, 0.7, 0.16, 0.16, 0.1, 0.02, "#d8423a", { flat: true }); ball(g, 0.14, 0.58, 0.16, 0.16, 0.1, 0.02, "#4fa4e8", { flat: true }); ball(g, 0.06, 0.76, 0.16, 0.1, 0.07, 0.02, "#4e8f1c", { flat: true }); }
	}
	// The small keys of the other dungeons : a dial (1 to 4), the furnace, a shell (closed, three pearls), the pots, the samples
	for (let n = 1; n <= 4; n++) {
		const g = group(`pnj${944 + n}`); box(g, 0, 0.36, 0, 0.72, 0.72, 0.3, "#5a6470", 0.15); ball(g, 0, 0.4, 0.16, 0.28, 0.28, 0.04, "#f2e2bc", { flat: true });
		const a = Math.PI / 2 - (n - 1) * Math.PI / 2; const hand = box(g, Math.cos(a) * 0.12, 0.42 + Math.sin(a) * 0.12, 0.24, 0.24, 0.07, 0.03, RED, 0.2, { flat: true }); hand.rotation.z = a;
	}
	const furnace = group("pnj949"); box(furnace, 0, 0.42, 0, 0.86, 0.8, 0.4, "#8a3c2c", 0.2, { pattern: "bricks", scale: 2, steps: 3 }); box(furnace, 0, 0.3, 0.2, 0.44, 0.34, 0.06, "#33262a", 0.3); box(furnace, 0, 0.26, 0.25, 0.3, 0.18, 0.04, "#f0a030", 0.3, { flat: true });
	["", "#e8463c", "#4fa4e8", "#f0c830"].forEach((pearl, k) => {
		const g = group(`pnj${950 + k}`); ball(g, 0, 0.14, 0, 0.36, 0.16, 0.26, "#f2c8b8");
		if (pearl) { const lid = ball(g, 0, 0.42, -0.12, 0.36, 0.3, 0.08, "#f2c8b8"); lid.rotation.x = -0.2; ball(g, 0, 0.26, 0.08, 0.17, 0.17, 0.12, pearl, { flat: true }); } else ball(g, 0, 0.26, 0, 0.36, 0.16, 0.26, "#e0a890");
	});
	["#d8423a", "#f0c830", "#4fa4e8"].forEach((color, k) => { const g = group(`pnj${954 + k}`); ball(g, 0, 0.26, 0, 0.34, 0.3, 0.28, "#b8783c"); ball(g, 0, 0.5, 0.02, 0.28, 0.09, 0.2, color, { flat: true }); });
	// (The sample without the red, without the yellow, without the blue)
	["#4e8f1c", "#8a5ab8", "#e8843c"].forEach((color, k) => { const g = group(`pnj${958 + k}`); box(g, 0, 0.34, 0, 0.1, 0.68, 0.1, BARK, 0.3); box(g, 0, 0.72, 0.04, 0.66, 0.5, 0.08, "#f8f2e2", 0.1); box(g, 0, 0.72, 0.1, 0.5, 0.36, 0.04, color, 0.1, { flat: true }); });
	// A bar : a shortcut, closed from the other side
	const bar = group("pnj961"); box(bar, 0, 0.5, -0.08, 0.96, 1, 0.16, "#8a6a48", 0.1, { pattern: "planks", scale: 2, steps: 3 }); box(bar, 0, 0.56, 0.1, 1.06, 0.2, 0.14, "#c08a50", 0.3); for (const x of [-0.36, 0.36]) box(bar, x, 0.56, 0.16, 0.12, 0.32, 0.12, "#4a4650", 0.2);
	// The puzzles of the tree (Levels/puzzle.miniska) : a hedge, thorns in flower, the stump of the shears, a curtain of lianas, a liana
	const hedge = group("pnj962"); ball(hedge, 0, 0.34, 0, 0.5, 0.42, 0.34, "#5f9a2c", { facets: true }); ball(hedge, -0.2, 0.56, 0.06, 0.26, 0.2, 0.2, "#7fb83a", { facets: true }); ball(hedge, 0.22, 0.5, 0.1, 0.24, 0.2, 0.2, "#6faa32", { facets: true });
	const thorn = group("pnj963"); for (let k = 0; k < 8; k++) { const b = box(thorn, ((k * 3) % 8 - 3.5) * 0.11, 0.3 + (k % 3) * 0.16, (k % 2) * 0.12, 0.62, 0.1, 0.1, k % 2 ? "#4a4058" : "#39324a", 0.45); b.rotation.z = (k % 2 ? 0.8 : -0.7) + k * 0.1; }
	for (const [x, y] of [[-0.26, 0.62], [0.2, 0.72], [0.02, 0.34], [0.34, 0.32]]) { ball(thorn, x, y, 0.2, 0.1, 0.1, 0.06, "#d86a98", { flat: true }); ball(thorn, x, y, 0.25, 0.035, 0.035, 0.02, "#f8e0a0", { flat: true }); }
	const stump = group("pnj964"); ball(stump, 0, 0.2, 0, 0.42, 0.26, 0.32, BARK, { facets: true }); ball(stump, 0, 0.4, 0, 0.34, 0.06, 0.24, "#d8a868", { flat: true });
	for (const s of [-1, 1]) { const blade = box(stump, s * 0.09, 0.78, 0.06, 0.08, 0.5, 0.04, "#c8d0d8", 0.3); blade.rotation.z = s * 0.28; const ring = S.part(new THREE.TorusGeometry(0.1, 0.035, 6, 12), RED); ring.position.set(-s * 0.13, 0.5, 0.1); stump.add(ring); }
	const curtain = group("pnj965"); for (let k = 0; k < 7; k++) { box(curtain, (k - 3) * 0.14, 0.62, (k % 2) * 0.07, 0.1, 1.2, 0.08, k % 2 ? "#3c7a2a" : "#4e9a34", 0.45); ball(curtain, (k - 3) * 0.14, 0.26 + (k % 3) * 0.3, 0.12, 0.1, 0.07, 0.04, "#86c22c"); }
	const liana = group("pnj966"); box(liana, 0, 0.8, 0, 0.1, 1.1, 0.1, "#4e9a34", 0.45); ball(liana, 0, 0.3, 0.06, 0.17, 0.17, 0.15, "#f0c830"); for (const s of [-1, 1]) ball(liana, s * 0.18, 0.6, 0.04, 0.18, 0.06, 0.1, LEAF); box(liana, 0, 0.06, 0, 0.3, 0.1, 0.24, BARK, 0.4);
	// The tides : the water of a basin, a beached log, a rock, a valve
	const pool = group("pnj967"); ball(pool, 0, 0.02, 0, 0.5, 0.1, 0.4, "#2f7fc0", { flat: true }); for (const [x, z] of [[-0.16, -0.1], [0.18, 0.04], [-0.06, 0.18]]) ball(pool, x, 0.1, z, 0.14, 0.03, 0.04, "#8fd0ec", { flat: true });
	const beached = group("pnj968"); box(beached, 0, 0.26, 0, 1, 0.42, 0.42, "#8a6a48", 0.45, { pattern: "planks", scale: 2, steps: 3 }); ball(beached, 0.5, 0.26, 0.02, 0.08, 0.2, 0.2, "#d8a868", { flat: true }); box(beached, -0.1, 0.5, 0.1, 0.12, 0.22, 0.12, "#6e4a30", 0.4);
	const shellrock = group("pnj969"); ball(shellrock, 0, 0.36, 0, 0.5, 0.44, 0.36, "#6a8a94", { facets: true }); for (const [x, y] of [[-0.2, 0.3], [0.18, 0.46], [0.04, 0.18]]) ball(shellrock, x, y, 0.32, 0.09, 0.07, 0.05, "#f2c8b8");
	// The handwheel of a sluice (the tides ; a pack's dam turns it too) : a post on its foot, a
	// wheel of wood bound with iron, its spokes, a handle
	const valve = group("pnj970");
	{ const WOOD = "#b87a4c", DARKW = "#7c5a3a", IRON = "#4a4640";
		box(valve, 0, 0.06, 0.02, 0.42, 0.12, 0.3, "#b8b0a4", 0.3); box(valve, 0, 0.36, 0, 0.16, 0.6, 0.16, DARKW, 0.2);
		const rim = S.part(new THREE.TorusGeometry(0.27, 0.05, 8, 22), WOOD); rim.position.set(0, 0.72, 0.13); valve.add(rim);
		const band = S.part(new THREE.TorusGeometry(0.27, 0.018, 6, 22), IRON); band.position.set(0, 0.72, 0.18); valve.add(band);
		for (let k = 0; k < 3; k++) { const spoke = box(valve, 0, 0.72, 0.13, 0.52, 0.05, 0.05, DARKW, 0.3); spoke.rotation.z = k * Math.PI / 3; }
		ball(valve, 0, 0.72, 0.17, 0.07, 0.07, 0.05, IRON); box(valve, 0.24, 0.9, 0.2, 0.05, 0.05, 0.12, DARKW, 0.4); }
	// The forge : the crucible, its mould, slag, the lever
	const pot = group("pnj971"); ball(pot, 0, 0.36, 0, 0.42, 0.38, 0.34, "#3e3a44"); ball(pot, 0, 0.64, 0, 0.32, 0.08, 0.24, "#f0a030", { flat: true }); for (const s of [-1, 1]) box(pot, s * 0.42, 0.5, 0, 0.12, 0.16, 0.12, "#5a6470", 0.3);
	const mould = group("pnj972"); box(mould, 0, 0.16, 0, 0.9, 0.3, 0.6, "#7a6a60", 0.2); box(mould, 0, 0.32, 0, 0.66, 0.04, 0.4, "#33262a", 0.2, { flat: true }); box(mould, 0, 0.35, 0, 0.3, 0.02, 0.16, "#8a3c2c", 0.3, { flat: true });
	const slag = group("pnj973"); ball(slag, 0, 0.28, 0, 0.46, 0.36, 0.34, "#4a4046", { facets: true }); ball(slag, 0.16, 0.36, 0.26, 0.1, 0.06, 0.04, "#e8742c", { flat: true }); ball(slag, -0.2, 0.22, 0.28, 0.08, 0.05, 0.04, "#e8742c", { flat: true });
	const lever = group("pnj974"); box(lever, 0, 0.14, 0, 0.56, 0.28, 0.4, "#5a6470", 0.2); { const h = box(lever, 0.12, 0.56, 0, 0.08, 0.62, 0.08, "#8d98a4", 0.3); h.rotation.z = -0.4; } ball(lever, 0.26, 0.84, 0, 0.11, 0.11, 0.1, RED);
	// The mosaic : a canvas, a model, of each colour
	["#d8423a", "#f0c830", "#4fa4e8"].forEach((color, k) => {
		const c = group(`pnj${975 + k}`); for (const s of [-1, 1]) box(c, s * 0.24, 0.3, 0, 0.08, 0.7, 0.08, BARK, 0.3).rotation.z = s * 0.18; box(c, 0, 0.64, 0.04, 0.76, 0.62, 0.08, "#8a7a60", 0.1); box(c, 0, 0.64, 0.1, 0.64, 0.5, 0.04, color, 0.05, { flat: true });
		const m = group(`pnj${978 + k}`); box(m, 0, 0.5, 0, 0.14, 1, 0.14, "#5a5348", 0.3); box(m, 0, 0.9, 0.06, 0.6, 0.44, 0.1, "#f0c830", 0.1); ball(m, 0, 0.9, 0.14, 0.2, 0.15, 0.04, color, { flat: true });
	});
	// The braziers outside (Levels/brazier.miniska) : cold, lit
	for (const lit of [0, 1]) {
		const g = group(`pnj${989 + lit}`);
		for (const s of [-1, 0, 1]) { const leg = box(g, s * 0.2, 0.24, s ? 0.06 : -0.14, 0.09, 0.5, 0.09, "#4a4650", 0.3); leg.rotation.z = s * -0.22; }
		ball(g, 0, 0.54, 0, 0.38, 0.2, 0.3, "#5a6470"); ball(g, 0, 0.66, 0, 0.32, 0.06, 0.22, lit ? "#e0561e" : "#33262a", { flat: true });
		if (lit) { ball(g, 0, 0.92, 0, 0.22, 0.34, 0.18, "#e8742c"); ball(g, -0.14, 0.82, 0.06, 0.11, 0.22, 0.1, "#e0561e"); ball(g, 0.15, 0.8, 0.04, 0.1, 0.2, 0.1, "#e0561e"); ball(g, 0.01, 0.84, 0.16, 0.12, 0.22, 0.06, "#f8d050", { flat: true }); }
		else for (const [x, z] of [[-0.12, 0.06], [0.1, 0.02], [0, 0.12]]) ball(g, x, 0.7, z, 0.09, 0.05, 0.07, "#8a8478", { facets: true });
	}
	// The old stone of a moat (Levels/seed.miniska)
	{ const s = group("pnj991"); box(s, 0, 0.46, 0, 0.62, 0.92, 0.3, "#8f988f", 0.35, { pattern: "cobbles", scale: 2, steps: 3 }); ball(s, 0, 0.92, 0, 0.3, 0.16, 0.16, "#9aa49a"); ball(s, 0, 0.58, 0.17, 0.13, 0.17, 0.03, "#4e5a4e", { flat: true }); ball(s, 0.08, 0.76, 0.17, 0.09, 0.05, 0.03, "#86c22c", { flat: true }); ball(s, -0.26, 0.1, 0.14, 0.16, 0.12, 0.12, LEAF); ball(s, 0.28, 0.08, 0.12, 0.14, 0.1, 0.1, LEAF); }
	// A mark of the invisible ink (Levels/ink.miniska) : the trace on the ground, the glow over the sketch (Menu/ink.png)
	{ const s = group("pnj997"); for (const a of [-0.7, 0.7]) { const b = box(s, 0, 0.05, 0, 0.5, 0.04, 0.12, "#3f7fb8", 0.4, { flat: true }); b.rotation.y = a; } ball(s, 0.2, 0.04, 0.14, 0.05, 0.03, 0.04, "#3f7fb8", { flat: true }); }
	{ const s = group("trapink"); const ringed = S.part(new THREE.TorusGeometry(0.42, 0.06, 8, 28), "#35c8e8", { flat: true }); ringed.position.set(0, 0.5, 0); s.add(ringed); for (const a of [-0.78, 0.78]) { const b = box(s, 0, 0.5, 0.04, 0.5, 0.1, 0.06, "#8ff0ff", 0.5, { flat: true }); b.rotation.z = a; } for (const [x, y] of [[-0.5, 0.95], [0.52, 0.9], [0.5, 0.08]]) ball(s, x, y, 0, 0.06, 0.06, 0.05, "#35c8e8", { flat: true }); }
	// The dye shrubs (Levels/shrub.miniska) : of the meadow, the woods, the snow, the desert ; cut
	[["#6aa838", "#f0c830"], ["#c8602c", "#d8423a"], ["#8fb0b8", "#4f7fd0"], ["#a8a058", "#d89a3c"], null].forEach((tones, k) => {
		const g = group(`pnj${992 + k}`);
		for (const s of [-1, 0, 1]) { const stem = box(g, s * 0.16, 0.2, 0, 0.07, 0.42, 0.07, "#6e4a30", 0.3); stem.rotation.z = s * -0.35; }
		if (!tones) { ball(g, -0.2, 0.36, 0.02, 0.13, 0.1, 0.11, "#7a8a5a", { facets: true }); ball(g, 0.18, 0.3, 0.04, 0.1, 0.08, 0.09, "#7a8a5a", { facets: true }); return; }
		for (const [x, y, z, r] of [[0, 0.62, 0, 0.34], [-0.26, 0.46, 0.04, 0.24], [0.26, 0.46, 0.04, 0.24], [0, 0.42, 0.14, 0.24]]) ball(g, x, y, z, r, r * 0.86, r * 0.8, tones[0], { facets: true });
		for (const [x, y, z] of [[-0.14, 0.72, 0.24], [0.16, 0.66, 0.26], [0, 0.5, 0.36], [-0.32, 0.5, 0.22], [0.33, 0.48, 0.22], [0.02, 0.86, 0.14]]) ball(g, x, y, z, 0.075, 0.075, 0.06, tones[1]);
	});
	// What lies on the ground (Levels/ground.miniska) : a tuft of fiber, the pigments, a drop of paint
	{ const g = group("pnj1014"); [[-0.16, 0.3, 0.35], [-0.07, 0.42, 0.14], [0.02, 0.46, -0.04], [0.11, 0.4, -0.2], [0.18, 0.28, -0.4]].forEach(([x, h, r], k) => { const b = box(g, x, h / 2 + 0.02, 0, 0.07, h, 0.06, k % 2 ? "#c9b060" : "#a89a48", 0.4); b.rotation.z = r; }); box(g, 0, 0.14, 0.02, 0.28, 0.07, 0.14, "#7a5634", 0.4); }
	["#5a9a4a", "#c8443c", "#4a7cc0", "#d29a3c"].forEach((tone, k) => { const g = group(`pnj${1015 + k}`); ball(g, -0.09, 0.14, 0.02, 0.19, 0.15, 0.15, tone, { facets: true }); ball(g, 0.13, 0.1, 0.04, 0.13, 0.11, 0.11, tone, { facets: true }); ball(g, 0.02, 0.09, 0.15, 0.09, 0.08, 0.08, tone, { facets: true }); });
	{ const g = group("pnj1019"); ball(g, 0, 0.17, 0, 0.17, 0.17, 0.15, "#b98be0"); box(g, 0, 0.33, 0, 0.09, 0.2, 0.09, "#b98be0", 0.5); ball(g, -0.06, 0.22, 0.14, 0.04, 0.05, 0.03, "#f6ecff", { flat: true }); }
	// A fulgurite (Levels/storm.miniska) : the light of a strike, caught in glass, in the sand it melted
	{ const g = group("pnj1020"); ball(g, 0, 0.05, 0, 0.3, 0.06, 0.2, "#4a4454", { flat: true }); [[0, 0.5, 0], [-0.13, 0.3, 0.5], [0.14, 0.36, -0.42]].forEach(([x, h, r]) => { const b = box(g, x, h / 2, 0, 0.12, h, 0.12, "#f4ecc0", 0.3); b.rotation.z = r; }); ball(g, 0, 0.5, 0.04, 0.08, 0.1, 0.06, "#ffffff", { flat: true }); }
	// The tower : the conduits (a stone, its line of ink, dark then lit), the coil, the lamp, the iron block and its plate, the poles, a pit, a pillar
	{ const line = (g, s, on) => { const c = on ? "#fff2a8" : "#23243a"; const put = (x, z, w, d) => { const m = S.part(new THREE.BoxGeometry(w, 0.05, d), c, { flat: true }); m.position.set(x, 0.17, z); m.userData.noInk = !on; g.add(m); }; box(g, 0, 0.07, 0, 0.86, 0.14, 0.66, on ? "#a89c78" : "#7c7e98", 0.18); ball(g, 0, 0.17, 0, 0.12, 0.05, 0.1, c, { flat: true }); if (s & 1) put(0, -0.2, 0.15, 0.4); if (s & 2) put(0.34, 0, 0.68, 0.13); if (s & 4) put(0, 0.2, 0.15, 0.4); if (s & 8) put(-0.34, 0, 0.68, 0.13); };
	[10, 5, 3, 6, 12, 9].forEach((s, k) => { line(group(`pnj${1021 + k}`), s, false); line(group(`pnj${1027 + k}`), s, true); });
	{ const g = group("pnj1033"); box(g, 0, 0.1, 0, 0.6, 0.2, 0.46, "#2c2e48", 0.2); for (let k = 0; k < 4; k++) ball(g, 0, 0.28 + k * 0.13, 0, 0.24, 0.07, 0.2, k % 2 ? "#e0a860" : "#a8703f"); ball(g, 0, 0.84, 0, 0.15, 0.15, 0.14, "#fff2a8"); }
	for (const on of [0, 1]) { const g = group(`pnj${1034 + on}`); box(g, 0, 0.08, 0, 0.5, 0.16, 0.4, "#2c2e48", 0.2); box(g, 0, 0.34, 0, 0.12, 0.4, 0.12, "#565b80", 0.3); ball(g, 0, 0.72, 0, 0.26, 0.3, 0.22, on ? "#fff2a8" : "#5c6488"); if (on) ball(g, 0, 0.72, 0.18, 0.13, 0.16, 0.06, "#ffffff", { flat: true }); }
	{ const g = group("pnj1036"); box(g, 0, 0.38, 0, 0.72, 0.72, 0.56, "#6a7088", 0.14); for (const [x, y] of [[-0.24, 0.18], [0.24, 0.18], [-0.24, 0.58], [0.24, 0.58]]) ball(g, x, y, 0.28, 0.05, 0.05, 0.04, "#a8aec4", { flat: true }); box(g, 0, 0.38, 0.28, 0.3, 0.12, 0.04, "#3e4260", 0.2, { flat: true }); }
	{ const g = group("pnj1037"); box(g, 0, 0.05, 0, 0.86, 0.1, 0.66, "#c08a50", 0.2); box(g, 0, 0.11, 0, 0.56, 0.03, 0.4, "#e0a860", 0.2, { flat: true }); box(g, 0, 0.13, 0, 0.2, 0.02, 0.14, "#8a5a32", 0.2, { flat: true }); }
	[[0, 0.16], [0.22, 0], [0, -0.16], [-0.22, 0]].forEach(([x, z], k) => { const g = group(`pnj${1038 + k}`); box(g, 0, 0.1, 0, 0.7, 0.2, 0.5, "#2c2e48", 0.2); box(g, 0, 0.4, 0, 0.36, 0.5, 0.3, k % 2 ? "#4a6cc0" : "#c84a40", 0.25); const m = S.part(new THREE.ConeGeometry(0.16, 0.3, 4), "#fff2a8", { flat: true }); m.position.set(x * 1.3, 0.78 - z * 1.2, 0.1); m.rotation.z = [Math.PI, -Math.PI / 2, 0, Math.PI / 2][k]; g.add(m); });
	{ const g = group("pit1"); ball(g, 0, 0.03, 0, 0.46, 0.03, 0.34, "#0c0c16", { flat: true }); for (let k = 0; k < 6; k++) { const a = k * 1.05; box(g, Math.cos(a) * 0.43, 0.04, Math.sin(a) * 0.31, 0.14, 0.05, 0.08, "#fff2a8", 0.2, { flat: true }); } }
	{ const g = group("pnj1043"); box(g, 0, 0.5, 0, 0.56, 1, 0.42, "#565b80", 0.14); box(g, 0, 0.06, 0, 0.74, 0.14, 0.54, "#3e4260", 0.2); box(g, 0, 1.0, 0, 0.7, 0.14, 0.5, "#3e4260", 0.2); } }
	// The lightning rod, planted : a stem of copper, its fork, a light
	{ const g = group("pnj1044"); ball(g, 0, 0.06, 0, 0.26, 0.08, 0.2, "#4a4454", { facets: true }); box(g, 0, 0.6, 0, 0.1, 1.1, 0.1, "#c08a50", 0.4); for (const s of [-1, 1]) { const f = box(g, s * 0.13, 1.1, 0, 0.08, 0.36, 0.08, "#e0a860", 0.4); f.rotation.z = -s * 0.5; } ball(g, 0, 1.24, 0, 0.11, 0.11, 0.1, "#fff2a8"); }
	// The roof of the tower : a socket of copper, the stairs up to it, the lift
	{ const g = group("pnj1045"); ball(g, 0, 0.05, 0, 0.4, 0.07, 0.3, "#2c2e48"); for (let k = 0; k < 10; k++) { const a = k * 0.6283; box(g, Math.cos(a) * 0.3, 0.12, Math.sin(a) * 0.22, 0.16, 0.14, 0.12, k % 2 ? "#e0a860" : "#b87a44", 0.3); } ball(g, 0, 0.13, 0, 0.16, 0.05, 0.12, "#12142c", { flat: true }); }
	{ const g = group("pnj1046"); for (let k = 0; k < 5; k++) box(g, 0, 0.12 + k * 0.2, 0.28 - k * 0.14, 0.82, 0.24 + k * 0.03, 0.2, k % 2 ? "#505e96" : "#5d6a9e", 0.12); for (const s of [-1, 1]) { box(g, s * 0.46, 0.56, 0, 0.1, 1.12, 0.6, "#b87a44", 0.2); ball(g, s * 0.46, 1.18, 0.1, 0.1, 0.1, 0.1, "#fff2a8"); } }
	{ const g = group("pnj1047"); box(g, 0, 0.08, 0, 0.86, 0.16, 0.66, "#505e96", 0.2); box(g, 0, 0.18, 0, 0.6, 0.04, 0.44, "#e0a860", 0.2, { flat: true }); for (const [x, z] of [[-0.38, -0.26], [0.38, -0.26], [-0.38, 0.26], [0.38, 0.26]]) box(g, x, 0.62, z, 0.07, 1.1, 0.07, "#b87a44", 0.3); box(g, 0, 1.18, 0, 0.86, 0.1, 0.62, "#4c588c", 0.2); ball(g, 0, 1.3, 0, 0.14, 0.12, 0.14, "#fff2a8"); }
	// The spark : its coil, the pillars (pushed : a column on a sled ; of slate), dark, lit, its lamp ; the charge : a slab, its coil
	{ const g = group("pnj1048"); box(g, 0, 0.1, 0, 0.64, 0.2, 0.5, "#2c2e48", 0.2); for (let k = 0; k < 5; k++) ball(g, 0, 0.28 + k * 0.13, 0, 0.25 - k * 0.015, 0.07, 0.2, k % 2 ? "#e0a860" : "#a8703f"); ball(g, 0, 0.98, 0, 0.16, 0.16, 0.15, "#fff2a8"); }
	for (const on of [0, 1]) { const g = group(`pnj${1049 + on}`); box(g, 0, 0.07, 0, 0.8, 0.14, 0.6, "#6a4630", 0.3); for (const s of [-1, 1]) box(g, s * 0.34, 0.05, 0, 0.1, 0.16, 0.66, "#3a2c28", 0.3); box(g, 0, 0.5, 0, 0.36, 0.72, 0.32, on ? "#d89c60" : "#a8703f", 0.24); for (const y of [0.3, 0.7]) box(g, 0, y, 0, 0.44, 0.08, 0.38, "#e0a860", 0.2); ball(g, 0, 0.94, 0, 0.17, 0.16, 0.15, on ? "#fff2a8" : "#5c6488"); }
	for (const on of [0, 1]) { const g = group(`pnj${1051 + on}`); box(g, 0, 0.06, 0, 0.74, 0.14, 0.54, "#3e4260", 0.2); box(g, 0, 0.46, 0, 0.5, 0.84, 0.4, on ? "#6a78ac" : "#565b80", 0.14); box(g, 0.02, 0.5, 0.21, 0.06, 0.4, 0.02, on ? "#fff2a8" : "#8f9cd0", 0.1, { flat: true }); ball(g, 0, 0.96, 0, 0.15, 0.13, 0.13, on ? "#fff2a8" : "#5c6488"); }
	{ const g = group("slab1"); box(g, 0, 0.03, 0, 0.88, 0.05, 0.86, "#7fb8c8", 0.12); box(g, 0, 0.06, 0, 0.72, 0.02, 0.7, "#a8dce4", 0.12, { flat: true }); box(g, -0.12, 0.075, 0.02, 0.1, 0.01, 0.46, "#dff6f8", 0.2, { flat: true }); }
	// The plate of the crates (Levels/puzzles/play/crates.miniska) : a square of worn stone where a crate goes, a groove around it
	{ const g = group("slab2"); box(g, 0, 0.02, 0, 0.86, 0.04, 0.86, "#8a7a64", 0.12); box(g, 0, 0.045, 0, 0.66, 0.02, 0.66, "#b4a284", 0.12, { flat: true }); box(g, 0, 0.058, 0, 0.3, 0.01, 0.3, "#d8c8a4", 0.2, { flat: true }); }
	for (const on of [0, 1]) { const g = group(`pnj${1054 + on}`); box(g, 0, 0.08, 0, 0.5, 0.16, 0.4, "#2c2e48", 0.2); box(g, 0, 0.34, 0, 0.12, 0.4, 0.12, "#565b80", 0.3); ball(g, 0, 0.74, 0, 0.28, 0.32, 0.24, on ? "#fff2a8" : "#5c6488"); for (const s of [-1, 1]) { const f = box(g, s * 0.2, 0.5, 0, 0.06, 0.3, 0.06, "#e0a860", 0.4); f.rotation.z = s * 0.5; } if (on) ball(g, 0, 0.74, 0.19, 0.14, 0.17, 0.06, "#ffffff", { flat: true }); }
	{ const g = group("pnj1056"); box(g, 0, 0.1, 0, 0.7, 0.2, 0.54, "#2c2e48", 0.2); for (let k = 0; k < 4; k++) ball(g, 0, 0.3 + k * 0.15, 0, 0.18 + k * 0.03, 0.08, 0.16 + k * 0.02, k % 2 ? "#a8dce4" : "#5fa08c"); ball(g, 0, 0.98, 0, 0.2, 0.18, 0.18, "#fff2a8"); }
	// The traps, by theme (the workshop, the tree, the forge, the cave), their states : asleep, about to spring, out ; and the ones that glide
	for (let k = 0; k < 3; k++) {
		// The ink : a blot, it bubbles, a spike of it
		const ink = group(`trap0_${k}`); ball(ink, 0, 0.03, 0, 0.36 + k * 0.03, 0.05, 0.26, "#4a3a6a", { flat: true }); if (k === 1) for (const [x, z] of [[-0.14, 0.04], [0.12, -0.04], [0.02, 0.1]]) ball(ink, x, 0.12, z, 0.1, 0.1, 0.1, "#7a62a8"); if (k === 2) for (const [x, h] of [[-0.2, 0.6], [0, 0.95], [0.2, 0.7]]) ball(ink, x, h / 2, 0.02, 0.13, h / 2, 0.12, "#5a4688");
		// The thorns : their buds, risen, out
		const thorns = group(`trap1_${k}`); ball(thorns, 0, 0.03, 0, 0.36, 0.05, 0.26, "#4a5a30", { flat: true }); [[-0.24, 0.02], [-0.08, 0.08], [0.08, -0.04], [0.24, 0.04]].forEach(([x, z], n) => { const h = [0.08, 0.26, 0.82 - (n % 2) * 0.16][k]; const t = ball(thorns, x, h / 2, z, k === 2 ? 0.085 : 0.07, h / 2, 0.07, k === 2 ? "#39324a" : "#6a8a3a"); t.rotation.z = (n - 1.5) * 0.12; });
		// The flames : a grate, it glows, a flame
		const fire = group(`trap2_${k}`); box(fire, 0, 0.02, 0, 0.72, 0.05, 0.52, "#33262a", 0.1); for (let n = -2; n <= 2; n++) box(fire, n * 0.13, 0.05, 0, 0.05, 0.03, 0.46, k ? "#f0a030" : "#5a4a48", 0.1, { flat: true }); if (k === 1) ball(fire, 0, 0.12, 0, 0.14, 0.1, 0.1, "#f0c830", { flat: true }); if (k === 2) { ball(fire, 0, 0.42, 0, 0.28, 0.44, 0.2, "#e0561e"); ball(fire, -0.16, 0.3, 0.06, 0.14, 0.32, 0.12, "#e8742c"); ball(fire, 0.02, 0.34, 0.16, 0.15, 0.28, 0.08, "#f8d050", { flat: true }); }
		// The jets : a hole, it drips, a jet
		const jet = group(`trap3_${k}`); ball(jet, 0, 0.03, 0, 0.34, 0.05, 0.25, "#6a8a94", { flat: true }); ball(jet, 0, 0.06, 0, 0.18, 0.04, 0.13, "#24405a", { flat: true }); if (k === 1) for (const x of [-0.08, 0.1]) ball(jet, x, 0.18, 0.02, 0.06, 0.09, 0.06, "#8fd0ec"); if (k === 2) { ball(jet, 0, 0.48, 0, 0.17, 0.5, 0.15, "#4fa4e8"); for (const s of [-1, 1]) ball(jet, s * 0.17, 0.82, 0, 0.15, 0.12, 0.12, "#8fd0ec"); ball(jet, 0, 0.98, 0, 0.16, 0.12, 0.13, "#d8f0fa"); }
	}
	// Gliding : a drop of ink, a ball of brambles, an ember, a bubble
	const drop0 = group("trap4_2"); ball(drop0, 0, 0.4, 0, 0.34, 0.36, 0.32, "#5a4688"); ball(drop0, 0, 0.76, 0, 0.13, 0.22, 0.12, "#5a4688"); ball(drop0, -0.12, 0.5, 0.28, 0.07, 0.09, 0.04, "#b8a8e0", { flat: true });
	const bramble = group("trap5_2"); ball(bramble, 0, 0.4, 0, 0.32, 0.32, 0.3, "#4a5a30", { facets: true }); for (let n = 0; n < 10; n++) { const a = n * 0.628; ball(bramble, Math.cos(a) * 0.34, 0.4 + Math.sin(a) * 0.34, 0.06, 0.06, 0.06, 0.06, "#39324a"); }
	const ember = group("trap6_2"); ball(ember, 0, 0.4, 0, 0.34, 0.34, 0.3, "#8a3c2c", { facets: true }); ball(ember, 0, 0.42, 0.22, 0.22, 0.22, 0.1, "#f0a030", { flat: true }); ball(ember, 0, 0.44, 0.3, 0.1, 0.1, 0.04, "#f8e080", { flat: true });
	const bubble = group("trap7_2"); ball(bubble, 0, 0.44, 0, 0.36, 0.36, 0.32, "#4fa4e8"); ball(bubble, -0.12, 0.58, 0.28, 0.1, 0.08, 0.04, "#e8f6fc", { flat: true }); ball(bubble, 0.14, 0.3, 0.28, 0.05, 0.05, 0.03, "#b8e0f6", { flat: true });
	const hollow = group("pnj920"); ball(hollow, 0, 0.5, -0.05, 0.62, 0.72, 0.36, BARK, { facets: true }); ball(hollow, 0, 0.34, 0.26, 0.26, 0.36, 0.1, "#1c1412", { flat: true }); ball(hollow, 0, 1.06, -0.1, 0.66, 0.34, 0.36, LEAF, { facets: true });
	hollow.scale.setScalar(0.82);
	// (A theme's own characters : with a theme, only they are drawn)
	const own = new Set(Object.keys(groups));
	if (theme.more) theme.more(d);
	S.ink(root);

	const views = [];
	const tile = (name, part, extra = {}) => views.push({ name, part, size: [144, 144], oblique: 0.8, supersample: 4, target: [0, 0], ink: 0.8, brush: 1, wash: 0.4, crop: [48, 48, 48, 48], period: 48, ...extra });
	["floor", "knot", "walltop"].forEach((name) => tile(`tile_${name}`, name));
	if (options.theme === "fleche") for (let k = 0; k < 10; k++) tile(`tile_t${k}`, `t${k}`, k < 5 ? {} : { target: [0, -0.5], shadows: 3 });
	for (let k = 0; k < 8; k++) tile(`tile_edge${k}`, `edge${k}`);
	for (let k = 0; k < 16; k++) tile(`tile_water${k}`, `water${k}`);
	tile("tile_wallface", "wallface", { target: [0, -0.5], shadows: 3 });
	tile("tile_log", "log", { target: [0, -0.1] });
	for (const name of ["up", "down", "mat"]) tile(`tile_${name}`, name);
	for (const name of ["spring", "mushroom"]) tile(`tile_${name}`, name, { target: [0, -0.12] });
	for (const name of Object.keys(groups).filter((n) => (options.theme ? !own.has(n) : n.startsWith("pnj") || n.startsWith("trap") || n.startsWith("pit") || n.startsWith("slab")))) views.push({ name, part: name, size: [72, 72], tile: 48, oblique: 0.8, supersample: 4, target: [0, -28 / 48 + 0.12], ink: 1.2, brush: 1 });
	return { root, views, pose(view) { for (const [name, g] of Object.entries(groups)) g.visible = name === view.part; } };
}
