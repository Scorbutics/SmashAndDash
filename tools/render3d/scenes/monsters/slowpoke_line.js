// The line of Ramoloss (79 Ramoloss, 80 Flagadoss), in the manner of Cube World : pink, a big head, the cream muzzle, the
// round ears, the blank eyes, the long tail with its white tip. Ramoloss walks on four legs, its tail up. Flagadoss
// stands upright, a cream belly, the grey shell of Kokiyas biting the end of its tail
import { block, decal, spike, tube, scene } from "./water_parts.js";

const PINK = "#f4808e";
const DEEP = "#b84a60";
const CREAM = "#f8e0a8";

function head(THREE, S, curl) {
	const group = new THREE.Group();
	block(S, group, 0.52, 0.44, 0.4, PINK, 0, 0, 0, 0.45);
	// The muzzle
	block(S, group, 0.44, 0.19, 0.2, CREAM, 0, -0.12, 0.19, 0.48);
	decal(S, group, 0.26, 0.022, 0.03, DEEP, 0, -0.15, 0.287);
	for (const side of [-1, 1]) {
		decal(S, group, 0.028, 0.018, 0.03, DEEP, side * 0.05, -0.075, 0.287);
		// The eyes : white, a small pupil
		decal(S, group, 0.14, 0.14, 0.03, "#ffffff", side * 0.15, 0.06, 0.196, 0.5);
		decal(S, group, 0.05, 0.065, 0.03, "#2c2a26", side * 0.14, 0.055, 0.212);
		// The ears : round, curled
		const ear = new THREE.Group();
		ear.position.set(side * 0.22, 0.22, -0.04);
		ear.rotation.z = -side * 0.55;
		block(S, ear, 0.15, 0.17, 0.09, PINK, 0, 0.04, 0, 0.5);
		decal(S, ear, 0.07, 0.08, 0.02, DEEP, 0, 0.04, 0.05);
		group.add(ear);
	}
	// The tuft
	if (curl) spike(THREE, S, group, 0.07, 0.13, PINK, [0, 0.19, 0.05], [0.2, 1, 0.1]);
	return group;
}

export function slowpoke(THREE, S, options) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const [x, z, phase] of [[-0.19, 0.16, 1], [0.19, 0.16, -1], [-0.2, -0.24, -1], [0.2, -0.24, 1]]) {
		const leg = new THREE.Group();
		leg.position.set(x, 0, z);
		block(S, leg, 0.17, 0.19, 0.19, PINK, 0, 0.095, 0);
		for (const dx of [-0.04, 0.04]) decal(S, leg, 0.035, 0.04, 0.03, "#f8f4ea", dx, 0.035, 0.095);
		leg.userData = { z, phase };
		body.add(leg);
		legs.push(leg);
	}
	block(S, body, 0.46, 0.34, 0.58, PINK, 0, 0.27, -0.08, 0.48);
	const top = head(THREE, S, true);
	top.position.set(0, 0.43, 0.27);
	body.add(top);
	const tail = new THREE.Group();
	tail.position.set(0, 0.3, -0.34);
	body.add(tail);
	const end = tube(THREE, S, tail, [[0, 0, 0], [0, 0.02, -0.18], [0.03, 0.17, -0.3], [0.07, 0.34, -0.29]], (t) => 0.095 - t * 0.035, PINK);
	tube(THREE, S, tail, [end.curve.getPointAt(0.99).toArray(), [0.1, 0.45, -0.25]], (t) => 0.065 - t * 0.02, "#fbf6ee");
	return scene(S, root, options, { name: "ramoloss", unit: 38, big: { span: 1.6, y: 0.4 } }, (step) => {
		for (const leg of legs) {
			const p = leg.userData.phase * step;
			leg.position.z = leg.userData.z + p * 0.08;
			leg.position.y = p > 0 ? 0.035 : 0;
		}
		body.position.y = step === 0 ? 0 : 0.015;
		top.rotation.z = step * 0.09;
		tail.rotation.y = step * 0.4;
	});
}

export function slowbro(THREE, S, options) {
	const SHELL = "#a8aec4";
	const SHELL_DEEP = "#6c708c";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.16, 0, 0);
		block(S, leg, 0.18, 0.2, 0.19, PINK, 0, 0.14, 0);
		block(S, leg, 0.21, 0.09, 0.27, PINK, 0, 0.045, 0.05);
		for (const dx of [-0.055, 0.055]) decal(S, leg, 0.04, 0.04, 0.03, "#f8f4ea", dx, 0.045, 0.19);
		body.add(leg);
		legs.push(leg);
	}
	block(S, body, 0.5, 0.48, 0.38, PINK, 0, 0.45, 0, 0.48);
	block(S, body, 0.36, 0.36, 0.1, CREAM, 0, 0.41, 0.17, 0.48);
	for (const y of [0.46, 0.36]) decal(S, body, 0.26, 0.018, 0.02, "#d0a860", 0, y, 0.222);
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.27, 0.58, 0.03);
		const upper = block(S, arm, 0.13, 0.31, 0.14, PINK, side * 0.07, -0.12, 0.02);
		upper.rotation.z = side * 0.55;
		for (const dx of [-0.035, 0.035]) decal(S, arm, 0.035, 0.05, 0.035, "#f8f4ea", side * 0.14 + dx, -0.25, 0.08);
		body.add(arm);
		arms.push(arm);
	}
	const top = head(THREE, S, false);
	top.position.set(0, 0.87, 0.02);
	body.add(top);
	// The tail, out to a side behind, and the shell biting its end : a coil of stepped blocks, spikes
	const tail = new THREE.Group();
	tail.position.set(0, 0.3, -0.15);
	body.add(tail);
	tube(THREE, S, tail, [[0, 0, 0], [0.04, -0.1, -0.18], [0.1, -0.11, -0.32]], (t) => 0.1 - t * 0.03, PINK);
	const shell = new THREE.Group();
	shell.position.set(0.14, 0.0, -0.47);
	tail.add(shell);
	block(S, shell, 0.42, 0.36, 0.32, SHELL, 0, 0, 0, 0.5);
	block(S, shell, 0.32, 0.12, 0.26, SHELL_DEEP, 0, 0.15, -0.03, 0.5);
	block(S, shell, 0.25, 0.12, 0.2, SHELL, 0, 0.23, -0.05, 0.5);
	block(S, shell, 0.14, 0.1, 0.12, SHELL_DEEP, 0, 0.31, -0.07, 0.5);
	for (const [x, y, dx, dy] of [[0.19, 0.05, 1, 0.4], [-0.19, 0.05, -1, 0.4], [0.18, -0.09, 1, -0.2], [-0.18, -0.09, -1, -0.2], [0, 0.33, 0, 1]]) {
		spike(THREE, S, shell, 0.07, 0.17, "#e4e8f4", [x, y, -0.04], [dx, dy, -0.3]);
	}
	// The eyes of the shell
	for (const side of [-1, 1]) {
		decal(S, shell, 0.07, 0.08, 0.025, "#ffffff", side * 0.1, 0.03, -0.164);
		decal(S, shell, 0.035, 0.05, 0.025, "#2c2a26", side * 0.095, 0.025, -0.178);
	}
	return scene(S, root, options, { name: "flagadoss", unit: 35, big: { span: 1.85, y: 0.55 } }, (step) => {
		legs[0].position.z = step * 0.1;
		legs[1].position.z = -step * 0.1;
		legs[0].position.y = step < 0 ? 0.02 : (step > 0 ? -0.035 : 0);
		legs[1].position.y = step > 0 ? 0.02 : (step < 0 ? -0.035 : 0);
		body.position.y = step === 0 ? 0 : 0.035;
		body.rotation.z = step * 0.06;
		arms[0].rotation.x = step * 0.4;
		arms[1].rotation.x = -step * 0.4;
		top.rotation.z = -step * 0.1;
		tail.rotation.y = step * 0.3;
	});
}
