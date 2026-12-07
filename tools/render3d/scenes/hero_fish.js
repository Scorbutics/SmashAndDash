// The hero fishing (Sprites/Charsets/1002.png, Levels/fishing.miniska, World/Fishing) : the hero of hero.js holding the rod of
// the Marees in both hands. The layout of the character sheets, 8 rows ; its 6 columns are poses (World/Fishing.h Pose) :
//   0 waiting, the rod held forward ; 1 the wind-up, the rod back over the head ; 2 the cast, swung forward ;
//   3 the strike, pulled up, leaning back ; 4 reeling in ; 5 the bite, the tip pulled down
// Its views too : "bobber", the float on the water (Sprites/Fishing/bobber.png). With the option tip=1 only a marker at the tip
// of the rod is drawn, no ink : tools/assets/fishing3d.sh finds it in each frame (where the line starts : Sprites/Fishing/tips.txt)
import { build as buildHero } from "./hero.js";

export function build(THREE, S, options = {}) {
	const P = S.PAL;
	const tipOnly = Number(options.tip ?? 0) === 1;
	const hero = buildHero(THREE, S, options);
	const { body, head, feet, hands } = hero.parts;
	const root = new THREE.Group();
	root.add(hero.root);

	// The rod : its pivot in the hands, a cork grip, the reel under it, a long shaft that tapers, its rings
	const LENGTH = 0.7;
	const rod = new THREE.Group();
	root.add(rod);
	const grip = S.box(0.06, 0.26, 0.06, "#c9a06a", 0.45);
	grip.position.y = 0.02;
	rod.add(grip);
	const reel = S.box(0.1, 0.09, 0.08, "#4a5563", 0.4);
	reel.position.set(0, 0.1, 0.06);
	rod.add(reel);
	const handle = S.box(0.03, 0.03, 0.08, "#2d333b", 0.4);
	handle.position.set(0.06, 0.1, 0.08);
	rod.add(handle);
	const shaft = S.part(new THREE.CylinderGeometry(0.015, 0.03, LENGTH - 0.14, 8), "#6b4a2b");
	shaft.position.y = 0.14 + (LENGTH - 0.14) / 2;
	rod.add(shaft);
	for (const k of [0.45, 0.7, 0.9]) {
		const ring = S.box(0.04, 0.012, 0.04, "#d8dde3", 0.5, { flat: true });
		ring.position.y = LENGTH * k;
		ring.userData.noInk = true;
		rod.add(ring);
	}
	// (The tip : where the line starts)
	const tip = S.blob(0.035, 0.035, 0.035, "#ff00ff", { flat: true });
	tip.position.y = LENGTH;
	tip.userData.noInk = true;
	tip.visible = tipOnly;
	rod.add(tip);

	// The bobber : a red cap on a white ball, a little stick on top
	const bobber = new THREE.Group();
	root.add(bobber);
	const low = S.blob(0.11, 0.1, 0.11, P.white);
	bobber.add(low);
	const cap = S.blob(0.11, 0.08, 0.11, "#d63a2f");
	cap.position.y = 0.06;
	bobber.add(cap);
	const stick = S.box(0.025, 0.1, 0.025, "#d63a2f", 0.4);
	stick.position.y = 0.17;
	bobber.add(stick);
	S.ink(rod);
	S.ink(bobber);

	if (tipOnly) {
		// Only the marker : the rest hidden (and its ink)
		root.traverse((child) => { if (child.isMesh && child !== tip) child.visible = false; });
	}

	// [rod pitch (forward from upright), lean, hands y, hands z, left foot z, right foot z, head turn down, rod tilted out]
	const POSES = [
		[0.62, 0.02, 0.38, 0.14, 0.04, -0.02, 0.06, 0.32],   // waiting : the rod forward, the eyes on the float
		[-1.0, -0.14, 0.56, 0.0, -0.04, 0.06, -0.12, 0.6], // the wind-up : back over the head, leaning back
		[0.76, 0.14, 0.34, 0.2, 0.14, -0.06, 0.12, 0.25],   // the cast : swung forward, a foot ahead
		[0.6, -0.2, 0.56, 0.2, 0.1, -0.1, -0.08, 0.5],   // the strike : pulled up (in front of the cap : seen from the sides), leaning back, the feet braced
		[0.78, -0.1, 0.46, 0.18, 0.06, -0.06, 0, 0.45],      // reeling in : up, the hands at the reel
		[0.84, 0.1, 0.34, 0.18, 0.08, -0.02, 0.1, 0.25],    // the bite : the tip pulled down, leaning to the water
	];
	const unit = options.unit ? Number(options.unit) : 47;
	// (The tips in frames twice as big, the same scale and middle : a tip near the edge is found ; its frame of 72 in the middle)
	const views = S.sheetViews(unit, 6).map((v) => tipOnly ? { ...v, size: [144, 144], span: v.span * 2, ink: 0, brush: 0 }
		: { ...v, ink: 1.25, brush: Number(options.brush ?? 1) });
	if (!tipOnly) {
		views.push({ name: "bobber", size: [24, 24], span: 24 / 64, target: [0, 0.1, 0], elevation: S.ELEVATION, row: 2, column: 0, supersample: 4, ink: 1, brush: Number(options.brush ?? 1), bobber: true });
	}
	return {
		root,
		views,
		sheetColumns: 6,
		pose(view) {
			const alone = !!view.bobber;
			hero.root.visible = !alone && !tipOnly;
			rod.visible = !alone;
			bobber.visible = alone && !tipOnly;
			const yaw = view.row !== undefined ? S.ROWS_YAW[view.row] : 0;
			root.rotation.y = alone ? 0 : yaw * Math.PI / 180;
			if (alone) {
				return;
			}
			const [pitch, lean, hy, hz, lz, rz, nod, roll] = POSES[view.column ?? 0];
			hero.pose({ column: 1 });
			body.rotation.x = lean;
			head.rotation.x = nod - lean * 0.35;
			feet[0].position.z = lz;
			feet[1].position.z = rz;
			// Both hands on the grip, in front of the body (the right one under, the left one at the reel)
			// (On its right side, the rod tilted out : seen beside the big head, whatever the side it is seen from)
			hands[0].position.set(-0.17, hy, hz);
			hands[1].position.set(-0.03, hy + 0.08, hz + 0.02);
			// The rod in the hands : its pivot follows the lean of the body
			const pivot = new THREE.Vector3(-0.13, hy + 0.02, hz + 0.04);
			pivot.applyAxisAngle(new THREE.Vector3(1, 0, 0), lean);
			rod.position.copy(pivot);
			rod.rotation.set(pitch + lean, 0, roll);
		},
	};
}
