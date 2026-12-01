// The crown of the tower of the storms (its roof : World/Roof, Graphic/RoofView), seen as the map is : a round of slate, its runes and its copper,
// a broken parapet, four forks of copper, and the shaft that falls away under it. Two pictures, the same size : behind the characters (the
// shaft, the floor, the back of the parapet), in front of them (the front of it). tools/assets/tower3d.sh
export function build(THREE, S) {
	const root = new THREE.Group();
	const groups = {};
	const group = (name) => { const g = new THREE.Group(); groups[name] = g; root.add(g); return g; };
	const put = (g, m, x, y, z, ry = 0) => { m.position.set(x, y, z); m.rotation.y = ry; g.add(m); return m; };
	const rand = S.random(91);
	const SLATE = ["#5d6a9e", "#4c588c", "#6a78ac", "#54608f"], DARK = "#262c5c", COPPER = "#b87a44", BRIGHT = "#e8b070", LIGHT = "#fff2a8", VERDIGRIS = "#5fa08c";
	const R = 6.1, back = group("back"), front = group("front");
	const flat = (g, geometry, color, y) => { const m = S.part(geometry, color, { flat: true }); m.rotation.x = -Math.PI / 2; m.position.y = y; m.userData.noInk = true; g.add(m); return m; };

	// The shaft : courses of blocks, narrower as they go down (how far it is), darker, its bands of copper, its windows
	for (let k = 0; k < 22; k++) {
		const r = (R + 0.1) * (1 - 0.021 * k), y = -0.45 - k * 0.62, n = 26;
		for (let i = 0; i < n; i++) {
			const a = ((i + (k % 2) * 0.5) / n) * Math.PI; // (The front half only)
			const tone = k % 6 === 5 ? COPPER : SLATE[Math.floor(rand() * 4)];
			const b = S.box(Math.PI * r / n * 1.02, 0.62, 0.5, tone, 0.07, { steps: 3 });
			put(back, b, Math.cos(a) * r, y, Math.sin(a) * r, Math.PI / 2 - a);
		}
		if (k % 6 === 2) for (const a of [0.28, 0.5, 0.72]) { const t = a * Math.PI; put(back, S.box(0.5, 0.95, 0.2, "#12142c", 0.25, { flat: true }), Math.cos(t) * (r + 0.22), y - 0.2, Math.sin(t) * (r + 0.22), Math.PI / 2 - t); put(back, S.box(0.22, 0.5, 0.1, k > 8 ? "#5a5440" : LIGHT, 0.25, { flat: true }), Math.cos(t) * (r + 0.34), y - 0.3, Math.sin(t) * (r + 0.34), Math.PI / 2 - t); }
	}
	// The floor : slabs in rings, the great rune of five strokes in the middle, cables to the forks
	put(back, S.part(new THREE.CylinderGeometry(R, R, 0.5, 64), DARK), 0, -0.26, 0);
	for (let ring = 0; ring < 6; ring++) {
		const r0 = ring === 0 ? 0 : 0.55 + (ring - 1) * 1.08, r1 = 0.55 + ring * 1.08, n = ring === 0 ? 1 : 6 + ring * 5;
		for (let i = 0; i < n; i++) {
			const gap = 0.05 / r1, a0 = (i / n) * Math.PI * 2 + gap + ring * 0.3, len = (Math.PI * 2) / n - gap * 2;
			const tone = SLATE[Math.floor(rand() * 4)];
			if (rand() < 0.04 && ring > 2) continue; // (A slab that is gone)
			flat(back, new THREE.RingGeometry(r0 + (ring ? 0.035 : 0), r1 - 0.035, 14, 1, a0, len), tone, 0.005);
		}
	}
	for (const [r, w] of [[2.18, 0.07], [2.42, 0.035], [4.9, 0.09]]) flat(back, new THREE.RingGeometry(r - w, r + w, 72), COPPER, 0.012);
	for (let i = 0; i < 24; i++) { const a = (i / 24) * Math.PI * 2; const m = flat(back, new THREE.PlaneGeometry(0.07, i % 3 ? 0.16 : 0.3), LIGHT, 0.016); m.position.x = Math.cos(a) * 2.3; m.position.z = Math.sin(a) * 2.3; m.rotation.z = -a + Math.PI / 2; }
	[-0.9, -0.45, 0, 0.45, 0.9].forEach((x, k) => { const m = flat(back, new THREE.PlaneGeometry(0.2, 2.1 - Math.abs(x) * 0.5), k === 4 ? LIGHT : "#8f9cd0", 0.018); m.position.x = x; m.rotation.z = (k - 2) * 0.07; });
	// (Cracks)
	for (let i = 0; i < 9; i++) { let a = rand() * 6.28, r = 2.8 + rand() * 1.6, x = Math.cos(a) * r, z = Math.sin(a) * r; for (let k = 0; k < 4; k++) { const m = flat(back, new THREE.PlaneGeometry(0.05, 0.5), "#1c2148", 0.02); m.position.x = x; m.position.z = z; m.rotation.z = -a; x += Math.sin(a) * 0.42; z += Math.cos(a) * 0.42; a += (rand() - 0.5) * 1.4; } }
	// The forks : four, on the diagonals, their coil, their cable on the floor
	const forks = [0.16, 0.84, 1.14, 1.86];
	for (const t of forks) {
		const a = t * Math.PI, x = Math.cos(a) * 5.15, z = Math.sin(a) * 5.15, g = z > 1 ? front : back;
		put(g, S.box(1.1, 0.5, 1.0, DARK, 0.14), x, 0.25, z); put(g, S.part(new THREE.CylinderGeometry(0.13, 0.24, 3.0, 10), COPPER), x, 1.9, z);
		for (let k = 0; k < 5; k++) put(g, S.part(new THREE.TorusGeometry(0.3 - k * 0.02, 0.085, 8, 18), k % 2 ? BRIGHT : COPPER), x, 0.85 + k * 0.26, z).rotation.x = Math.PI / 2;
		for (const s of [-1, 1]) { const f = put(g, S.part(new THREE.CylinderGeometry(0.05, 0.1, 1.3, 8), BRIGHT), x + s * 0.34, 3.7, z); f.rotation.z = -s * 0.42; }
		put(g, S.blob(0.2, 0.2, 0.2, LIGHT), x, 3.5, z);
		for (let k = 0; k < 9; k++) { const u = 1 - k / 9 * 0.48, m = flat(back, new THREE.PlaneGeometry(0.5, 0.11), k % 3 ? "#3a2c28" : VERDIGRIS, 0.022); m.position.x = x * u; m.position.z = z * u; m.rotation.z = -Math.atan2(z, x); }
	}
	// The parapet : merlons of slate, some broken, some gone, a plate of copper and a rune on the sound ones
	const N = 30;
	for (let i = 0; i < N; i++) {
		const a = (i / N) * Math.PI * 2, x = Math.cos(a) * (R - 0.32), z = Math.sin(a) * (R - 0.32), g = z > 1.6 ? front : back;
		const fork = forks.some((t) => Math.abs(Math.atan2(Math.sin(a - t * Math.PI), Math.cos(a - t * Math.PI))) < 0.13);
		const fate = rand(), turn = Math.PI / 2 - a;
		put(g, S.box(1.22, 0.34, 0.66, SLATE[i % 4], 0.1), x, 0.17, z, turn);
		if (fork) continue;
		if (fate < 0.15) { put(g, S.blob(0.28, 0.16, 0.22, SLATE[(i + 1) % 4], { facets: true }), x * 0.93, 0.16, z * 0.93); continue; }
		const h = fate < 0.4 ? 0.45 + rand() * 0.35 : 1.05;
		const m = put(g, S.box(0.94, h, 0.56, SLATE[(i + 2) % 4], 0.12), x, 0.32 + h / 2, z, turn); m.rotation.z = (rand() - 0.5) * (h < 1 ? 0.22 : 0.05);
		if (h > 1) { put(g, S.box(1.04, 0.16, 0.66, i % 2 ? COPPER : DARK, 0.1), x, 0.32 + h, z, turn); put(g, S.box(0.1, 0.46, 0.06, i % 5 === 0 ? LIGHT : "#8f9cd0", 0.2, { flat: true }), x - Math.cos(a) * 0.3, 0.86, z - Math.sin(a) * 0.3, turn); }
	}
	// A beam of the roof that was, fallen ; the hatch
	const beam = put(back, S.box(0.24, 0.24, 3.4, "#4a3a3a", 0.12), -3.0, 0.16, -2.2, 0.9); beam.rotation.z = 0.05; put(back, S.box(0.3, 0.3, 0.3, COPPER, 0.1), -4.0, 0.2, -3.0, 0.9);
	put(back, S.box(1.3, 0.12, 1.1, DARK, 0.1), 0, 0.04, 3.75); put(back, S.box(1.0, 0.06, 0.82, "#0c0e20", 0.1, { flat: true }), 0, 0.12, 3.75); for (let k = 0; k < 3; k++) put(back, S.box(0.92, 0.05, 0.16, ["#6a78ac", "#4c588c", "#333c6c"][k], 0.1, { flat: true }), 0, 0.16, 4.02 - k * 0.24);
	S.ink(root);
	const views = ["back", "front"].map((name) => ({ name: `roof_${name}`, part: name, size: [816, 1200], tile: 48, oblique: 0.8, supersample: 2, target: [0, 4.9], ink: 1.5, brush: 1, shadows: name === "back" ? 3 : 0 }));
	return { root, views, pose(view) { for (const [name, g] of Object.entries(groups)) g.visible = name === view.part; } };
}
