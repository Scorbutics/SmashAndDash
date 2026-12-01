// The floor of a room of the tower of the storms (17 x 13 blocks), one design : rings of slabs, circles of runes and of copper, channels where the
// power of the storm runs to the middle. Two pictures : the floor, and its light alone (Graphic/TowerLight makes it pulse). tools/assets/tower3d.sh
export function build(THREE, S) {
	const root = new THREE.Group();
	const groups = {};
	const group = (name) => { const g = new THREE.Group(); groups[name] = g; root.add(g); return g; };
	const rand = S.random(37);
	const SLATE = ["#46538a", "#3d497e", "#505e96", "#424e84"], JOINT = "#1d2350", COPPER = "#a86c3c", BRIGHT = "#d89c60", LIGHT = "#ffe98a", GROOVE = "#151a40";
	const floor = group("floor"), glow = group("glow");
	const flat = (g, geometry, color, y) => { const m = S.part(geometry, color, { flat: true }); m.rotation.x = -Math.PI / 2; m.position.y = y; m.userData.noInk = true; g.add(m); return m; };
	const bar = (g, w, d, x, z, turn, color, y) => { const m = flat(g, new THREE.PlaneGeometry(w, d), color, y); m.position.x = x; m.position.z = z; m.rotation.z = turn; return m; };
	const ring = (g, r0, r1, color, y, from = 0, len = Math.PI * 2) => flat(g, new THREE.RingGeometry(r0, r1, 96, 1, from, len), color, y);
	flat(floor, new THREE.PlaneGeometry(40, 40), JOINT, 0);
	// The slabs : rings of them, wider as they go out, worn each its own way
	const radii = [0, 0.95, 2.1, 3.15, 4.4, 5.6, 7.0, 8.4, 10, 11.8, 14];
	for (let k = 0; k + 1 < radii.length; k++) {
		const r0 = radii[k], r1 = radii[k + 1], n = k === 0 ? 1 : Math.round(5 + k * 3.4);
		for (let i = 0; i < n; i++) {
			const w = (0.5 + rand() * 0.5), gap = 0.035 / Math.max(r1, 0.6), a0 = (i / n) * Math.PI * 2 + k * 0.41 + gap, len = Math.PI * 2 / n - gap * 2;
			flat(floor, new THREE.RingGeometry(r0 + (k ? 0.03 : 0), r1 - 0.03, 18, 1, a0, len), SLATE[Math.floor(rand() * 4)], 0.004);
			// (A chip, a vein)
			if (k > 2 && w > 0.82) { const a = a0 + len * rand(), r = r0 + (r1 - r0) * rand(); bar(floor, 0.04, 0.35 + rand() * 0.5, Math.cos(a) * r, -Math.sin(a) * r, rand() * 3, "#2b3468", 0.006); }
		}
	}
	// The channels : eight to the middle, four wide and bent, four thin ; a groove, its edges of copper, its light
	const path = (points, width, main) => { for (let i = 0; i + 1 < points.length; i++) { const [x0, z0] = points[i], [x1, z1] = points[i + 1], dx = x1 - x0, dz = z1 - z0, l = Math.hypot(dx, dz) + width, t = -Math.atan2(dz, dx); const at = [(x0 + x1) / 2, (z0 + z1) / 2]; bar(floor, l, width + 0.16, ...at, t, main ? COPPER : "#6a4630", 0.008); bar(floor, l, width, ...at, t, GROOVE, 0.01); bar(floor, l, width * 0.34, ...at, t, "#8c8452", 0.012); bar(glow, l, width * 0.5, ...at, t, LIGHT, 0.012); } };
	for (const [sx, sz] of [[1, 1], [1, -1], [-1, 1], [-1, -1]]) {
		path([[sx * 3.0, sz * 1.98], [sx * 3.7, sz * 2.4], [sx * 3.7, sz * 4.4], [sx * 6.2, sz * 6.1], [sx * 9, sz * 6.1]], 0.2, true);
		path([[sx * 5.2, sz * 1.2], [sx * 6.5, sz * 2.4], [sx * 6.5, sz * 4.6], [sx * 8.4, sz * 4.6]], 0.11, false);
	}
	path([[3.68, 0], [9, 0]], 0.2, true); path([[-3.68, 0], [-9, 0]], 0.2, true); path([[0, 3.68], [0, 9]], 0.2, true); path([[0, -3.68], [0, -9]], 0.2, true);
	// The circles : copper, the runes between two of them, the eye in the middle
	for (const [r, w] of [[2.62, 0.09], [3.5, 0.06], [6.55, 0.07]]) { ring(floor, r - w - 0.03, r + w + 0.03, JOINT, 0.013); ring(floor, r - w, r + w, r > 3 ? COPPER : BRIGHT, 0.014); }
	ring(floor, 2.72, 3.42, "#353f74", 0.0135);
	const signs = [[[0, 0, 0.5, 0], [0.12, 0.1, 0.24, 0.7]], [[-0.08, 0, 0.46, 0.12], [0.08, 0, 0.46, -0.12]], [[0, 0, 0.5, 0], [0, 0.14, 0.22, 1.57]], [[-0.1, 0, 0.34, 0], [0.02, 0, 0.5, 0], [0.14, 0, 0.34, 0]], [[0, 0, 0.5, 0.3], [0, 0, 0.5, -0.3]], [[0, -0.05, 0.42, 0], [0.1, 0.12, 0.2, -0.8], [-0.1, 0.12, 0.2, 0.8]]];
	for (let i = 0; i < 20; i++) {
		const a = (i / 20) * Math.PI * 2, cx = Math.cos(a) * 3.07, cz = Math.sin(a) * 3.07, turn = -a - Math.PI / 2;
		for (const [x, z, l, t] of signs[(i * 7) % 6]) { const px = cx + x * Math.cos(turn) + z * Math.sin(turn), pz = cz - x * Math.sin(turn) + z * Math.cos(turn); bar(floor, 0.075, l, px, pz, turn + t, i % 5 === 0 ? "#b8ac70" : "#8f9cd0", 0.016); if (i % 5 === 0) bar(glow, 0.085, l, px, pz, turn + t, LIGHT, 0.016); }
	}
	ring(floor, 0, 1.5, "#2a3268", 0.015); ring(floor, 1.36, 1.5, BRIGHT, 0.017); ring(floor, 0.5, 0.62, COPPER, 0.017); ring(glow, 1.42, 1.5, LIGHT, 0.017);
	[-0.36, -0.18, 0, 0.18, 0.36].forEach((x, k) => { bar(floor, 0.09, 0.95 - Math.abs(x) * 0.7, x, 0, (k - 2) * 0.07, k === 4 ? "#d8cc80" : "#8f9cd0", 0.018); if (k === 4) bar(glow, 0.1, 0.95 - Math.abs(x) * 0.7, x, 0, (k - 2) * 0.07, LIGHT, 0.018); });
	// The sockets of copper where the channels bend
	for (const [sx, sz] of [[1, 1], [1, -1], [-1, 1], [-1, -1]]) for (const [x, z, r] of [[3.7, 2.4, 0.3], [3.7, 4.4, 0.3], [6.5, 2.4, 0.2]]) { const at = (g, m) => { m.position.x = sx * x; m.position.z = sz * z; }; at(floor, ring(floor, 0, r, COPPER, 0.018)); at(floor, ring(floor, 0, r * 0.62, GROOVE, 0.019)); at(floor, ring(floor, 0, r * 0.3, "#b8ac70", 0.02)); at(glow, ring(glow, 0, r * 0.4, LIGHT, 0.02)); }
	S.ink(root);
	const views = ["floor", "glow"].map((name) => ({ name: `floor_${name}`, part: name, size: [816, 624], tile: 48, oblique: 0.8, supersample: 2, target: [0, 0], ink: 1, brush: 1, wash: name === "floor" ? 0.5 : 0 }));
	return { root, views, pose(view) { for (const [name, g] of Object.entries(groups)) g.visible = name === view.part; } };
}
