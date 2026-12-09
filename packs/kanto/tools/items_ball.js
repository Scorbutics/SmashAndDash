// The Kanto pack's balls on the ground (its Sprites/Charsets/pnj11.png, pnj900.png), the scene tools/render3d/scenes/items.js was
// before the base drew ink pots : copied there to render them again (tools/assets/charsets3d.sh pnj900 pnj11).
// The balls lying on the ground (Sprites/Charsets/pnj900.png : an item to find, Levels/item.miniska ; pnj11.png : a ball),
// the same picture in every frame of their sheet (tools/assets/charsets3d.sh pnj900 pnj11). Option "ball" : "item" (a
// round ball leaning, its red dome, gold button) or "plain" (smaller, seen straight)
export function build(THREE, S, options = {}) {
	const P = S.PAL;
	const item = (options.ball ?? "item") === "item";
	const root = new THREE.Group();
	const ball = new THREE.Group();
	root.add(ball);
	const radius = item ? 0.27 : 0.2;
	const half = (from, length, color) => S.part(new THREE.SphereGeometry(radius, 28, 14, 0, Math.PI * 2, from, length), color);
	ball.add(half(0, Math.PI / 2, P.red), half(Math.PI / 2, Math.PI / 2, P.white));
	const band = S.part(new THREE.CylinderGeometry(radius * 1.05, radius * 1.05, radius * 0.24, 28, 1, true), P.black, { flat: true });
	band.userData.noInk = true;
	ball.add(band);
	for (const [r, depth, color] of [[0.36, 0.22, P.black], [0.23, 0.3, item ? P.yellow : P.white]]) {
		const button = S.part(new THREE.CylinderGeometry(radius * r, radius * r, radius * depth, 18), color, { flat: true });
		button.rotation.x = Math.PI / 2;
		button.position.z = radius * (0.98 + depth / 3);
		button.userData.noInk = true;
		ball.add(button);
	}
	ball.position.y = radius;
	ball.rotation.set(-0.1, item ? 0.3 : 0, item ? -0.14 : 0);
	S.ink(root);

	// One frame, looked at as the characters are (style.sheetViews : its feet on the row 66)
	const [frame] = S.sheetViews(44, 1);
	return {
		root,
		views: [{ ...frame, name: "frame", ink: 1.25, brush: Number(options.brush ?? 1) }],
		pose() {},
	};
}
