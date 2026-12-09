// Saquedeneu : a ball of tangled blue vines, two big eyes peering out of the dark, two red boots. Its walk : the boots
// in turn, the vines swinging
import { sheet, turn, step as stepOf } from "./common.js";
import { ellipsoid, decal, oval, tube, lit } from "./surface.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = S.box(0.2, 0.14, 0.3, "#e2463a", 0.48);
		foot.position.set(side * 0.18, 0.07, 0.07);
		root.add(foot);
		feet.push(foot);
	}
	const ball = new THREE.Group();
	ball.position.y = 0.52;
	body.add(ball);
	const R = 0.39;
	ball.add(lit(S.blob(R, R * 0.95, R, "#1c3c68"), "#2c5688"));
	// The vines : arcs of tubes around the ball (a seeded tangle), none over the face
	const rand = S.random(114);
	const vines = new THREE.Group();
	ball.add(vines);
	const face = new THREE.Vector3(0, -0.07, 1).normalize();
	// (In the face : an oval wider than tall)
	const inFace = (p) => p.z > 0 && (p.x / 0.7) ** 2 + ((p.y + 0.07) / 0.45) ** 2 < 1;
	const colors = ["#2c6cb4", "#3884c8", "#245494"];
	let made = 0;
	for (let i = 0; made < 64 && i < 900; i++) {
		// (The starts spread over the sphere, their heading random)
		const k = (made + 0.5) / 64;
		const y = 1 - 2 * k, a = made * 2.39996;
		const start = new THREE.Vector3(Math.cos(a) * Math.sqrt(1 - y * y), y, Math.sin(a) * Math.sqrt(1 - y * y));
		const axis = new THREE.Vector3(rand() - 0.5, rand() - 0.5, rand() - 0.5).cross(start).normalize();
		const sweep = 0.9 + rand() * 0.8;
		const points = [];
		let run = [];
		for (let j = 0; j <= 14; j++) {
			const t = j / 14 - 0.5;
			const p = start.clone().applyAxisAngle(axis, t * sweep);
			if (inFace(p)) { if (run.length > points.length) points.splice(0, points.length, ...run); run = []; continue; }
			const out = R * (1.02 + 0.09 * Math.cos(t * Math.PI) * (0.5 + rand() * 0.2));
			run.push([p.x * out, p.y * out * 0.95, p.z * out]);
		}
		if (run.length > points.length) points.splice(0, points.length, ...run);
		if (points.length < 5) { if (i % 3 === 2) made++; continue; }
		const vine = tube(THREE, S, points, 0.036, colors[made % 3]);
		vine.traverse((m) => { if (m.isMesh) lit(m, "#68b0e8"); });
		vines.add(vine);
		made++;
	}
	// Two loose ends on top
	vines.add(tube(THREE, S, [[0.05, 0.36, 0], [0.12, 0.5, 0.02], [0.24, 0.48, 0.04], [0.28, 0.4, 0.05]], 0.034, "#4a8cc8"));
	vines.add(tube(THREE, S, [[-0.08, 0.35, -0.05], [-0.16, 0.47, -0.06], [-0.27, 0.45, -0.02]], 0.034, "#3d76b8"));
	S.ink(vines, 0.6);
	vines.traverse((m) => { m.userData.noInk = true; });
	// The eyes in the dark
	const surface = ellipsoid(THREE, R * 1.04, R, R * 1.04);
	const on = (points, color, x, y, lift) => decal(THREE, S, ball, surface, points, color, [x, y, Math.sqrt(R * R - x * x - y * y)], { lift });
	on(oval(0.25, 0.15), "#101c30", 0, -0.03, 0.004);
	for (const side of [-1, 1]) {
		on(oval(0.092, 0.105), "#ffffff", side * 0.105, -0.025, 0.012);
		on(oval(0.04, 0.055), "#161018", side * 0.085, -0.035, 0.019);
		on(oval(0.014, 0.018), "#ffffff", side * 0.085 - 0.014, -0.012, 0.026);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "saquedeneu", 38, options, { span: 1.65, y: 0.48 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.set(-0.18, 0.07 + Math.max(0, step) * 0.08, 0.07 + step * 0.12);
			feet[1].position.set(0.18, 0.07 + Math.max(0, -step) * 0.08, 0.07 - step * 0.12);
			body.position.y = step === 0 ? 0 : 0.06;
			ball.rotation.z = step * 0.13;
			ball.scale.set(1, step === 0 ? 1 : 1.04, 1);
		},
	};
}
