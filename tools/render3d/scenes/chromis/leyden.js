// The line of Leydon (2050 Leydon, 2051 Leydebatterie) : the jars that keep the lightning. The first a Leyden jar on two feet,
// its glass wrapped in tin up to its middle, a cork, a brass rod up to a ball that crackles ; the second three of them on a
// tray of wood, their balls wired together, sparks between them. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { glass, tin, cork, brass, wood, wire, feet }, battery }
import { turn, step as stepOf, stroke, spark } from "./parts.js";

export function buildLeyden(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	const sparks = new THREE.Group();
	const jar = (x, z, r, h, y0, face) => {
		const g = new THREE.Group();
		g.position.set(x, y0, z);
		body.add(g);
		const glass = S.part(new THREE.CylinderGeometry(r, r, h, 18), C.glass);
		glass.position.y = h / 2;
		g.add(glass);
		const tin = S.part(new THREE.CylinderGeometry(r * 1.02, r * 1.02, h * 0.55, 18), C.tin);
		tin.position.y = h * 0.275;
		g.add(tin);
		const cork = S.part(new THREE.CylinderGeometry(r * 0.8, r * 0.85, 0.05, 16), C.cork);
		cork.position.y = h + 0.02;
		g.add(cork);
		const rod = S.box(0.02, h * 0.45, 0.02, C.brass, 0.3);
		rod.position.y = h + h * 0.22;
		g.add(rod);
		const ball = S.blob(r * 0.38, r * 0.38, r * 0.38, C.brass);
		ball.position.y = h + h * 0.45;
		g.add(ball);
		for (const [dx, dy] of [[1, 0.6], [-1, 0.4], [0.3, 1]]) {
			spark(THREE, S, sparks, { at: [x + dx * r * 0.3, y0 + h + h * 0.45 + dy * r * 0.2, z], direction: [dx, dy, 0.2], size: r * 0.9, width: 0.025 });
		}
		if (face) S.eyes(THREE, g, { y: h * 0.75, spread: r * 0.38, face: r + 0.004, size: Math.min(1, r * 6), blush: "#f0a0a0" });
		return { g, top: [x, y0 + h + h * 0.45, z] };
	};
	if (!spec.battery) {
		for (const side of [-1, 1]) {
			const f = S.blob(0.05, 0.035, 0.065, C.feet);
			f.position.set(side * 0.08, 0.035, 0.02);
			body.add(f);
			feet.push(f);
		}
		jar(0, 0, 0.14, 0.3, 0.05, true);
	} else {
		const tray = S.box(0.62, 0.06, 0.26, C.wood, 0.3);
		tray.position.y = 0.12;
		body.add(tray);
		for (const [x, z] of [[-0.25, 0.08], [0.25, 0.08], [-0.25, -0.08], [0.25, -0.08]]) {
			const leg = S.box(0.06, 0.1, 0.06, C.wood, 0.3);
			leg.position.set(x, 0.05, z);
			body.add(leg);
			feet.push(leg);
		}
		const a = jar(-0.2, -0.02, 0.1, 0.26, 0.15, false);
		const b = jar(0, 0.0, 0.13, 0.34, 0.15, true);
		const c = jar(0.2, -0.02, 0.1, 0.26, 0.15, false);
		// The wires between the balls
		for (const [p, q] of [[a.top, b.top], [b.top, c.top]]) {
			stroke(THREE, S, body, { points: [p, [(p[0] + q[0]) / 2, Math.max(p[1], q[1]) + 0.04, (p[2] + q[2]) / 2], q], width: 0.015, thick: 0.015, color: C.wire, taper: 1 });
		}
	}
	body.add(sparks);
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			if (!spec.battery) {
				feet[0].position.z = 0.02 + step * 0.03;
				feet[1].position.z = 0.02 - step * 0.03;
			}
			body.rotation.z = step * 0.05;
			body.position.y = Math.abs(step) * 0.012;
			sparks.visible = view.column !== 1 || true;
			sparks.rotation.y = step * 0.2;
		},
	};
}
