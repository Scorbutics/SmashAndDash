// The snakes of the line of Abo (23 Abo, 24 Arbok), in the manner of Cube World : a purple body coiled on the ground,
// rising to a big soft head, yellow eyes, the red forked tongue. Abo : the yellow bands of its neck, belly and rattle ;
// Arbok : the wide hood, its face painted on it. The walk : the body slithers (three bodies built, one per step)
import { v, group, block, paint, ball, oval, spike, eye, taper, scene } from "./kit_kanto.js";

function tongue(THREE, S, parent, at) {
	const g = group(THREE, parent, at);
	paint(S, g, [0.035, 0.02, 0.12], "#d83848", [0, 0, 0.05]);
	for (const x of [-1, 1]) paint(S, g, [0.025, 0.02, 0.08], "#d83848", [x * 0.028, 0, 0.13], [0, x * 0.55, 0]);
}

export function buildAbo(THREE, S, options) {
	const PURPLE = "#a432d4", DEEP = "#6a1c9c", YELLOW = "#f6cc36";
	const root = new THREE.Group();
	const bodies = [];
	for (const sway of [1, 0, -1]) {
		const body = group(THREE, root);
		// The tail lifted at its end, the coil, the neck rising
		const points = [
			[0.46, 0.3, 0.05], [0.44, 0.12, -0.12 - sway * 0.05], [0.2, 0.1, -0.3], [-0.16 - sway * 0.05, 0.1, -0.27],
			[-0.34 - sway * 0.07, 0.1, 0.02], [-0.14, 0.1, 0.24 + sway * 0.04], [0.14 + sway * 0.06, 0.12, 0.14],
			[0.06 + sway * 0.1, 0.24, -0.06], [-sway * 0.02, 0.42, -0.06], [-sway * 0.05, 0.58, 0.04],
		];
		const radius = (t) => 0.045 + 0.075 * Math.min(1, t / 0.45);
		const curve = taper(THREE, S, body, points, radius, PURPLE);
		// The bands : yellow rings (the rattle, the collar)
		for (const [t, color, len] of [[0.04, YELLOW, 0.07], [0.12, DEEP, 0.04], [0.42, DEEP, 0.05], [0.6, DEEP, 0.05], [0.88, YELLOW, 0.065]]) {
			const ring = S.part(new THREE.CylinderGeometry(radius(t) * 1.1, radius(t) * 1.1, len, 16), color);
			ring.position.copy(curve.getPointAt(t));
			ring.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), curve.getTangentAt(t));
			body.add(ring);
		}
		const head = group(THREE, body, [-sway * 0.07, 0.74, 0.08], [0, sway * 0.12, -sway * 0.08]);
		head.scale.setScalar(1.22);
		block(S, head, [0.42, 0.3, 0.38], PURPLE, [0, 0, 0], [0, 0, 0], 0.46);
		block(S, head, [0.32, 0.16, 0.18], PURPLE, [0, -0.05, 0.18], [0, 0, 0], 0.46);
		// The mouth, the pale chin
		paint(S, head, [0.24, 0.025, 0.02], "#3a1e3e", [0, -0.08, 0.275]);
		paint(S, head, [0.18, 0.035, 0.02], YELLOW, [0, -0.125, 0.268]);
		for (const x of [-1, 1]) {
			eye(THREE, S, head, [x * 0.15, 0.055, 0.19], { w: 0.1, h: 0.11, color: YELLOW, pupil: "#201820", yaw: x * 0.45 });
			paint(S, head, [0.13, 0.035, 0.04], DEEP, [x * 0.15, 0.125, 0.19], [0, x * 0.45, x * 0.3]);
			paint(S, head, [0.025, 0.02, 0.02], "#3a1e3e", [x * 0.05, -0.02, 0.272]);
		}
		tongue(THREE, S, head, [0, -0.085, 0.27]);
		bodies.push(body);
	}
	return scene(S, root, options, { name: "abo", unit: 39, big: { span: 1.5, y: 0.42 } }, (step) => {
		bodies.forEach((body, i) => { body.visible = i === 1 - step; });
	});
}

export function buildArbok(THREE, S, options) {
	const PURPLE = "#6c20c4", DEEP = "#43148c", PALE = "#8c3cdc", BELLY = "#6a5870";
	const root = new THREE.Group();
	const bodies = [];
	for (const sway of [1, 0, -1]) {
		const body = group(THREE, root);
		const points = [
			[0.6, 0.2, 0.12], [0.52, 0.1, -0.18 - sway * 0.06], [0.2, 0.11, -0.38], [-0.24 - sway * 0.05, 0.12, -0.32],
			[-0.42 - sway * 0.08, 0.13, 0.04], [-0.18, 0.14, 0.28 + sway * 0.05], [0.18 + sway * 0.07, 0.17, 0.16],
			[0.1 + sway * 0.1, 0.32, -0.08], [-sway * 0.02, 0.52, -0.1], [-sway * 0.05, 0.8, -0.06],
		];
		const radius = (t) => 0.04 + 0.11 * Math.min(1, t / 0.5);
		const curve = taper(THREE, S, body, points, radius, PURPLE);
		for (const t of [0.14, 0.26, 0.38, 0.5, 0.62]) {
			const ring = S.part(new THREE.CylinderGeometry(radius(t) * 1.07, radius(t) * 1.07, 0.04, 16), DEEP);
			ring.position.copy(curve.getPointAt(t));
			ring.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), curve.getTangentAt(t));
			body.add(ring);
		}
		const top = group(THREE, body, [-sway * 0.06, 0.82, 0.0], [0, sway * 0.1, -sway * 0.07]);
		// The hood : wide and flat, round, narrowing to the neck
		ball(S, top, [0.46, 0.38, 0.14], PURPLE, [0, 0.04, -0.03]);
		ball(S, top, [0.27, 0.25, 0.125], PURPLE, [0, -0.22, -0.025]);
		ball(S, top, [0.32, 0.25, 0.05], PALE, [0, 0.08, -0.14]);
		// Its face : the two glaring red eyes ringed with black and yellow, the dark grin below
		for (const x of [-1, 1]) {
			const turned = [0, x * 0.36, x * 0.42];
			oval(S, top, [0.135, 0.11, 0.02], "#201428", [x * 0.2, -0.04, 0.1], turned);
			oval(S, top, [0.105, 0.078, 0.02], "#f0382c", [x * 0.2, -0.042, 0.115], turned);
			oval(S, top, [0.045, 0.042, 0.02], "#ffc828", [x * 0.185, -0.052, 0.13], turned);
			oval(S, top, [0.017, 0.032, 0.012], "#201428", [x * 0.185, -0.052, 0.148], turned);
		}
		oval(S, top, [0.15, 0.052, 0.025], "#201428", [0, -0.22, 0.095], [-0.15, 0, 0]);
		oval(S, top, [0.09, 0.025, 0.02], "#e8dcf0", [0, -0.21, 0.115], [-0.15, 0, 0]);
		oval(S, top, [0.09, 0.025, 0.02], BELLY, [0, -0.31, 0.09], [-0.3, 0, 0]);
		// The head, out of the top of the hood
		const head = group(THREE, top, [0, 0.24, 0.12]);
		block(S, head, [0.36, 0.23, 0.3], PURPLE, [0, 0, 0], [0, 0, 0], 0.46);
		block(S, head, [0.27, 0.13, 0.16], PURPLE, [0, -0.035, 0.14], [0, 0, 0], 0.46);
		paint(S, head, [0.2, 0.022, 0.02], "#241c30", [0, -0.06, 0.222]);
		for (const x of [-1, 1]) {
			eye(THREE, S, head, [x * 0.115, 0.03, 0.16], { w: 0.075, h: 0.08, color: "#1c1424", yaw: x * 0.45 });
			paint(S, head, [0.12, 0.035, 0.04], "#2e2046", [x * 0.115, 0.085, 0.163], [0, x * 0.45, x * 0.45]);
			spike(THREE, S, head, 0.02, 0.07, "#ffffff", [x * 0.07, -0.065, 0.2], [0, -1, 0.15]);
		}
		tongue(THREE, S, head, [0, -0.065, 0.22]);
		bodies.push(body);
	}
	return scene(S, root, options, { name: "arbok", unit: 38, big: { span: 1.9, y: 0.6 } }, (step) => {
		bodies.forEach((body, i) => { body.visible = i === 1 - step; });
	});
}
