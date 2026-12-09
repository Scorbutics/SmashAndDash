// The ink pots lying on the ground (Sprites/Charsets/pnj900.png : an item to find, Levels/item.miniska ; pnj11.png : an ink pot),
// the same picture in every frame of their sheet (tools/assets/charsets3d.sh pnj900 pnj11). Option "ball" : "item" (a pot leaning
// on its side, its cork, a drop of ink spilt, a gold label) or "plain" (smaller, standing). (The Kanto pack draws balls :
// packs/kanto/tools/items_ball.js)
export function build(THREE, S, options = {}) {
	const item = (options.ball ?? "item") === "item";
	const C = { glass: "#3a4e6e", ink: "#1e2436", cork: "#b88a58", label: item ? "#e8c050" : "#f2e8d0", band: "#7a5a38" };
	const root = new THREE.Group();
	const pot = new THREE.Group();
	root.add(pot);
	const k = item ? 1 : 0.78;
	// The pot : a squat jar of dark glass, its shoulders, its neck, its cork
	const body = S.part(new THREE.CylinderGeometry(0.2 * k, 0.22 * k, 0.26 * k, 24), C.glass);
	body.position.y = 0.13 * k;
	pot.add(body);
	const shoulder = S.part(new THREE.SphereGeometry(0.2 * k, 24, 12, 0, Math.PI * 2, 0, Math.PI / 2), C.glass);
	shoulder.scale.y = 0.45;
	shoulder.position.y = 0.26 * k;
	pot.add(shoulder);
	const neck = S.part(new THREE.CylinderGeometry(0.08 * k, 0.09 * k, 0.07 * k, 16), C.glass);
	neck.position.y = 0.34 * k;
	pot.add(neck);
	const cork = S.part(new THREE.CylinderGeometry(0.075 * k, 0.065 * k, 0.08 * k, 14), C.cork);
	cork.position.y = 0.41 * k;
	pot.add(cork);
	// Its label, a band of string under the neck
	const label = S.box(0.24 * k, 0.12 * k, 0.01, C.label, 0.2, { flat: true });
	label.position.set(0, 0.13 * k, 0.215 * k);
	label.userData.noInk = true;
	pot.add(label);
	const band = S.part(new THREE.TorusGeometry(0.09 * k, 0.012, 6, 18), C.band);
	band.rotation.x = Math.PI / 2;
	band.position.y = 0.31 * k;
	pot.add(band);
	if (item) {
		// Leaning on its side, a drop spilt from it
		pot.rotation.z = -1.2;
		pot.position.set(0.05, 0.2, 0);
		const drop = S.blob(0.14, 0.012, 0.1, C.ink, { flat: true });
		drop.position.set(0.3, 0.01, 0.05);
		drop.userData.noInk = true;
		root.add(drop);
	}
	S.ink(root);

	// One frame, looked at as the characters are (style.sheetViews : its feet on the row 66)
	const [frame] = S.sheetViews(44, 1);
	return {
		root,
		views: [{ ...frame, name: "frame", ink: 1.25, brush: Number(options.brush ?? 1) }],
		pose() {},
	};
}
