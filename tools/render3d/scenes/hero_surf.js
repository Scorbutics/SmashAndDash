// The hero surfing (Sprites/Charsets/1000.png, Levels/surf.miniska) : the hero of hero.js sitting on a water Pokemon, a
// round blue mount in the manner of Cube World (its head in front, its big eyes, a fin on its back, a curled tail), the
// ripples of the water around it. The layout of the character sheets : 6 columns (0 to 2 bobbing on the water), 8 rows
import { build as buildHero } from "./hero.js";

export function build(THREE, S, options = {}) {
	const P = S.PAL;
	const hero = buildHero(THREE, S, options);
	const { body, head, hips, feet, hands } = hero.parts;
	const root = new THREE.Group();
	// The hero, its legs in the mount, sitting on its back
	const rider = hero.root;
	hips.visible = false;
	for (const foot of feet) foot.visible = false;
	root.add(rider);

	const mount = new THREE.Group();
	root.add(mount);
	const SEA = "#5a9ae0", SEA_DEEP = "#3f74c0", BELLY = "#cfe3f4";
	// Its body : a wide soft block, the pale belly under it, sitting in the water
	const back = S.box(0.86, 0.3, 0.9, SEA, 0.42);
	back.position.set(0, 0.12, -0.02);
	mount.add(back);
	const belly = S.box(0.78, 0.12, 0.84, BELLY, 0.45);
	belly.position.set(0, -0.01, -0.02);
	mount.add(belly);
	// Its head in front, its eyes
	const face = new THREE.Group();
	face.position.set(0, 0.2, 0.5);
	mount.add(face);
	face.add(S.box(0.4, 0.32, 0.32, SEA, 0.42));
	S.eyes(THREE, face, { y: 0.02, spread: 0.09, face: 0.165, size: 0.75, blush: null });
	// The fin on its back, the tail curled up behind
	const fin = S.box(0.08, 0.2, 0.24, SEA_DEEP, 0.4);
	fin.position.set(0, 0.32, -0.36);
	fin.rotation.x = -0.4;
	mount.add(fin);
	const tail = new THREE.Group();
	for (const [y, z, size, angle] of [[0.1, -0.52, 0.16, 0.2], [0.2, -0.62, 0.13, 0.7], [0.32, -0.64, 0.11, 1.2]]) {
		const piece = S.box(size, size, size * 1.3, SEA_DEEP, 0.45);
		piece.position.set(0, y, z);
		piece.rotation.x = angle;
		tail.add(piece);
	}
	mount.add(tail);
	// The flippers at its sides
	const flippers = [];
	for (const side of [-1, 1]) {
		const flipper = S.box(0.24, 0.06, 0.16, SEA_DEEP, 0.45);
		flipper.position.set(side * 0.48, 0.02, 0.18);
		flipper.rotation.y = side * 0.5;
		mount.add(flipper);
		flippers.push(flipper);
	}
	// The ripples : a flat white ring on the water around it
	const ripple = new THREE.Mesh(new THREE.RingGeometry(0.58, 0.7, 40), new THREE.MeshBasicMaterial({ color: "#f4fbff", side: THREE.DoubleSide }));
	ripple.rotation.x = -Math.PI / 2;
	ripple.position.y = -0.02;
	ripple.userData.noInk = true;
	ripple.userData.noShadow = true;
	root.add(ripple);
	S.ink(mount);

	const views = S.sheetViews(options.unit ? Number(options.unit) : 38, 3).map((v) => ({ ...v, ink: 1.25, brush: Number(options.brush ?? 1) }));
	views.push({ name: "hero_surf_big", size: [360, 320], span: 2, target: [0, 0.6, 0], elevation: 24, row: 6, column: 1, ink: 1.6 });
	return {
		root,
		views,
		sheetColumns: 6,
		pose(view) {
			const yaw = view.row !== undefined ? S.ROWS_YAW[view.row] : 0;
			root.rotation.y = yaw * Math.PI / 180;
			// (Raised in the frame : the mount and its ripples in front of the feet row fit in it)
			root.position.y = view.frame ? 0.36 : 0;
			// The hero in its standing pose, sitting on the back of the mount
			hero.pose({ column: 1 });
			rider.rotation.y = 0;
			body.position.set(0, 0.06, -0.06);
			// Bobbing on the water : up, middle, down ; the flippers paddle, the ripples widen
			const bob = [0.03, 0, -0.03][view.column ?? 1];
			mount.position.y = bob;
			rider.position.y = bob;
			flippers[0].rotation.z = 0.25 * (view.column === 0 ? 1 : -1);
			flippers[1].rotation.z = -flippers[0].rotation.z;
			ripple.scale.setScalar([0.96, 1, 1.05][view.column ?? 1]);
			for (const hand of hands) hand.position.y = 0.28;
		},
	};
}
