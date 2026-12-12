// The doors of the dungeons outside (Graphic/GUI/Landmarks), in the projection of the map : what their scenes share. The base's :
// landmarks.js ; a pack's : packs/<pack>/tools/render3d/scenes/landmark_<kind>.js, its masterpiece (the view "landmark_<kind>", 10 x 11
// blocks, Menu/landmarks/<kind>.png) and the door of its small dungeons ("petit_<kind>", 5 x 6 blocks, Menu/landmarks/<kind>_petit.png),
// rendered into the pack by tools/assets/dungeon3d.sh
export const BIG = { size: [480, 528], tile: 48, oblique: 0.8, supersample: 3, target: [0, -5.3], ink: 1.6, brush: 1 };
export const SMALL = { size: [240, 288], tile: 48, oblique: 0.8, supersample: 3, target: [0, -2.5], ink: 1.4, brush: 1 };

// The groups of a scene (one a view), put, the hollow on the foot of a masterpiece ; scene(views) : what build returns, inked
export function kit(THREE, S) {
	const root = new THREE.Group();
	const groups = {};
	const group = (name) => { const g = new THREE.Group(); groups[name] = g; root.add(g); return g; };
	const put = (g, m, x, y, z) => { m.position.set(x, y, z); g.add(m); return m; };
	const hollow = (g, rim, glow) => { put(g, S.blob(0.82, 1.1, 0.2, rim), 0, 0.94, -0.12); put(g, S.blob(0.6, 0.93, 0.16, "#1c1412", { flat: true }), 0, 0.82, 0.06); if (glow) put(g, S.blob(0.36, 0.18, 0.06, glow, { flat: true }), 0, 0.42, 0.2); };
	const scene = (views) => { S.ink(root); return { root, views, pose(view) { for (const [name, g] of Object.entries(groups)) g.visible = name === view.part; } }; };
	return { root, groups, group, put, hollow, scene };
}
