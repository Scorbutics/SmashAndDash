// The line of Soufflot (2039 Soufflot, 2040 Soufflard) : the bellows that sing. The first a painter's little bellows, two
// boards of wood and the pleated leather between them, a brass nozzle its mouth, its handles behind ; the second an accordion
// standing, its end boards its hands, the long pleats its body, a row of keys down one side. They puff along. (Not a scene :
// the pipeline renders the numbered ones.)
//   spec : { colors: { wood, leather, fold, brass, keys, feet }, kind: "bellows" | "accordion" }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildBellows(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	const hull = new THREE.Group();
	body.add(hull);
	const pleats = [];
	let breathe;
	if (spec.kind === "bellows") {
		for (const side of [-1, 1]) {
			const f = S.blob(0.05, 0.035, 0.06, C.feet);
			f.position.set(side * 0.1, 0.035, 0.02);
			body.add(f);
			feet.push(f);
		}
		hull.position.y = 0.2;
		// The boards : rounded paddles, top and bottom
		const boards = [];
		for (const y of [-0.09, 0.09]) {
			const board = S.box(0.3, 0.035, 0.34, C.wood, 0.4);
			board.position.y = y;
			hull.add(board);
			boards.push(board);
		}
		// The leather between them, pleated
		for (let i = 0; i < 4; i++) {
			const p = S.box(0.27 - (i % 2) * 0.03, 0.04, 0.3 - (i % 2) * 0.03, i % 2 ? C.fold : C.leather, 0.4);
			p.position.y = -0.06 + i * 0.04;
			hull.add(p);
			pleats.push(p);
		}
		const nozzle = new THREE.Group();
		nozzle.position.set(0, 0, 0.16);
		hull.add(nozzle);
		stroke(THREE, S, nozzle, { points: [[0, 0, 0], [0, 0, 0.08], [0, 0, 0.15]], width: 0.08, thick: 0.08, color: C.brass, taper: 0.4 });
		for (const side of [-1, 1]) {
			stroke(THREE, S, hull, { points: [[side * 0.05, side * 0.09, -0.16], [side * 0.06, side * 0.11, -0.25], [side * 0.05, side * 0.12, -0.31]], width: 0.05, thick: 0.035, color: C.wood, taper: 0.7 });
		}
		S.eyes(THREE, hull, { y: 0.0, spread: 0.075, face: 0.15 + 0.005, size: 0.7, blush: "#f0a0a0" });
		breathe = (step) => {
			const k = 1 + step * 0.15;
			boards[0].position.y = -0.09 * k; boards[1].position.y = 0.09 * k;
			pleats.forEach((p, i) => { p.position.y = (-0.06 + i * 0.04) * k; });
		};
	} else {
		for (const side of [-1, 1]) {
			const f = S.box(0.08, 0.05, 0.1, C.feet, 0.4);
			f.position.set(side * 0.12, 0.025, 0.02);
			body.add(f);
			feet.push(f);
		}
		hull.position.y = 0.3;
		// The pleats : vertical folds from side to side, red and dark
		const n = 9;
		for (let i = 0; i < n; i++) {
			const p = S.box(0.04, 0.4 - (i % 2) * 0.03, 0.26 - (i % 2) * 0.03, i % 2 ? C.fold : C.leather, 0.35);
			p.position.x = (i - (n - 1) / 2) * 0.036;
			hull.add(p);
			pleats.push(p);
		}
		// The end boards, its hands, the keys on one
		const ends = [];
		for (const side of [-1, 1]) {
			const end = S.box(0.06, 0.44, 0.3, C.wood, 0.3);
			end.position.x = side * 0.19;
			hull.add(end);
			ends.push(end);
		}
		for (let i = 0; i < 7; i++) {
			const key = S.box(0.012, 0.035, 0.05, i % 2 ? C.fold : C.keys, 0.3, { flat: true });
			key.position.set(0.222, 0.15 - i * 0.05, 0.06);
			key.userData.noInk = true;
			hull.add(key);
		}
		const strap = S.box(0.3, 0.03, 0.02, C.brass, 0.3);
		strap.position.set(0, 0.17, 0.14);
		hull.add(strap);
		const panel = S.box(0.22, 0.14, 0.02, C.keys, 0.4);
		panel.position.set(0, 0.03, 0.135);
		hull.add(panel);
		S.eyes(THREE, hull, { y: 0.03, spread: 0.055, face: 0.147, size: 0.8, blush: "#f0a0a0" });
		breathe = (step) => {
			const k = 1 + step * 0.08;
			ends[0].position.x = -0.19 * k; ends[1].position.x = 0.19 * k;
			pleats.forEach((p, i) => { p.position.x = (i - (n - 1) / 2) * 0.036 * k; });
		};
	}
	S.ink(root);
	const hullY = hull.position.y;
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			breathe(step);
			hull.position.y = hullY + Math.abs(step) * 0.02;
			feet[0].position.z = 0.02 + step * 0.03;
			feet[1].position.z = 0.02 - step * 0.03;
		},
	};
}
