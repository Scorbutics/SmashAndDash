// Tauros, in the manner of Cube World : a heavy brown bull of soft blocks on four short legs, its shaggy dark mane
// around the neck, the head low, the grey horns curved forward, the three studs on its forehead, and its three tails
// ending in dark tufts. The walk : a heavy trot, the tails whipping
import { sheet } from "./common.js";
import { block, flat, ball, taper, irisEyes, quadruped } from "./mammals_kit.js";

export function build(THREE, S, options = {}) {
	const fur = "#d89430", deep = "#9c6828", mane = "#665050", hoof = "#56484c", horn = "#d4d4dc", pale = "#f0c878";
	const q = quadruped(THREE, S, {
		leg: [0.14, 0.2, 0.15], legColor: deep, paw: hoof, pawSize: 0.085, hips: [0.19, 0.17, -0.26], center: 0.06, stride: 0.09,
		torso: { size: [0.52, 0.42, 0.66], color: fur, y: 0.45, z: -0.05 },
		head: { size: [0.42, 0.38, 0.36], color: fur, y: 0.58, z: 0.43 },
	});
	const { head, body } = q;
	// The mane : shaggy dark clumps in a collar around the neck
	for (const [x, y, z, s] of [
		[0, 0.7, 0.22, 0.17], [-0.19, 0.66, 0.23, 0.15], [0.19, 0.66, 0.23, 0.15], [-0.26, 0.5, 0.24, 0.14], [0.26, 0.5, 0.24, 0.14],
		[-0.2, 0.34, 0.27, 0.13], [0.2, 0.34, 0.27, 0.13], [0, 0.3, 0.3, 0.14],
	]) ball(S, body, [s, s, s * 0.9], mane, [x, y, z], [x, y * 2, 0], { facets: true });
	// The muzzle, the nostrils
	block(S, head, [0.27, 0.17, 0.13], pale, [0, -0.1, 0.19]);
	for (const side of [-1, 1]) flat(S, head, [0.05, 0.04, 0.02], "#4c2c24", [side * 0.065, -0.09, 0.258]);
	flat(S, head, [0.13, 0.018, 0.02], "#6a3420", [0, -0.155, 0.256]);
	irisEyes(THREE, S, head, { y: 0.045, spread: 0.12, face: 0.182, size: 0.82, iris: "#2c1c1c", white: "#fff8ea", tilt: 0.42 });
	for (const side of [-1, 1]) {
		flat(S, head, [0.14, 0.035, 0.03], "#4a2c24", [side * 0.125, 0.125, 0.183], [0, 0, side * 0.42]);
		// the horns : out from the sides, curved up and forward, grey, ridged
		taper(THREE, S, head, [[side * 0.16, 0.1, -0.02], [side * 0.32, 0.12, 0.0], [side * 0.39, 0.24, 0.06], [side * 0.34, 0.37, 0.14]], (t) => 0.062 * (1 - t * 0.88), horn);
		block(S, head, [0.12, 0.07, 0.05], fur, [side * 0.25, -0.04, -0.07], [0, 0, -side * 0.35]);
	}
	// The three studs on the forehead
	for (const y of [0.15, 0.2]) flat(S, head, [0.055, 0.04, 0.025], horn, [0, y + (y > 0.17 ? 0.004 : -0.02), 0.18]);
	flat(S, head, [0.055, 0.055, 0.03], horn, [0, 0.19, 0.1], [-0.9, 0, 0]);
	// The three tails : thin, arched up and over, a dark tuft at each end
	const tails = [];
	for (const [side, high, far] of [[-1, 0.44, 0.36], [0, 0.56, 0.24], [1, 0.44, 0.36]]) {
		const tail = new THREE.Group();
		tail.position.set(side * 0.08, 0.56, -0.36);
		body.add(tail);
		const end = [side * 0.28, high - 0.12, -far + 0.04];
		taper(THREE, S, tail, [[0, 0, 0.02], [side * 0.05, 0.1, -0.16], [side * 0.15, high - 0.14, -far], end], () => 0.028, deep);
		ball(S, tail, [0.07, 0.09, 0.07], mane, [end[0] * 1.05, end[1] + 0.02, end[2] + 0.05], [0.7, 0, -side * 0.5], { facets: true });
		tails.push(tail);
	}
	S.ink(q.root);

	return {
		root: q.root,
		views: sheet(S, "tauros", 40, options, { span: 1.9, y: 0.55 }),
		pose(view) {
			q.pose(view, (step) => {
				head.rotation.x = Math.abs(step) * 0.14;
				tails.forEach((tail, i) => { tail.rotation.y = step * (i === 1 ? 0.4 : 0.25); tail.rotation.x = (i - 1) * step * 0.12; });
			});
		},
	};
}
