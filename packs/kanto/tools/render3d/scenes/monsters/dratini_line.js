// The line of Minidraco (147 Minidraco, 148 Draco, 149 Dracolosse), in the manner of Cube World : the two blue dragons
// serpents coiled on the ground and rising to a soft head, white wings for ears, a white belly (Draco : its horn, the blue
// orbs of its neck and tail) ; Dracolosse : the big orange dragon on two legs, cream belly, small teal wings, antennae.
// The walk : the serpents sway (three bodies built, one per step) ; Dracolosse steps and beats its wings
import { v, group, block, paint, ball, oval, spike, eye, taper, scene } from "./kit_kanto.js";

const BELLY = "#f0f2fc";

// A wing for an ear : three white feathers swept back, flat
function feathers(THREE, S, head, side, at, k) {
	const g = group(THREE, head, [side * at[0], at[1], at[2]], [-0.3, side * 0.35, -side * 0.55]);
	for (const [angle, h] of [[0, 0.3], [0.45, 0.23], [0.9, 0.16]]) {
		const feather = group(THREE, g, [0, 0, 0], [0, 0, -side * angle]);
		spike(THREE, S, feather, 0.075 * k, h * k, "#f4f6ff", [0, 0, -angle * 0.02], [0, 1, 0], 6, 0.35);
	}
}

// "o" : { name, unit, big, blue, deep, points(sway), thick, head : its height, k : the head scale, dragonair }
function buildSerpent(THREE, S, options, o) {
	const root = new THREE.Group();
	const bodies = [];
	for (const sway of [1, 0, -1]) {
		const body = group(THREE, root);
		const points = o.points(sway);
		const radius = (t) => 0.025 + o.thick * Math.min(1, t / 0.5) - (t > 0.75 ? (t - 0.75) * o.thick * 0.7 : 0);
		const curve = taper(THREE, S, body, points, radius, o.blue);
		// The belly : a white band on the front of the rising body
		const front = (t) => {
			const tangent = curve.getTangentAt(t);
			const toward = new THREE.Vector3(0, -0.2, 1);
			return curve.getPointAt(t).add(toward.addScaledVector(tangent, -toward.dot(tangent)).normalize().multiplyScalar(radius(t) * 0.4));
		};
		const belly = [];
		for (let i = 0; i <= 10; i++) belly.push(front(0.55 + i * 0.044).toArray());
		taper(THREE, S, body, belly, (t) => radius(0.55 + t * 0.44) * (0.42 + 0.4 * Math.sin(Math.PI * (0.1 + 0.8 * t))), BELLY);
		const neck = curve.getPointAt(1);
		const head = group(THREE, body, [neck.x, neck.y + 0.1, neck.z + 0.05], [0, sway * 0.12, -sway * 0.08]);
		head.scale.setScalar(o.k);
		block(S, head, [0.42, 0.34, 0.38], o.blue, [0, 0, 0], [0, 0, 0], 0.48);
		block(S, head, [0.26, 0.18, 0.19], BELLY, [0, -0.075, 0.18], [0, 0, 0], 0.48);
		for (const x of [-1, 1]) {
			eye(THREE, S, head, [x * 0.13, 0.03, 0.188], { w: 0.085, h: 0.125, color: o.eye, pupil: "#180c20", white: o.dragonair ? "#fbf8ef" : null, yaw: x * 0.38 });
			paint(S, head, [0.022, 0.018, 0.012], "#50508c", [x * 0.04, -0.045, 0.277]);
			feathers(THREE, S, head, x, [0.18, 0.06, -0.06], o.wings);
		}
		paint(S, head, [0.08, 0.015, 0.012], "#50508c", [0, -0.115, 0.275]);
		if (o.dragonair) {
			// The horn, the blue orbs : under the chin and at the tip of the tail
			spike(THREE, S, head, 0.055, 0.19, "#f4f6ff", [0, 0.14, 0.1], [0, 1, 0.45], 10);
			const orb = (at, r) => {
				ball(S, body, [r, r, r], "#0c28a8", at);
				oval(S, body, [r * 0.26, r * 0.26, r * 0.15], "#c8e4ff", [at[0] - r * 0.3, at[1] + r * 0.4, at[2] + r * 0.86]);
			};
			const chin = front(0.88);
			orb([chin.x, chin.y - 0.01, chin.z + radius(0.88) * 0.7], 0.085);
			for (const t of [0.02, 0.13]) orb(curve.getPointAt(t).toArray(), radius(t) + 0.048 - t * 0.1);
		} else {
			ball(S, head, [0.058, 0.058, 0.05], BELLY, [0, 0.075, 0.185]);
		}
		bodies.push(body);
	}
	return scene(S, root, options, o, (step) => {
		bodies.forEach((body, i) => { body.visible = i === 1 - step; });
	});
}

export function buildMinidraco(THREE, S, options) {
	return buildSerpent(THREE, S, options, {
		name: "minidraco", unit: 37, big: { span: 1.5, y: 0.42 }, blue: "#5450f0", eye: "#6c2c80", thick: 0.12, k: 1.08, wings: 1.05, dragonair: false,
		points: (sway) => [
			[0.46, 0.06, 0.12 + sway * 0.08], [0.38, 0.08, -0.14], [0.08 + sway * 0.04, 0.1, -0.3], [-0.2 - sway * 0.07, 0.12, -0.14],
			[-0.12 - sway * 0.05, 0.15, 0.08], [sway * 0.04, 0.26, 0.04], [sway * 0.08, 0.42, -0.05], [-sway * 0.03, 0.6, 0.0],
		],
	});
}

export function buildDraco(THREE, S, options) {
	return buildSerpent(THREE, S, options, {
		name: "draco", unit: 36, big: { span: 2.1, y: 0.65 }, blue: "#0880ff", eye: "#50247c", thick: 0.13, k: 1.0, wings: 1.12, dragonair: true,
		points: (sway) => [
			[0.55, 0.62 + sway * 0.04, -0.05], [0.64, 0.38, -0.08 - sway * 0.06], [0.54, 0.14, -0.14], [0.2, 0.11, -0.36 - sway * 0.04],
			[-0.22 - sway * 0.06, 0.12, -0.26], [-0.34 - sway * 0.07, 0.14, 0.08], [-0.06, 0.18, 0.22], [0.1 + sway * 0.1, 0.36, 0.04],
			[-0.04 + sway * 0.1, 0.6, -0.12], [-0.06 - sway * 0.02, 0.82, -0.08], [-sway * 0.05, 1.0, 0.02],
		],
	});
}

export function buildDracolosse(THREE, S, options) {
	const ORANGE = "#f48c14", DEEP = "#c86404", CREAM = "#fbe4a8", TEAL = "#14887c";
	const root = new THREE.Group();
	const body = group(THREE, root);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = group(THREE, body);
		block(S, leg, [0.24, 0.27, 0.26], ORANGE, [0, 0.19, -0.01]);
		block(S, leg, [0.22, 0.12, 0.3], ORANGE, [0, 0.06, 0.04]);
		for (const x of [-0.06, 0.06]) spike(THREE, S, leg, 0.03, 0.07, "#fbf8ef", [x, 0.045, 0.17], [0, -0.15, 1]);
		legs.push(leg);
	}
	const torso = group(THREE, body, [0, 0.49, -0.02]);
	block(S, torso, [0.55, 0.52, 0.45], ORANGE, [0, 0, 0], [0.06, 0, 0], 0.5);
	block(S, torso, [0.39, 0.39, 0.12], CREAM, [0, -0.05, 0.19], [0.06, 0, 0], 0.5);
	for (const y of [0.05, -0.04, -0.13]) paint(S, torso, [0.26 - Math.abs(y + 0.04) * 0.5, 0.018, 0.012], "#c89850", [0, y - 0.01, 0.255 + y * 0.05]);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = group(THREE, body, [side * 0.28, 0.65, 0.07]);
		block(S, arm, [0.13, 0.23, 0.14], ORANGE, [side * 0.045, -0.08, 0.05], [-0.55, 0, side * 0.45]);
		ball(S, arm, [0.075, 0.07, 0.075], ORANGE, [side * 0.095, -0.17, 0.12]);
		for (const x of [-0.03, 0.03]) spike(THREE, S, arm, 0.022, 0.055, "#fbf8ef", [side * 0.095 + x, -0.2, 0.17], [0, -0.35, 1]);
		arms.push(arm);
	}
	// The wings : small, their bones orange at the top, teal membranes in scallops
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = group(THREE, body, [side * 0.18, 0.67, -0.22]);
		const shape = (points, depth, color, z) => {
			const outline = new THREE.Shape(points.map(([x, y]) => new THREE.Vector2(x * side, y)));
			const geometry = new THREE.ExtrudeGeometry(outline, { depth, bevelEnabled: false });
			geometry.computeVertexNormals();
			const mesh = S.part(geometry, color, { side: THREE.DoubleSide });
			mesh.position.z = z;
			wing.add(mesh);
		};
		shape([[0, -0.05], [0.1, 0.2], [0.33, 0.34], [0.56, 0.3], [0.45, 0.17], [0.47, 0.04], [0.33, 0.07], [0.28, -0.08], [0.16, 0.0], [0.07, -0.13]], 0.025, TEAL, -0.012);
		taper(THREE, S, wing, [[0, -0.02, 0], [side * 0.1, 0.19, 0], [side * 0.33, 0.34, 0], [side * 0.57, 0.3, 0]], (t) => 0.05 - t * 0.035, ORANGE);
		wings.push(wing);
	}
	const tail = group(THREE, body, [0, 0.33, -0.2]);
	taper(THREE, S, tail, [[0, 0.02, 0], [0.03, -0.13, -0.2], [0.18, -0.19, -0.38], [0.38, -0.16, -0.4]], (t) => 0.16 - t * 0.12, ORANGE);

	const head = group(THREE, body, [0, 0.93, 0.07]);
	block(S, head, [0.4, 0.34, 0.36], ORANGE, [0, 0, 0], [0, 0, 0], 0.48);
	block(S, head, [0.27, 0.17, 0.2], ORANGE, [0, -0.07, 0.17], [0, 0, 0], 0.46);
	spike(THREE, S, head, 0.045, 0.13, "#f8c060", [0, 0.15, 0.08], [0, 1, 0.25], 10);
	for (const x of [-1, 1]) {
		eye(THREE, S, head, [x * 0.12, 0.035, 0.18], { w: 0.08, h: 0.115, color: "#1c1820", white: null, yaw: x * 0.38 });
		paint(S, head, [0.022, 0.018, 0.012], "#7c3c08", [x * 0.05, -0.045, 0.272]);
		// The antennae
		taper(THREE, S, head, [[x * 0.11, 0.13, -0.03], [x * 0.18, 0.28, -0.05], [x * 0.28, 0.32, -0.06]], () => 0.024, ORANGE, { segments: 16, sides: 8 });
		ball(S, head, [0.052, 0.052, 0.052], DEEP, [x * 0.29, 0.32, -0.06]);
	}
	paint(S, head, [0.13, 0.016, 0.012], "#7c3c08", [0, -0.11, 0.272]);

	return scene(S, root, options, { name: "dracolosse", unit: 40, big: { span: 2.0, y: 0.66 } }, (step) => {
		legs.forEach((leg, i) => {
			const s = step * (i ? -1 : 1);
			leg.position.set((i ? 1 : -1) * 0.18, s > 0 ? 0.055 : 0, s * 0.1);
		});
		arms.forEach((arm, i) => { arm.rotation.x = step * (i ? 1 : -1) * 0.35; });
		wings.forEach((wing, i) => { wing.rotation.y = (i ? -1 : 1) * (0.25 - Math.abs(step) * 0.4 - (step > 0 ? 0.15 : 0)); });
		body.position.y = step === 0 ? 0 : 0.04;
		tail.rotation.y = step * 0.22;
	});
}
