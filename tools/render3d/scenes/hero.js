// The hero of the game, a chibi in the manner of Cube World (as tools/tilegen/character.py draws it) : soft blocks, a big
// head (half of its height) under a red cap and tufts of dark hair, big eyes low on the face, a small round body in a red
// jacket, round hands floating at its sides, stubby feet. Its character sheet for the map and a big view
export function build(THREE, S, options = {}) {
	const P = S.PAL;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);

	// The feet : stubby, red shoes
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = S.box(0.16, 0.12, 0.22, P.shoe, 0.4);
		foot.position.set(side * 0.11, 0.06, 0.02);
		body.add(foot);
		feet.push(foot);
	}
	// The legs (short, blue) and the body (a soft block : the red jacket, its white zip)
	const hips = S.box(0.3, 0.12, 0.22, P.denim, 0.4);
	hips.position.y = 0.17;
	body.add(hips);
	const torso = S.box(0.36, 0.3, 0.28, P.jacket, 0.35);
	torso.position.y = 0.36;
	body.add(torso);
	const zip = S.box(0.05, 0.24, 0.02, P.white, 0.4, { flat: true });
	zip.position.set(0, 0.36, 0.145);
	zip.userData.noInk = true;
	body.add(zip);
	// The hands : round, floating at its sides (no arms, as in Cube World)
	const hands = [];
	for (const side of [-1, 1]) {
		const hand = S.box(0.15, 0.15, 0.15, P.skin, 0.5);
		hand.position.set(side * 0.27, 0.32, 0.02);
		body.add(hand);
		hands.push(hand);
	}
	// The head : big, its face, its hair (tufts out of the cap), the cap and its visor
	const head = new THREE.Group();
	head.position.y = 0.84;
	body.add(head);
	head.add(S.box(0.62, 0.56, 0.56, P.skin, 0.32));
	const hairBack = S.box(0.66, 0.5, 0.36, P.hair, 0.35);
	hairBack.position.set(0, 0.02, -0.12);
	head.add(hairBack);
	for (const [x, y, z] of [[-0.3, -0.05, 0.08], [0.3, -0.05, 0.08], [-0.2, -0.12, -0.18], [0.22, -0.13, -0.17]]) {
		const tuft = S.box(0.14, 0.18, 0.16, P.hair, 0.45);
		tuft.position.set(x, y, z);
		tuft.rotation.z = x > 0 ? -0.25 : 0.25;
		head.add(tuft);
	}
	const fringe = S.box(0.5, 0.1, 0.12, P.hair, 0.45);
	fringe.position.set(0, 0.17, 0.25);
	head.add(fringe);
	S.eyes(THREE, head, { y: -0.04, spread: 0.13, face: 0.285, size: 1.15 });
	const cap = S.box(0.68, 0.24, 0.62, P.red, 0.42);
	cap.position.set(0, 0.3, -0.01);
	head.add(cap);
	const panel = S.box(0.3, 0.19, 0.06, P.white, 0.4, { flat: true });
	panel.position.set(0, 0.32, 0.3);
	panel.userData.noInk = true;
	head.add(panel);
	const visor = S.box(0.5, 0.05, 0.26, P.red, 0.4);
	visor.position.set(0, 0.2, 0.36);
	head.add(visor);
	S.ink(root);

	// The sheet of the game (Graphic/CharsetSheet.h) : 9 columns, the walk (0 to 2), the run (3 to 5), the poses between them
	// (6 setting off, 7 pushing off into the run, 8 braking) ; the feet on the row 66, the colour key around it
	const views = S.sheetViews(options.unit ? Number(options.unit) : 47, 9).map((v) => ({ ...v, ink: 1.25, brush: Number(options.brush ?? 1) }));
	views.push({ name: "hero_big", size: [300, 360], span: 1.6, target: [0, 0.66, 0], elevation: 14, row: 6, column: 1, ink: 1.6, brush: Number(options.brush ?? 1) });
	// The parts of the pose : [lean, bounce, left foot z, left foot y, right foot z, right foot y, left hand z, left hand y, right hand z, right hand y]
	// (lean : forward when positive ; z forward ; y up)
	const POSES = [
		[0.04, 0.03, 0.12, 0.02, -0.08, 0, -0.1, 0, 0.1, 0],         // walk : a step
		[0, 0, 0.02, 0, 0.02, 0, 0.02, 0, 0.02, 0],                  // standing
		[0.04, 0.03, -0.08, 0, 0.12, 0.02, 0.1, 0, -0.1, 0],         // walk : the other step
		[0.22, 0.02, 0.2, 0.05, -0.16, 0.04, -0.17, 0.06, 0.16, 0.06], // run : a stride, the arms pumping
		[0.2, 0.08, 0.04, 0.1, -0.06, 0.06, 0.02, 0.07, -0.02, 0.07],  // run : in the air, the feet tucked
		[0.22, 0.02, -0.16, 0.04, 0.2, 0.05, 0.16, 0.06, -0.17, 0.06], // run : the other stride
		[0.08, 0.01, 0.1, 0.04, 0, 0, -0.06, 0.02, 0.06, 0.02],       // setting off : a foot lifted, leaning in
		[0.3, 0.01, -0.2, 0.06, 0.08, 0, 0.18, 0.08, -0.16, 0.04],    // pushing off : low, the back foot kicking
		[-0.18, 0, 0.2, 0, 0.12, 0, 0.12, 0.1, 0.12, 0.1],            // braking : leaning back, the feet ahead, the arms out
	];
	return {
		root,
		views,
		sheetColumns: 9,
		// (The parts, for the scenes made from the hero : hero_surf.js)
		parts: { body, head, hips, feet, hands },
		pose(view) {
			const yaw = view.row !== undefined ? S.ROWS_YAW[view.row] : 0;
			root.rotation.y = yaw * Math.PI / 180;
			const [lean, bounce, lz, ly, rz, ry, hlz, hly, hrz, hry] = POSES[view.column ?? 1];
			feet[0].position.set(-0.11, 0.06 + ly, lz);
			feet[1].position.set(0.11, 0.06 + ry, rz);
			hands[0].position.set(-0.25, 0.32 + hly, hlz);
			hands[1].position.set(0.25, 0.32 + hry, hrz);
			body.rotation.x = lean;
			body.position.y = bounce;
			// (Leaning on the feet : the body tilts around them, the head follows a little less)
			head.rotation.x = -lean * 0.35;
			head.rotation.z = (view.column === 0 || view.column === 3 ? 1 : view.column === 2 || view.column === 5 ? -1 : 0) * 0.04;
		},
	};
}
