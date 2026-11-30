// The foxes of the line of Goupix (37 Goupix, 38 Feunard), in the manner of Cube World : soft blocks on four legs, a big
// head with pointed ears, and their signature : the many tails fanned behind (Goupix : six curled red tails, the three
// curls on its head ; Feunard : nine long golden tails tipped orange, the crest, the red eyes). The walk : a trot, the
// tails swaying. (Not a scene)
import { sheet } from "./common.js";
import { block, flat, ball, taper, spike, irisEyes, curl, quadruped } from "./mammals_kit.js";

export function build37(THREE, S, options) {
	const fur = "#e4642c", deep = "#a8421e", cream = "#f8d8a0", hair = "#d4501e";
	const q = quadruped(THREE, S, {
		leg: [0.11, 0.15, 0.12], legColor: fur, paw: deep, hips: [0.13, 0.13, -0.17], center: 0.08, stride: 0.07,
		torso: { size: [0.36, 0.28, 0.46], color: fur, y: 0.28, z: -0.03 },
		head: { size: [0.52, 0.42, 0.4], color: fur, y: 0.52, z: 0.2 },
	});
	const { head, body, torso } = q;
	block(S, torso, [0.26, 0.18, 0.12], cream, [0, -0.06, 0.2]);
	// The face : the cream muzzle, the nose, the big brown eyes
	block(S, head, [0.22, 0.13, 0.12], cream, [0, -0.12, 0.2]);
	flat(S, head, [0.055, 0.035, 0.03], "#3a201c", [0, -0.085, 0.265]);
	flat(S, head, [0.07, 0.018, 0.02], "#8a2c24", [0, -0.14, 0.263]);
	irisEyes(THREE, S, head, { y: 0.01, spread: 0.14, face: 0.2, size: 1.05, iris: "#6a2c18", pupil: "#24100c" });
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.11, h: 0.26, color: fur, tip: deep, cut: 0.72, inner: "#6a2418", at: [side * 0.18, 0.15, -0.04], rotation: [-0.1, 0, -side * 0.42] });
	}
	// The curls of hair on the head : three locks rolled, one in the middle, one on each side
	for (const [x, k, yaw] of [[0, 1, Math.PI / 2 - 0.3], [-0.15, 0.78, -0.5], [0.15, 0.78, 0.5]]) {
		const lock = new THREE.Group();
		lock.position.set(x, 0.19, 0.12);
		lock.rotation.y = yaw;
		lock.scale.setScalar(k);
		head.add(lock);
		taper(THREE, S, lock, [[0, -0.02, -0.1], [0, 0.08, -0.02], ...curl([0, 0.04, 0.11], 0.095, 1.05, Math.PI / 2 - 0.2, -1)], (t) => 0.07 * (1 - t * 0.65), hair);
	}
	// The six tails : thick, out and up behind, their ends rolled
	const tails = [];
	for (const [i, [yaw, lift, k]] of [[-1.15, 0, 0.9], [-0.7, 0.55, 1], [-0.24, 1, 1.05], [0.24, 1, 1.05], [0.7, 0.55, 1], [1.15, 0, 0.9]].entries()) {
		const tail = new THREE.Group();
		tail.position.set(yaw * 0.07, 0.3, -0.24);
		body.add(tail);
		const fan = new THREE.Group();
		fan.rotation.y = -yaw * 0.9;
		fan.scale.setScalar(k);
		tail.add(fan);
		const high = 0.14 + lift * 0.26;
		taper(THREE, S, fan, [[0, 0, 0.02], [0, high * 0.35, -0.17], [0, high * 0.85, -0.28], ...curl([0, high + 0.13, -0.24], 0.1, 1.0, Math.PI * 0.95, -1)],
			(t) => t < 0.4 ? 0.055 + t * 0.12 : 0.103 * (1 - (t - 0.4) * 1.35), i % 2 ? "#ee8230" : "#d85a26");
		tails.push(tail);
	}
	S.ink(q.root);
	return {
		root: q.root,
		views: sheet(S, "goupix", 37, options, { span: 1.5, y: 0.45 }),
		pose(view) {
			q.pose(view, (step) => tails.forEach((tail, i) => { tail.rotation.y = step * 0.14; tail.rotation.x = (i % 2 ? 1 : -1) * step * 0.08; }));
		},
	};
}

export function build38(THREE, S, options) {
	const fur = "#f4dc8c", deep = "#d8b660", cream = "#fbeec0", tip = "#f2801c";
	const q = quadruped(THREE, S, {
		leg: [0.1, 0.27, 0.12], legColor: fur, paw: cream, hips: [0.13, 0.15, -0.22], center: 0.12, stride: 0.09,
		torso: { size: [0.34, 0.28, 0.54], color: fur, y: 0.42, z: -0.04 },
		head: { size: [0.42, 0.36, 0.36], color: fur, y: 0.77, z: 0.24 },
	});
	const { head, body, torso } = q;
	// The neck and its fluffy chest
	block(S, body, [0.24, 0.32, 0.22], fur, [0, 0.58, 0.18], [0.35, 0, 0]);
	block(S, torso, [0.38, 0.32, 0.22], cream, [0, 0.02, 0.2], [0, 0, 0], 0.5);
	// The long muzzle, the nose, the red eyes
	block(S, head, [0.18, 0.13, 0.2], cream, [0, -0.09, 0.21]);
	flat(S, head, [0.055, 0.035, 0.03], "#3a201c", [0, -0.055, 0.315]);
	flat(S, head, [0.08, 0.016, 0.02], "#8a5030", [0, -0.12, 0.312]);
	irisEyes(THREE, S, head, { y: 0.035, spread: 0.12, face: 0.18, size: 0.92, iris: "#e0302c", pupil: "#6a0c14", tilt: 0.3 });
	for (const side of [-1, 1]) {
		spike(THREE, S, head, { r: 0.1, h: 0.32, color: fur, inner: "#c87830", at: [side * 0.15, 0.13, -0.03], rotation: [-0.15, 0, -side * 0.42] });
	}
	// The crest : a long lock from the forehead falling back
	taper(THREE, S, head, [[0, 0.14, 0.12], [0.02, 0.3, 0.06], [0, 0.32, -0.12], [-0.01, 0.2, -0.28], [0, 0.04, -0.36]], (t) => 0.08 * (1 - t * 0.8) + 0.008, cream);
	for (const side of [-1, 1]) taper(THREE, S, head, [[side * 0.08, 0.16, 0.06], [side * 0.14, 0.25, -0.08], [side * 0.18, 0.16, -0.24]], (t) => 0.05 * (1 - t * 0.8) + 0.006, fur);
	// The nine tails : long, fanned wide and high behind, tipped orange
	const tails = [];
	const fans = [[-1.35, 0.1], [-1.0, 0.42], [-0.68, 0.7], [-0.34, 0.92], [0, 1], [0.34, 0.92], [0.68, 0.7], [1.0, 0.42], [1.35, 0.1]];
	for (const [i, [yaw, lift]] of fans.entries()) {
		const tail = new THREE.Group();
		tail.position.set(yaw * 0.06, 0.46, -0.28);
		body.add(tail);
		const fan = new THREE.Group();
		fan.rotation.y = -yaw * 0.78;
		tail.add(fan);
		const high = 0.16 + lift * 0.48, far = 0.52 - lift * 0.1;
		const points = [[0, 0, 0.02], [0, high * 0.3, -far * 0.45], [0, high * 0.75, -far * 0.82], [0, high + 0.1, -far]];
		const radius = (t) => t < 0.55 ? 0.045 + t * 0.13 : 0.117 * (1 - (t - 0.55) / 0.45) + 0.006;
		taper(THREE, S, fan, points, radius, i % 2 ? fur : deep, { range: [0, 0.64] });
		taper(THREE, S, fan, points, radius, tip, { range: [0.63, 1] });
		tails.push(tail);
	}
	S.ink(q.root);
	return {
		root: q.root,
		views: sheet(S, "feunard", 38, options, { span: 2, y: 0.6 }),
		pose(view) {
			q.pose(view, (step) => tails.forEach((tail, i) => { tail.rotation.y = step * 0.12; tail.rotation.x = (i % 2 ? 1 : -1) * step * 0.09; }));
		},
	};
}
