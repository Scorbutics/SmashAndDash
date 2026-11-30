// The lines of Nidoran (29 Nidoran F, 30 Nidorina, 31 Nidoqueen ; 32 Nidoran M, 33 Nidorino, 34 Nidoking), in the
// manner of Cube World : the young ones on four stubby legs, a big head with its great ears (their inside coloured), red
// eyes, the teeth, the horn and the spikes of the back ; the last ones standing on two thick legs, the plates of the
// belly, the thick arms, the heavy tail. The species give their colours and sizes
import { v, group, block, paint, ball, oval, spike, eye, taper, scene } from "./kit_kanto.js";

// A great ear : a flat leaf, its inside coloured on both faces' front, jagged at its tip
function ear(THREE, S, head, side, o) {
	const g = group(THREE, head, [side * o.at[0], o.at[1], o.at[2]], [-(o.back ?? 0.2), side * (o.yaw ?? 0.45), -side * o.lean]);
	spike(THREE, S, g, o.width, o.height, o.color, [0, 0, 0], [0, 1, 0], 4, 0.35);
	spike(THREE, S, g, o.width * 0.62, o.height * 0.74, o.inner, [0, o.height * 0.06, o.width * 0.2], [0, 1, 0], 4, 0.18);
	if (o.notch) spike(THREE, S, g, o.width * 0.45, o.height * 0.5, o.color, [side * o.width * 0.25, o.height * 0.22, -0.01], [side * 0.8, 0.75, 0], 4, 0.35);
	return g;
}

function face(THREE, S, head, o) {
	const { w, h, d, color, k } = o;
	const front = d / 2;
	block(S, head, [w, h, d], color, [0, 0, 0], [0, 0, 0], 0.42);
	// The muzzle, the nose, the mouth
	block(S, head, [w * 0.56, h * 0.4, d * 0.36], color, [0, -h * 0.22, front * 0.95], [0, 0, 0], 0.46);
	const tip = front * 0.95 + d * 0.18;
	for (const x of [-1, 1]) paint(S, head, [0.025 * k, 0.02 * k, 0.015], o.deep, [x * w * 0.09, -h * 0.13, tip]);
	paint(S, head, [w * 0.24, 0.018 * k, 0.015], "#4a2448", [0, -h * 0.28, tip + 0.002]);
	// The buck teeth
	for (const x of [-1, 1]) block(S, head, [0.045 * k, 0.065 * k, 0.03], "#fbf8ef", [x * 0.028 * k, -h * 0.28 - 0.04 * k, tip - 0.01], [0, 0, 0], 0.2);
	for (const side of [-1, 1]) {
		eye(THREE, S, head, [side * w * 0.29, h * 0.07, front + 0.004], { w: 0.09 * k, h: 0.11 * k, color: "#e0303c", pupil: "#40101c", white: o.sclera, yaw: side * 0.36 });
		paint(S, head, [0.12 * k, 0.03 * k, 0.035], o.deep, [side * w * 0.29, h * 0.07 + 0.08 * k, front], [0, side * 0.36, side * (o.frown ?? 0.1)]);
	}
}

// The young ones : "o" : { name, unit, big, color, deep, spot, inner, belly, ear : { width, height, lean }, horn : length,
// spikes : count, tusk, bulk }
export function buildYoung(THREE, S, options, o) {
	const root = new THREE.Group();
	const body = group(THREE, root);
	const b = o.bulk;
	const legs = [];
	for (const [side, front] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = group(THREE, body);
		block(S, leg, [0.14 * b, 0.17, 0.15 * b], o.deep, [0, 0.085, 0]);
		for (const x of [-0.035, 0.035]) paint(S, leg, [0.04, 0.045, 0.02], "#fbf8ef", [x, 0.028, 0.075 * b]);
		leg.userData.base = [side * 0.2 * b, 0, front > 0 ? 0.13 : -0.24 * b];
		leg.position.set(...leg.userData.base);
		legs.push(leg);
	}
	block(S, body, [0.49 * b, 0.31 * b, 0.46 * b], o.color, [0, 0.12 + 0.155 * b, -0.08], [0, 0, 0], 0.46);
	block(S, body, [0.24 * b, 0.15, 0.1], o.belly, [0, 0.2, -0.08 + 0.21 * b], [0, 0, 0], 0.45);
	// The spots of the hide
	const top = 0.12 + 0.31 * b;
	for (const [x, y, z] of [[-0.245 * b, 0.12 + 0.19 * b, -0.18], [0.245 * b, 0.12 + 0.15 * b, -0.05], [0.245 * b, 0.12 + 0.2 * b, -0.23]]) oval(S, body, [0.014, 0.045, 0.055], o.spot, [x, y, z]);
	for (const x of [-1, 1]) oval(S, body, [0.05, 0.05, 0.014], o.spot, [x * 0.09, 0.12 + 0.18 * b, -0.08 - 0.23 * b]);
	// The spikes of the back
	for (let i = 0; i < o.spikes; i++) {
		const z = -0.06 - i * 0.37 * b / Math.max(1, o.spikes - 1);
		spike(THREE, S, body, 0.065, o.spikeHeight * (1 - i * 0.1), o.spikeColor, [0, top - 0.04, z], [0, 1, -0.55], 4, 1);
		if (o.sideSpikes) for (const x of [-1, 1]) spike(THREE, S, body, 0.05, o.spikeHeight * 0.75, o.spikeColor, [x * 0.12 * b, top - 0.07, z - 0.03], [x * 0.7, 1, -0.5]);
	}
	const tail = group(THREE, body, [0, 0.12 + 0.18 * b, -0.08 - 0.22 * b]);
	spike(THREE, S, tail, 0.09 * b, 0.22 * b, o.color, [0, 0, 0], [0, 0.45, -1]);

	const head = group(THREE, body, [0, o.headY, o.headZ]);
	const w = 0.46 * o.head, h = 0.37 * o.head, d = 0.35 * o.head;
	face(THREE, S, head, { w, h, d, color: o.color, deep: o.deep, k: o.head, sclera: null, frown: o.frown });
	for (const side of [-1, 1]) ear(THREE, S, head, side, { ...o.ear, at: [w * 0.38, h * 0.3, -0.04], color: o.color, inner: o.inner });
	if (o.horn) spike(THREE, S, head, 0.05 + o.horn * 0.1, o.horn, o.hornColor, [0, h * 0.4, d * 0.28], [0, 1, 0.45]);
	if (o.tuft) for (const [x, z] of [[-0.06, -0.05], [0.06, -0.05], [0, -0.13]]) spike(THREE, S, head, 0.045, o.tuft, o.spikeColor, [x * o.head, h * 0.44, z], [x, 1, -0.5]);
	if (o.whiskers) for (const side of [-1, 1]) for (const dy of [0, -0.06]) paint(S, head, [0.09, 0.014, 0.014], o.deep, [side * (w * 0.36), -h * 0.22 + dy, d * 0.55], [0, side * 0.5, side * dy * 3]);

	return scene(S, root, options, o, (step) => {
		for (let i = 0; i < 4; i++) {
			const [x, y, z] = legs[i].userData.base;
			const phase = i === 0 || i === 3 ? 1 : -1;
			legs[i].position.set(x, y + (step * phase > 0 ? 0.045 : 0), z + step * phase * 0.075);
		}
		body.position.y = step === 0 ? 0 : 0.035;
		head.rotation.z = -step * 0.06;
		tail.rotation.y = step * 0.35;
	});
}

// The last ones : "o" : { name, unit, big, color, deep, inner, belly, plate, ear, horn, spikeColor, male }
export function buildRoyal(THREE, S, options, o) {
	const root = new THREE.Group();
	const body = group(THREE, root);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = group(THREE, body);
		block(S, leg, [0.22, 0.25, 0.23], o.color, [0, 0.19, -0.01]);
		block(S, leg, [0.21, 0.12, 0.29], o.deep, [0, 0.06, 0.04]);
		for (const x of [-0.055, 0.055]) spike(THREE, S, leg, 0.032, 0.08, "#fbf8ef", [x, 0.045, 0.16], [0, -0.15, 1]);
		legs.push(leg);
	}
	const torso = group(THREE, body, [0, 0.46, -0.03]);
	block(S, torso, [0.48, 0.43, 0.37], o.color, [0, 0, 0], [0.1, 0, 0], 0.44);
	// The plates of the belly
	block(S, torso, [0.34, 0.32, 0.1], o.belly, [0, -0.045, 0.165], [0.1, 0, 0], 0.46);
	for (const y of [0.02, -0.07]) paint(S, torso, [0.25, 0.022, 0.015], o.plate, [0, y - 0.025, 0.222 + y * 0.1]);
	if (o.chest) for (const x of [-1, 1]) block(S, torso, [0.17, 0.12, 0.09], o.chest, [x * 0.095, 0.11, 0.18], [0.1, x * 0.2, -x * 0.2], 0.48);
	// The spikes of the back
	for (let i = 0; i < 4; i++) {
		spike(THREE, S, torso, 0.07, o.spikeHeight * (1 - Math.abs(i - 1) * 0.12), o.spikeColor, [0, 0.19 - i * 0.12, -0.15 - Math.min(i, 2) * 0.015], [0, 0.75 - i * 0.2, -1]);
	}
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = group(THREE, body, [side * 0.28, 0.58, 0.0]);
		block(S, arm, [0.15, 0.24, 0.16], o.color, [side * 0.035, -0.08, 0.03], [-0.35, 0, side * 0.42]);
		block(S, arm, [0.13, 0.12, 0.16], o.color, [side * 0.08, -0.18, 0.12]);
		for (const x of [-0.035, 0.035]) spike(THREE, S, arm, 0.025, 0.07, "#fbf8ef", [side * 0.08 + x, -0.2, 0.19], [0, -0.35, 1]);
		if (o.male) spike(THREE, S, arm, 0.05, 0.13, o.spikeColor, [side * 0.09, 0.0, -0.02], [side, 0.7, -0.4]);
		arms.push(arm);
	}
	const tail = group(THREE, body, [0, 0.31, -0.17]);
	const curve = taper(THREE, S, tail, [[0, 0.02, 0], [0.02, -0.13, -0.16], [0.14, -0.19, -0.34], [0.3, -0.18, -0.4]], (t) => 0.14 - t * 0.11, o.color);
	for (const t of [0.35, 0.65]) {
		const at = curve.getPointAt(t);
		spike(THREE, S, tail, 0.05, 0.12, o.spikeColor, [at.x, at.y + 0.1 - t * 0.07, at.z], [0, 1, -0.4]);
	}

	const head = group(THREE, body, [0, 0.84, 0.09]);
	const w = 0.44, h = 0.32, d = 0.33;
	face(THREE, S, head, { w, h, d, color: o.color, deep: o.deep, k: 0.92, sclera: "#fbf8ef", frown: o.frown });
	for (const side of [-1, 1]) ear(THREE, S, head, side, { ...o.ear, at: [w * 0.37, h * 0.22, -0.05], color: o.color, inner: o.inner });
	spike(THREE, S, head, 0.05 + o.horn * 0.1, o.horn, o.hornColor, [0, h * 0.4, d * 0.25], [0, 1, 0.5]);
	spike(THREE, S, head, 0.06, 0.13, o.spikeColor, [0, h * 0.4, -0.08], [0, 1, -0.7]);

	return scene(S, root, options, o, (step) => {
		legs.forEach((leg, i) => {
			const s = step * (i ? -1 : 1);
			leg.position.set((i ? 1 : -1) * 0.17, s > 0 ? 0.055 : 0, s * 0.1);
		});
		arms.forEach((arm, i) => { arm.rotation.x = step * (i ? 1 : -1) * 0.4; });
		body.position.y = step === 0 ? 0 : 0.03;
		body.rotation.z = step * 0.03;
		tail.rotation.y = step * 0.22;
	});
}
