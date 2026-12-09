// The fire horses of the line of Ponyta (77 Ponyta, 78 Galopa), in the manner of Cube World : cream soft blocks on slim
// legs with grey hooves, the long head, and their signature : the mane and the tail of flames (their colours flat : they
// glow), flames at the legs ; Galopa taller, its horn, longer flames. The walk : a trot, the flames flickering. (Not a
// scene)
import { sheet } from "./common.js";
import { block, flat, taper, spike, irisEyes, quadruped } from "./mammals_kit.js";

const CREAM = "#fbeebc", HOOF = "#6c6468";
const RED = "#f0481c", ORANGE = "#fc8c1c", YELLOW = "#ffd23c";

// A tongue of flame along the points : yellow at its root, orange, its tip red ; "r" its width
function tongue(THREE, S, parent, points, r) {
	const radius = (t) => (t < 0.25 ? r * (0.55 + t * 1.8) : r * Math.pow(Math.max(0, 1 - t) / 0.75, 0.8)) + 0.004;
	for (const [from, to, color, k] of [[0, 0.33, YELLOW, 1], [0.32, 0.7, ORANGE, 1], [0.69, 1, RED, 1]]) {
		taper(THREE, S, parent, points, (t) => radius(t) * k, color, { range: [from, to], options: { flat: true } });
	}
}

function horse(THREE, S, options, o) {
	const q = quadruped(THREE, S, {
		leg: [0.095, o.legs, 0.11], legColor: CREAM, paw: HOOF, pawSize: 0.09, hips: [0.12, 0.17, -0.24], center: 0.07, stride: 0.1,
		torso: { size: [0.34, 0.32, 0.6], color: CREAM, y: o.legs + 0.18, z: -0.04, round: 0.48 },
		head: { size: [0.34, 0.32, 0.34], color: CREAM, y: o.legs + 0.62, z: 0.31 },
	});
	const { head, body, legs } = q;
	// The neck, up and forward
	block(S, body, [0.22, 0.44, 0.22], CREAM, [0, o.legs + 0.4, 0.23], [0.4, 0, 0], 0.45);
	// The muzzle, long and low, the nostrils
	block(S, head, [0.23, 0.18, 0.22], CREAM, [0, -0.1, 0.2], [0.18, 0, 0]);
	for (const side of [-1, 1]) flat(S, head, [0.035, 0.03, 0.02], "#8a4c3c", [side * 0.055, -0.09, 0.315], [0.18, 0, 0]);
	flat(S, head, [0.11, 0.016, 0.02], "#8a4c3c", [0, -0.165, 0.302], [0.18, 0, 0]);
	irisEyes(THREE, S, head, { y: 0.03, spread: 0.1, face: 0.172, size: o.eye, iris: "#c8242c", pupil: "#3c0c10", tilt: o.tilt });
	for (const side of [-1, 1]) {
		// (the eyes seen from the side too)
		flat(S, head, [0.02, 0.1, 0.065], "#a81c24", [side * 0.169, 0.03, 0.09]);
		flat(S, head, [0.012, 0.03, 0.022], "#ffffff", [side * 0.179, 0.055, 0.105]);
		spike(THREE, S, head, { r: 0.075, h: 0.24, color: CREAM, inner: "#e89c70", at: [side * 0.13, 0.1, -0.04], rotation: [-0.12, 0, -side * 0.42] });
	}
	if (o.horn) spike(THREE, S, head, { r: 0.06, h: 0.38, color: "#e8d8b0", at: [0, 0.12, 0.12], rotation: [0.55, 0, 0], flatten: 1 });
	const flames = [];
	const group = (parent, at) => {
		const g = new THREE.Group();
		g.position.set(...at);
		parent.add(g);
		flames.push(g);
		return g;
	};
	const m = o.mane;
	// The mane : tongues rising from the forehead down the neck, swept back
	for (const [i, [x, y, z, length, up, r]] of [
		[0, o.legs + 0.76, 0.28, 0.34, 0.3, 0.1], [0, o.legs + 0.7, 0.17, 0.44, 0.24, 0.13], [0, o.legs + 0.56, 0.1, 0.46, 0.17, 0.13],
		[0, o.legs + 0.4, 0.03, 0.38, 0.14, 0.11], [-0.07, o.legs + 0.63, 0.13, 0.34, 0.12, 0.08], [0.07, o.legs + 0.63, 0.13, 0.34, 0.12, 0.08],
	].entries()) {
		const g = group(body, [x, y, z]);
		tongue(THREE, S, g, [[0, 0, 0], [x * 0.5, up * 0.75 * m, -length * 0.22 * m], [x, up * m, -length * 0.62 * m], [x * 1.2, up * 1.3 * m, -length * m]], r * (0.85 + m * 0.15));
	}
	// The tail of fire
	const tail = new THREE.Group();
	tail.position.set(0, o.legs + 0.24, -0.33);
	body.add(tail);
	for (const [x, up, back, r] of [[0, 0.34, 0.38, 0.14], [-0.09, 0.16, 0.38, 0.1], [0.09, 0.16, 0.38, 0.1], [0, 0.0, 0.34, 0.09]]) {
		const g = group(tail, [0, 0, 0]);
		tongue(THREE, S, g, [[0, 0, 0.03], [x * 0.7, up * 0.25 * m, -back * 0.45 * m], [x, up * 0.55 * m, -back * 0.75 * m], [x * 1.2, up * 1.15 * m, -back * m]], r * (0.8 + m * 0.2));
	}
	// The flames behind the legs
	for (const leg of legs) {
		const side = Math.sign(leg.userData.base[0]);
		const g = group(leg, [side * 0.02, 0.1, -0.05]);
		tongue(THREE, S, g, [[0, 0, 0], [side * 0.03, 0.03, -0.07], [side * 0.05, 0.09 * m, -0.11], [side * 0.05, 0.17 * m, -0.12]], 0.06 * m);
	}
	S.ink(q.root);
	return {
		root: q.root,
		views: sheet(S, o.name, o.unit, options, o.big),
		pose(view) {
			q.pose(view, (step) => {
				flames.forEach((g, i) => {
					const s = step * (i % 2 ? 1 : -1);
					g.scale.set(1, 1 + s * 0.14, 1 - s * 0.07);
					g.rotation.y = s * 0.12;
				});
				tail.rotation.y = step * 0.18;
				q.head.rotation.x = Math.abs(step) * 0.08;
			});
		},
	};
}

export function build77(THREE, S, options) {
	return horse(THREE, S, options, { name: "ponyta", unit: 35, big: { span: 2.0, y: 0.62 }, legs: 0.27, horn: false, mane: 0.95, eye: 0.92, tilt: 0.1 });
}

export function build78(THREE, S, options) {
	return horse(THREE, S, options, { name: "galopa", unit: 34, big: { span: 2.3, y: 0.76 }, legs: 0.43, horn: true, mane: 1.28, eye: 0.85, tilt: 0.35 });
}
