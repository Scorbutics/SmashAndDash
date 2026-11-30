// The line of Paras (46 Paras, 47 Parasect), in the manner of Cube World : an orange crab of a bug, its big pincers, its
// jointed legs, mushrooms on its back : two small red ones for Paras, one great spotted cap over Parasect (its eyes then
// blank white). They scuttle, the legs in turn. (Not a scene : the pipeline renders the numbered ones.)
import { sheet, turn, step as stepOf } from "./common.js";
import { chain, accent, block, spike } from "./winged_parts.js";

const ORANGE = "#f0600c", DEEP = "#b8420a", CLAW = "#fa7014", TIP = "#f8e4c0";
const CAP = "#dc2c54", SPOT = "#f8cc40", STALK = "#f0d8a8";

function legs(THREE, S, body, rows, width) {
	const list = [];
	rows.forEach(([z, reach], i) => {
		for (const side of [-1, 1]) {
			const leg = new THREE.Group();
			leg.position.set(side * width, 0.2, z);
			chain(THREE, S, leg, [[0, 0, 0], [side * reach * 0.65, 0.05, 0], [side * reach, -0.17, 0.01]], 0.09, DEEP, 0.06);
			body.add(leg);
			list.push({ leg, side, phase: (i + (side > 0 ? 1 : 0)) % 2 ? 1 : -1, z });
		}
	});
	return list;
}

function claws(THREE, S, body, x, y, z, size) {
	const list = [];
	for (const side of [-1, 1]) {
		const claw = new THREE.Group();
		claw.position.set(side * x, y, z);
		chain(THREE, S, claw, [[-side * 0.07, 0.04, -0.14], [side * 0.03, 0.02, 0.0]], 0.11 * size, DEEP);
		const hand = new THREE.Group();
		hand.position.set(side * 0.04, 0.0, 0.07);
		hand.rotation.y = side * 0.2;
		hand.scale.setScalar(size);
		block(S, hand, [0.18, 0.17, 0.19], CLAW, [0, 0, 0]);
		spike(THREE, S, hand, [side * 0.05, 0.02, 0.05], [-side * 0.03, -0.0, 0.27], 0.07, CLAW);
		spike(THREE, S, hand, [-side * 0.06, -0.05, 0.05], [-side * 0.07, -0.1, 0.2], 0.045, TIP);
		claw.add(hand);
		body.add(claw);
		list.push(claw);
	}
	return list;
}

function scuttle(THREE, S, root, body, walkers, hands) {
	return (view) => {
		turn(S, root, view);
		const step = stepOf(view);
		for (const { leg, phase, side, z } of walkers) {
			const s = step * phase;
			leg.position.z = z + s * 0.06;
			leg.rotation.z = s > 0 ? side * 0.3 : 0;
		}
		hands.forEach((claw, i) => { claw.rotation.x = -(i === 0 ? step : -step) * 0.25; });
		body.position.y = step === 0 ? 0 : 0.025;
		body.rotation.z = step * 0.05;
	};
}

// A mushroom : its stalk, its domed cap, the yellow spots
function mushroom(THREE, S, radius, height, spots) {
	const group = new THREE.Group();
	const profile = [[0.001, -0.03], [radius * 0.82, -0.03], [radius, 0.03], [radius * 0.88, height * 0.42], [radius * 0.55, height * 0.8], [radius * 0.28, height * 0.98], [0.001, height]];
	const geometry = new THREE.LatheGeometry(profile.map(([x, y]) => new THREE.Vector2(x, y)), 14);
	geometry.computeVertexNormals();
	group.add(S.part(geometry, CAP));
	const curve = (t) => {
		const i = Math.min(profile.length - 2, 2 + Math.floor(t * (profile.length - 3)));
		const f = Math.min(1, t * (profile.length - 3) - (i - 2));
		return [profile[i][0] + (profile[i + 1][0] - profile[i][0]) * f, profile[i][1] + (profile[i + 1][1] - profile[i][1]) * f];
	};
	for (const [t, angle, size] of spots) {
		const [r, y] = curve(t);
		const [r2, y2] = curve(Math.min(1, t + 0.05));
		const spot = new THREE.Group();
		spot.position.set(Math.sin(angle) * r, y, Math.cos(angle) * r);
		spot.rotation.order = "YXZ";
		spot.rotation.set(-Math.atan2(r - r2, y2 - y), angle, 0);
		accent(S, spot, size, size * 0.75, 0.035, SPOT, 0, 0, 0.008);
		group.add(spot);
	}
	return group;
}

export function paras(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	block(S, body, [0.46, 0.28, 0.5], ORANGE, [0, 0.25, -0.1]);
	for (const z of [-0.18, -0.3]) block(S, body, [0.47, 0.285, 0.025], DEEP, [0, 0.25, z]);
	const head = new THREE.Group();
	head.position.set(0, 0.3, 0.2);
	body.add(head);
	head.add(S.box(0.44, 0.34, 0.28, ORANGE, 0.45));
	for (const side of [-1, 1]) {
		const white = S.blob(0.095, 0.115, 0.06, "#ffffff", { flat: true });
		white.position.set(side * 0.12, 0.02, 0.125);
		white.rotation.y = side * 0.25;
		head.add(white);
		accent(S, head, 0.06, 0.09, 0.03, S.PAL.black, side * 0.11, 0.01, 0.19, 0, side * 0.2);
		accent(S, head, 0.025, 0.03, 0.02, "#ffffff", side * 0.11 - 0.012, 0.035, 0.21);
		spike(THREE, S, head, [side * 0.05, -0.12, 0.12], [side * 0.03, -0.21, 0.17], 0.035, TIP);
	}
	const caps = [];
	for (const side of [-1, 1]) {
		const stem = new THREE.Group();
		stem.position.set(side * 0.2, 0.37, -0.1);
		stem.rotation.z = -side * 0.42;
		block(S, stem, [0.09, 0.14, 0.09], STALK, [0, 0.05, 0]);
		const cap = mushroom(THREE, S, 0.18, 0.17, [[0.35, 0.2, 0.08], [0.4, 2.2, 0.07], [0.35, -2.0, 0.07], [0.9, 0.9, 0.07], [0.5, -0.8, 0.06]]);
		cap.position.y = 0.12;
		stem.add(cap);
		body.add(stem);
		caps.push(stem);
	}
	const walkers = legs(THREE, S, body, [[0.04, 0.22], [-0.2, 0.22]], 0.18);
	const hands = claws(THREE, S, body, 0.27, 0.17, 0.27, 1);
	S.ink(root);
	return { root, views: sheet(S, "paras", 40, options, { span: 1.6, y: 0.35 }), pose: scuttle(THREE, S, root, body, walkers, hands) };
}

export function parasect(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	block(S, body, [0.5, 0.25, 0.62], DEEP, [0, 0.23, -0.06]);
	const head = new THREE.Group();
	head.position.set(0, 0.25, 0.31);
	body.add(head);
	head.add(S.box(0.44, 0.27, 0.3, ORANGE, 0.45));
	for (const side of [-1, 1]) {
		const white = S.blob(0.095, 0.085, 0.05, "#ffffff", { flat: true });
		white.position.set(side * 0.115, 0.0, 0.14);
		white.rotation.set(0, side * 0.25, side * 0.25);
		head.add(white);
		spike(THREE, S, head, [side * 0.06, -0.08, 0.13], [side * 0.03, -0.18, 0.19], 0.045, TIP);
	}
	const cap = new THREE.Group();
	cap.position.set(0, 0.46, -0.1);
	cap.rotation.x = -0.06;
	block(S, cap, [0.26, 0.2, 0.26], STALK, [0, -0.05, 0]);
	const spots = [[0.2, 0, 0.1], [0.55, 0.55, 0.14], [0.25, 1.15, 0.12], [0.6, -0.7, 0.12], [0.2, -1.3, 0.13], [0.5, 1.9, 0.11], [0.3, 2.65, 0.13], [0.6, 3.14, 0.12],
		[0.2, -2.35, 0.12], [0.55, -2.0, 0.1], [0.92, 0.1, 0.11], [0.15, 0.6, 0.07], [0.15, -0.55, 0.08], [0.85, 2.4, 0.08], [0.82, -2.7, 0.08]];
	cap.add(mushroom(THREE, S, 0.6, 0.5, spots));
	body.add(cap);
	const walkers = legs(THREE, S, body, [[0.12, 0.34], [-0.1, 0.36], [-0.3, 0.32]], 0.22);
	const hands = claws(THREE, S, body, 0.34, 0.19, 0.38, 1.25);
	S.ink(root);
	const move = scuttle(THREE, S, root, body, walkers, hands);
	return {
		root,
		views: sheet(S, "parasect", 40, options, { span: 2.05, y: 0.45 }),
		pose(view) {
			move(view);
			const step = stepOf(view);
			cap.rotation.z = -step * 0.07;
			cap.position.y = 0.46 + (step === 0 ? 0 : 0.025);
		},
	};
}
