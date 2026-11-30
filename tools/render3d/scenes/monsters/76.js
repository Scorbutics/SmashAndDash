// Grolem : a great shell of rocky plates, a brown head with red eyes coming out of its front, short arms and legs with
// claws. Its walk : a heavy stomp
import { sheet, turn, step as stepOf } from "./common.js";
import { ellipsoid, decal, oval, spike } from "./surface.js";
import { rock } from "./geodude_line.js";

const SHELL = "#8c8458";
const SEAM = "#4e4630";
const SKIN = "#b87c58";
const INK = "#261410";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const shell = new THREE.Group();
	shell.position.set(0, 0.6, -0.05);
	body.add(shell);
	const R = 0.48;
	shell.add(S.blob(R, R * 0.98, R, SEAM));
	// The plates : spread over the ball, none where the head comes out
	const out = new THREE.Vector3(0, -0.2, 1).normalize();
	const count = 30;
	for (let i = 0; i < count; i++) {
		const y = 1 - 2 * (i + 0.5) / count, a = i * 2.39996;
		const d = new THREE.Vector3(Math.cos(a) * Math.sqrt(1 - y * y), y, Math.sin(a) * Math.sqrt(1 - y * y));
		if (d.angleTo(out) < 0.62) continue;
		const plate = S.part(new THREE.CylinderGeometry(0.1, 0.155, 0.1, 6), i % 3 === 0 ? "#9c9464" : SHELL);
		plate.position.copy(d).multiplyScalar(R * 0.99).multiply(new THREE.Vector3(1, 0.98, 1));
		plate.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), d);
		shell.add(plate);
	}
	const head = new THREE.Group();
	head.position.set(0, 0.5, 0.45);
	body.add(head);
	const radii = [0.23, 0.2, 0.2];
	head.add(S.blob(...radii, SKIN));
	const surface = ellipsoid(THREE, ...radii);
	const on = (points, color, x, y, lift) => decal(THREE, S, head, surface, points, color, [x, y, radii[2] * Math.sqrt(Math.max(0.05, 1 - (x / radii[0]) ** 2 - (y / radii[1]) ** 2))], { lift, normal: [0, 0, 1] });
	for (const side of [-1, 1]) {
		const x = side * 0.095;
		on([[-0.065, side * -0.025 + 0.035], [0.065, side * 0.025 + 0.035], [0.05, -0.045], [-0.05, -0.045]], INK, x, 0.025, 0.008);
		on([[-0.05, side * -0.02 + 0.018], [0.05, side * 0.02 + 0.018], [0.038, -0.032], [-0.038, -0.032]], "#ffffff", x, 0.025, 0.014);
		on(oval(0.025, 0.03), "#d82c30", x - side * 0.01, 0.012, 0.02);
	}
	on([[-0.12, 0.025], [0.12, 0.025], [0.08, -0.04], [-0.08, -0.04]], INK, 0, -0.095, 0.01);
	for (const t of [-1, 1]) head.add(spike(THREE, S, [t * 0.065, -0.07, 0.19], [t * 0.07, -0.135, 0.2], 0.028, "#ffffff"));
	const limb = (w, h, d) => {
		const group = new THREE.Group();
		const block = S.box(w, h, d, SKIN, 0.45);
		group.add(block);
		for (const t of [-1, 0, 1]) group.add(spike(THREE, S, [t * w * 0.3, -h * 0.22, d * 0.4], [t * w * 0.36, -h * 0.34, d * 0.82], 0.035, "#f6eed8"));
		return group;
	};
	const arms = [], feet = [];
	for (const side of [-1, 1]) {
		const a = limb(0.2, 0.2, 0.28);
		a.position.set(side * 0.48, 0.38, 0.22);
		a.rotation.y = side * 0.3;
		body.add(a);
		arms.push(a);
		const f = limb(0.25, 0.2, 0.32);
		f.position.set(side * 0.3, 0.1, 0.12);
		f.rotation.y = side * 0.25;
		root.add(f);
		feet.push(f);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "grolem", 41, options, { span: 1.95, y: 0.55 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.set(-0.3, 0.1 + Math.max(0, step) * 0.1, 0.12 + step * 0.16);
			feet[1].position.set(0.3, 0.1 + Math.max(0, -step) * 0.1, 0.12 - step * 0.16);
			arms[0].position.set(-0.48, 0.38 - step * 0.04, 0.22 - step * 0.14);
			arms[1].position.set(0.48, 0.38 + step * 0.04, 0.22 + step * 0.14);
			body.position.y = step === 0 ? 0 : 0.045;
			shell.rotation.z = step * 0.09;
			head.rotation.z = -step * 0.04;
		},
	};
}
