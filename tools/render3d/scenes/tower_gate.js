// The tower of the storms outside (Graphic/GUI/Landmarks), as its crown is (tower_roof.js) : its shaft, its bands of copper, its lit windows, its
// crown and its forks high up ; its gate, the five strokes over it. Its plaza on the ground apart, flat. tools/assets/tower3d.sh
export function build(THREE, S) {
	const root = new THREE.Group();
	const groups = {};
	const group = (name) => { const g = new THREE.Group(); groups[name] = g; root.add(g); return g; };
	const put = (g, m, x, y, z, ry = 0) => { m.position.set(x, y, z); m.rotation.y = ry; g.add(m); return m; };
	const rand = S.random(91);
	const SLATE = ["#5d6a9e", "#4c588c", "#6a78ac", "#54608f"], DARK = "#262c5c", COPPER = "#b87a44", BRIGHT = "#e8b070", LIGHT = "#fff2a8", DIM = "#8f9cd0";
	const t = group("tower"), ground = group("ground");
	const Z = -3.2, R = 3.3, H = 13.2;
	// The foot : rocks the tower grew from, then its courses, a little narrower as they go up
	for (let i = 0; i < 15; i++) { const a = i / 14 * Math.PI, r = R + 0.35 + rand() * 0.3, s = 0.45 + rand() * 0.5; if (Math.abs(Math.cos(a)) < 0.34) continue; put(t, S.blob(s, s * 0.8, s * 0.7, SLATE[i % 4], { facets: true }), Math.cos(a) * r, s * 0.35, Z + Math.sin(a) * r); }
	const rows = 27;
	for (let k = 0; k < rows; k++) {
		const r = R * (1 - 0.0065 * k), y = 0.25 + k * 0.48, n = 22, band = k % 7 === 6;
		for (let i = 0; i < n; i++) {
			const a = ((i + (k % 2) * 0.5) / n) * Math.PI;
			if (k < 6 && Math.abs(Math.cos(a)) < 0.30) continue; // (The gate)
			put(t, S.box(Math.PI * r / n * 1.04, 0.48, 0.5, band ? (i % 3 ? COPPER : "#a06a3a") : SLATE[Math.floor(rand() * 4)], 0.06, { steps: 3 }), Math.cos(a) * r, y, Z + Math.sin(a) * r, Math.PI / 2 - a);
		}
		if (k === 9 || k === 16 || k === 22) for (const u of [0.26, 0.5, 0.74]) { if (k === 9 && u === 0.5) continue; const a = u * Math.PI, w = (m, x) => put(t, m, Math.cos(a) * (r + x), y, Z + Math.sin(a) * (r + x), Math.PI / 2 - a); w(S.box(0.62, 1.1, 0.2, "#12142c", 0.2, { flat: true }), 0.2); w(S.box(0.28, 0.62, 0.1, LIGHT, 0.2, { flat: true }), 0.33); }
	}
	put(t, S.part(new THREE.CylinderGeometry(R * 0.82, R * 0.98, H - 0.3, 30), DARK), 0, (H - 0.3) / 2, Z - 0.35);
	// Cables that come down from the forks, along the shaft
	for (const u of [0.18, 0.82]) { const a = u * Math.PI; for (let k = 0; k < 24; k++) { const r = R * (1 - 0.0065 * k) + 0.3; put(t, S.box(0.14, 0.56, 0.14, k % 4 ? "#3a2c28" : "#5fa08c", 0.2), Math.cos(a) * r, 0.5 + k * 0.52, Z + Math.sin(a) * r, Math.PI / 2 - a); } }
	// The crown : its ledge, its merlons (some broken), its forks
	const C = R * 0.94;
	for (let i = 0; i < 24; i++) { const a = i / 24 * Math.PI * 2; put(t, S.box(0.95, 0.5, 0.7, SLATE[i % 4], 0.08), Math.cos(a) * C, H + 0.05, Z + Math.sin(a) * C, Math.PI / 2 - a); const fate = rand(); if (fate < 0.16) continue; const h = fate < 0.4 ? 0.4 : 0.9; put(t, S.box(0.6, h, 0.5, SLATE[(i + 2) % 4], 0.1), Math.cos(a) * C, H + 0.3 + h / 2, Z + Math.sin(a) * C, Math.PI / 2 - a); if (h > 0.8) put(t, S.box(0.7, 0.14, 0.58, i % 2 ? COPPER : DARK, 0.1), Math.cos(a) * C, H + 1.2, Z + Math.sin(a) * C, Math.PI / 2 - a); }
	for (const [x, z, s] of [[-1.9, -1.8, 0.9], [1.9, -1.8, 0.9], [-2.2, 1.5, 1], [2.2, 1.5, 1]]) { const at = (m, dx, dy) => put(t, m, x + dx, H + 0.4 + dy * s, Z + z * 0.8); at(S.part(new THREE.CylinderGeometry(0.09, 0.17, 2.4 * s, 10), COPPER), 0, 1.3); for (let k = 0; k < 4; k++) at(S.part(new THREE.TorusGeometry(0.22, 0.07, 8, 16), k % 2 ? BRIGHT : COPPER), 0, 0.6 + k * 0.22).rotation.x = Math.PI / 2; for (const d of [-1, 1]) at(S.part(new THREE.CylinderGeometry(0.04, 0.08, 1, 8), BRIGHT), d * 0.26, 2.75).rotation.z = -d * 0.42; at(S.blob(0.17, 0.17, 0.15, LIGHT), 0, 2.55); }
	// The gate : its frame of copper, its leaves, the socle of the Prism, the five strokes over it
	const f = Z + R + 0.12;
	put(t, S.box(2.1, 2.9, 0.3, "#12142c", 0.1, { flat: true }), 0, 1.45, f - 0.1);
	for (const s of [-1, 1]) { put(t, S.box(0.4, 3.0, 0.5, SLATE[0], 0.08), s * 1.12, 1.5, f + 0.1); put(t, S.box(0.46, 0.2, 0.56, COPPER, 0.08), s * 1.12, 0.5, f + 0.1); put(t, S.box(0.46, 0.2, 0.56, COPPER, 0.08), s * 1.12, 2.3, f + 0.1); put(t, S.box(0.09, 0.8, 0.05, DIM, 0.2, { flat: true }), s * 1.12, 1.4, f + 0.38); }
	for (const s of [-1, 1]) { put(t, S.box(0.82, 2.5, 0.16, "#343c74", 0.06), s * 0.42, 1.25, f + 0.04); for (const y of [0.5, 1.25, 2.0]) put(t, S.box(0.8, 0.1, 0.2, COPPER, 0.06), s * 0.42, y, f + 0.06); }
	put(t, S.box(0.34, 0.34, 0.2, BRIGHT, 0.05), 0, 1.25, f + 0.18).rotation.z = Math.PI / 4; put(t, S.box(0.16, 0.16, 0.12, "#12142c", 0.05, { flat: true }), 0, 1.25, f + 0.3).rotation.z = Math.PI / 4;
	put(t, S.box(2.9, 0.62, 0.62, SLATE[2], 0.08), 0, 3.2, f + 0.1); put(t, S.box(3.1, 0.18, 0.7, COPPER, 0.08), 0, 3.55, f + 0.1);
	[-0.6, -0.3, 0, 0.3, 0.6].forEach((x, k) => { const m = put(t, S.box(0.1, 0.44, 0.05, k === 4 ? LIGHT : DIM, 0.2, { flat: true }), x, 3.18, f + 0.44); m.rotation.z = (2 - k) * 0.07; });
	for (let k = 0; k < 2; k++) put(t, S.box(2.7 + k * 0.6, 0.18, 0.5, SLATE[k + 1], 0.06), 0, 0.2 - k * 0.14, f + 0.4 + k * 0.34);
	// Two stones of runes beside the way
	for (const s of [-1, 1]) { put(t, S.box(0.7, 1.7, 0.5, SLATE[1], 0.16), s * 2.75, 0.85, f + 0.5).rotation.z = s * 0.05; put(t, S.box(0.76, 0.16, 0.56, COPPER, 0.08), s * 2.75, 1.5, f + 0.5); put(t, S.box(0.1, 0.8, 0.05, s > 0 ? LIGHT : DIM, 0.2, { flat: true }), s * 2.75, 0.85, f + 0.78); }
	// The plaza : rings of slabs around the foot, worn, the grass through them ; a channel of copper to the gate
	const flat = (geometry, color, y) => { const m = S.part(geometry, color, { flat: true }); m.rotation.x = -Math.PI / 2; m.position.set(0, y, Z); m.userData.noInk = true; ground.add(m); return m; };
	const pr = S.random(17);
	for (let k = 0; k < 5; k++) { const r0 = 3.2 + k * 0.85, r1 = r0 + 0.85, n = 16 + k * 4; for (let i = 0; i < n; i++) { if (pr() < [0.02, 0.04, 0.12, 0.34, 0.62][k]) continue; const gap = 0.03 / r1, a = i / n * Math.PI * 2 + k * 0.2; flat(new THREE.RingGeometry(r0 + 0.02, r1 - 0.05, 12, 1, a + gap, Math.PI * 2 / n - gap * 2), "#232a5a", 0.002); flat(new THREE.RingGeometry(r0 + 0.05, r1 - 0.08, 12, 1, a + gap * 2, Math.PI * 2 / n - gap * 4), SLATE[Math.floor(pr() * 4)], 0.004); } }
	flat(new THREE.RingGeometry(4.86, 4.96, 80), COPPER, 0.008);
	for (const [w, c, y] of [[0.36, "#a06a3a", 0.01], [0.2, "#151a40", 0.012], [0.08, "#d8cc80", 0.014]]) { const m = flat(new THREE.PlaneGeometry(w, 4.6), c, y); m.position.z = Z + 5.7; }
	S.ink(root);
	const views = [{ name: "gate_tower", part: "tower", size: [528, 936], tile: 48, oblique: 0.8, supersample: 2, target: [0, -8.75], ink: 1.5, brush: 1, shadows: 3 },
		{ name: "gate_ground", part: "ground", size: [816, 860], tile: 48, oblique: 0.8, supersample: 2, target: [0, -1.85], ink: 1.2, brush: 1 }];
	return { root, views, pose(view) { for (const [name, g] of Object.entries(groups)) g.visible = name === view.part; } };
}
