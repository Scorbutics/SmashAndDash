// Papilusion (Butterfree), cute, in the manner of Cube World : a small purple body and a big purple head, its big red
// eyes, two little white fangs, the curled antennae, light blue hands and feet, its four white wings rimmed and veined with
// black. It hovers, its wings beating through the walk. Its character sheet for the map and a big view
import { sheet, turn, step as stepOf } from "./common.js";

const PURPLE = "#6a58d8", PURPLE_DEEP = "#3e3294", BLUE = "#8cd0ec", RED = "#ee3a3a", WING = "#fbfaf4", VEIN = "#2c2a26";

// The outlines of the wings of the right side (x out, y up, from the root) : the upper wing, the lower
const UPPER = [[0, 0], [0.1, 0.18], [0.28, 0.36], [0.48, 0.42], [0.62, 0.34], [0.62, 0.16], [0.44, 0.02], [0.2, -0.03]];
const LOWER = [[0, 0], [0.2, -0.02], [0.38, -0.1], [0.42, -0.26], [0.3, -0.36], [0.14, -0.28], [0.04, -0.14]];

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);

	// A wing : a black plate, the white one inside it (thicker : it shows on both faces, the black only on the rim), veins
	function wing(points, veins) {
		const group = new THREE.Group();
		const plate = (scale, depth, color) => {
			const cx = points.reduce((s, p) => s + p[0], 0) / points.length, cy = points.reduce((s, p) => s + p[1], 0) / points.length;
			const shape = new THREE.Shape();
			const at = (p) => new THREE.Vector2(cx + (p[0] - cx) * scale, cy + (p[1] - cy) * scale);
			shape.moveTo(at(points[0]).x, at(points[0]).y);
			shape.splineThru([...points.slice(1), points[0]].map(at));
			const geometry = new THREE.ExtrudeGeometry(shape, { depth, bevelEnabled: false, curveSegments: 6 });
			geometry.translate(0, 0, -depth / 2);
			geometry.computeVertexNormals();
			return S.part(geometry, color, { flat: color !== WING });
		};
		group.add(plate(1, 0.02, VEIN));
		const white = plate(0.84, 0.034, WING);
		white.userData.noInk = true;
		group.add(white);
		for (const [x, y, length, angle] of veins) {
			const vein = S.box(length, 0.018, 0.04, VEIN, 0.4, { flat: true });
			vein.position.set(x, y, 0);
			vein.rotation.z = angle;
			vein.userData.noInk = true;
			group.add(vein);
		}
		return group;
	}
	const wings = [];
	for (const side of [-1, 1]) {
		const pair = new THREE.Group();
		const upper = wing(UPPER, [[0.3, 0.2, 0.3, 0.55], [0.45, 0.14, 0.22, 0.1]]);
		pair.add(upper);
		const lower = wing(LOWER, [[0.22, -0.13, 0.22, -0.55]]);
		lower.position.z = -0.03;
		pair.add(lower);
		pair.scale.x = side;
		pair.position.set(side * 0.04, 0.5, -0.14);
		body.add(pair);
		wings.push(pair);
	}
	// The body : small, purple, the hands and feet light blue
	const torso = S.box(0.3, 0.3, 0.26, PURPLE, 0.45);
	torso.position.y = 0.26;
	body.add(torso);
	const feet = [], hands = [];
	for (const side of [-1, 1]) {
		const foot = S.box(0.1, 0.1, 0.12, BLUE, 0.45);
		foot.position.set(side * 0.08, 0.06, 0.04);
		body.add(foot);
		feet.push(foot);
		const hand = S.box(0.09, 0.09, 0.09, BLUE, 0.45);
		hand.position.set(side * 0.15, 0.3, 0.12);
		body.add(hand);
		hands.push(hand);
	}
	// The head : big, the red eyes (a deep rim, a glint), the fangs, the antennae
	const head = new THREE.Group();
	head.position.y = 0.66;
	body.add(head);
	head.add(S.box(0.58, 0.46, 0.46, PURPLE, 0.4));
	for (const side of [-1, 1]) {
		// (A big faceted red eye, half out of the head)
		const eye = S.blob(0.13, 0.15, 0.1, RED, { facets: true });
		eye.position.set(side * 0.15, 0.0, 0.2);
		eye.rotation.y = side * 0.3;
		head.add(eye);
		const glint = S.box(0.045, 0.055, 0.02, "#ffffff", 0.45, { flat: true });
		glint.position.set(side * 0.15 - 0.045, 0.06, 0.29);
		glint.rotation.y = side * 0.3;
		glint.userData.noInk = true;
		head.add(glint);
		const fang = S.box(0.035, 0.05, 0.03, "#ffffff", 0.4, { flat: true });
		fang.position.set(side * 0.04, -0.2, 0.235);
		head.add(fang);
		// (The antenna : a stem bent forward, a curled tip)
		const antenna = new THREE.Group();
		const stem = S.box(0.035, 0.18, 0.035, VEIN, 0.4, { flat: true });
		stem.position.y = 0.09;
		antenna.add(stem);
		const curl = S.box(0.035, 0.1, 0.035, VEIN, 0.4, { flat: true });
		curl.position.set(side * 0.03, 0.2, 0.02);
		curl.rotation.z = -side * 1.1;
		antenna.add(curl);
		antenna.position.set(side * 0.1, 0.22, 0.08);
		antenna.rotation.set(0.35, 0, -side * 0.25);
		head.add(antenna);
	}
	const mouth = S.box(0.12, 0.025, 0.02, PURPLE_DEEP, 0.4, { flat: true });
	mouth.position.set(0, -0.15, 0.235);
	mouth.userData.noInk = true;
	head.add(mouth);
	S.ink(root);

	const views = sheet(S, "papilusion", 43, options, { span: 1.6, y: 0.5 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// The hover : the wings beat (open wide standing, swept back and up in the steps), the feet dangle
			const step = stepOf(view);
			const beat = step === 0 ? 0 : (step > 0 ? 1 : 0.6);
			for (const [i, pair] of wings.entries()) {
				const side = i === 0 ? -1 : 1;
				pair.rotation.set(0, side * (0.35 + beat * 0.65), side * beat * 0.25);
			}
			feet[0].position.z = 0.04 + step * 0.03;
			feet[1].position.z = 0.04 - step * 0.03;
			hands[0].position.y = 0.3 + step * 0.03;
			hands[1].position.y = 0.3 - step * 0.03;
			head.rotation.z = -step * 0.04;
		},
	};
}
