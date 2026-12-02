// A crack in the paint of the world (Levels/crack.miniska, Sprites/Charsets/pnj1061.png : tools/assets/crack_sprite.py) : a patch of
// paint gone dry on the ground, its cracks, a flake curled up showing an older painting under it (a storm sky, a stroke of gold). A
// character of 72 px, its block at the bottom (the feet on the row 64), the colour key around.
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const g = new THREE.Group();
	root.add(g);
	const rand = S.random(61);
	const flat = (x, z, w, d, color, y, turn = 0) => { const m = S.part(new THREE.PlaneGeometry(w, d), color, { flat: true }); m.rotation.x = -Math.PI / 2; m.rotation.z = turn; m.position.set(x, y, z); m.userData.noInk = true; g.add(m); return m; };
	// The patch : plates of dry paint over the dark of its cracks, one corner of them gone : under it the older painting
	const PAINT = ["#dcc89a", "#e4d2a6", "#d4bf8e", "#e8d8b0"];
	const seam = S.blob(0.42, 0.006, 0.32, "#5a4a34", { flat: true });
	seam.position.set(0, 0.004, 0);
	g.add(seam);
	flat(0.13, -0.06, 0.3, 0.24, "#2c3e76", 0.01, 0.2);
	flat(0.12, -0.05, 0.26, 0.035, "#e8ba4a", 0.014, 0.55);
	flat(0.2, -0.12, 0.1, 0.07, "#4a62a8", 0.013, 0.2);
	for (let i = -2; i <= 2; i++) for (let j = -2; j <= 1; j++) {
		const x = i * 0.16 + (j % 2) * 0.06 + (rand() - 0.5) * 0.03, z = j * 0.13 + 0.06 + (rand() - 0.5) * 0.03;
		if (x * x / 0.17 + z * z / 0.1 > 1 || (x > 0.02 && z < 0.04)) continue;
		const plate = S.box(0.13, 0.014, 0.1, PAINT[(i + j + 8) % 4], 0.05, { flat: true });
		plate.position.set(x, 0.016, z);
		plate.rotation.y = rand() * Math.PI;
		g.add(plate);
	}
	// The flake, curled up from the edge of the hole
	const flake = S.box(0.2, 0.016, 0.16, "#ecdcb4", 0.1);
	flake.position.set(0.3, 0.1, -0.12);
	flake.rotation.z = 1.05;
	flake.rotation.y = -0.4;
	g.add(flake);
	// Dust of paint around
	for (let k = 0; k < 6; k++) {
		const bit = S.blob(0.02, 0.008, 0.015, PAINT[k % 4], { flat: true });
		bit.position.set(-0.4 + rand() * 0.8, 0.01, -0.35 + rand() * 0.7);
		g.add(bit);
	}
	S.ink(g);
	return {
		root,
		views: [{ name: "crack", part: "crack", size: [72, 72], tile: 48, oblique: 0.8, supersample: 4, target: [0, -0.3], ink: 1.2, brush: Number(options.brush ?? 1) }],
		pose() {},
	};
}
