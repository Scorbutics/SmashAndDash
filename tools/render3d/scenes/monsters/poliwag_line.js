// The line of Ptitard (60 Ptitard, 61 Têtarte, 62 Tartard), in the manner of Cube World : round blue tadpoles, the white
// belly and its black spiral. Ptitard : a ball on two little feet, big eyes, pink lips, the pale fin of its tail.
// Têtarte : bigger, arms with white gloves, the eyes on bumps on top. Tartard : broad and muscled, stern
import { block, decal, plate, spiral, scene } from "./water_parts.js";

export function poliwag(THREE, S, options) {
	const B = "#3048f4";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		foot.position.set(side * 0.15, 0, 0.06);
		block(S, foot, 0.17, 0.1, 0.24, B, 0, 0.05, 0.02);
		body.add(foot);
		feet.push(foot);
	}
	const ball = new THREE.Group();
	ball.position.y = 0.38;
	body.add(ball);
	block(S, ball, 0.62, 0.58, 0.54, B, 0, 0, 0, 0.5);
	spiral(THREE, S, ball, 0.21, -0.08, 0.25, { turns: 2.0, width: 0.032 });
	S.eyes(THREE, ball, { y: 0.17, spread: 0.15, face: 0.268, size: 1.0, blush: null });
	for (const side of [-1, 1]) decal(S, ball, 0.11, 0.15, 0.015, "#ffffff", side * 0.15, 0.17, 0.258);
	// The lips
	const lips = S.blob(0.065, 0.04, 0.045, "#ee6f9a");
	lips.position.set(0, 0.115, 0.285);
	ball.add(lips);
	// The tail : a stem and its pale fin, upright
	const tail = new THREE.Group();
	tail.position.set(0, -0.03, -0.24);
	ball.add(tail);
	block(S, tail, 0.12, 0.13, 0.2, B, 0, 0, -0.07);
	const fin = plate(THREE, S, tail, [[0, 0.03], [0.07, 0.15], [0.17, 0.22], [0.3, 0.2], [0.37, 0.1], [0.38, -0.02], [0.3, -0.13], [0.17, -0.16], [0.07, -0.11]], 0.035, "#dce6fa");
	fin.rotation.y = Math.PI / 2;
	fin.position.z = -0.1;
	return scene(S, root, options, { name: "ptitard", unit: 36, big: { span: 1.4, y: 0.4 } }, (step) => {
		feet[0].position.z = 0.06 + step * 0.1;
		feet[1].position.z = 0.06 - step * 0.1;
		ball.position.y = 0.38 + (step === 0 ? 0 : 0.05);
		ball.rotation.z = step * 0.1;
		tail.rotation.y = step * 0.55;
	});
}

function frog(THREE, S, options, o) {
	const B = o.blue;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const k = o.k;
	const legs = [];
	for (const side of [-1, 1]) {
		const leg = new THREE.Group();
		leg.position.set(side * 0.18 * k, 0, 0);
		block(S, leg, 0.17, 0.2, 0.18, B, 0, 0.13, -0.01);
		block(S, leg, 0.23, 0.09, 0.3, B, side * 0.02, 0.045, 0.06);
		body.add(leg);
		legs.push(leg);
	}
	const ball = new THREE.Group();
	ball.position.y = 0.48;
	body.add(ball);
	block(S, ball, o.w, 0.62, 0.52, B, 0, 0, 0, 0.5);
	spiral(THREE, S, ball, o.belly, -0.05, 0.245, { turns: 2.3, width: 0.033 });
	// The eyes on their bumps
	for (const side of [-1, 1]) {
		block(S, ball, 0.22, 0.2, 0.22, B, side * 0.18, 0.31, 0.08, 0.5);
		decal(S, ball, 0.14, o.angry ? 0.11 : 0.15, 0.03, "#ffffff", side * 0.17, 0.315, 0.19, 0.5);
		decal(S, ball, 0.065, o.angry ? 0.08 : 0.095, 0.03, "#26242c", side * 0.15, 0.31, 0.207);
		decal(S, ball, 0.025, 0.03, 0.02, "#ffffff", side * 0.15 - 0.012, 0.33, 0.226);
		if (o.angry) {
			const brow = block(S, ball, 0.19, 0.055, 0.06, o.deep, side * 0.17, 0.385, 0.19);
			brow.rotation.z = side * 0.4;
		}
	}
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * (o.w / 2 - 0.03), 0.52, 0.02);
		const upper = block(S, arm, o.arm, 0.3, o.arm, B, side * 0.09, -0.07, 0);
		upper.rotation.z = side * 0.9;
		if (o.angry) block(S, arm, 0.23, 0.2, 0.22, B, side * 0.03, 0.01, 0, 0.5);
		const glove = o.glove;
		block(S, arm, glove, glove, glove, "#f6f6fa", side * 0.21, -0.17, 0.04, 0.46);
		decal(S, arm, 0.015, glove * 0.45, 0.02, "#8a8ea8", side * 0.21, -0.2, 0.04 + glove / 2);
		body.add(arm);
		arms.push(arm);
	}
	return scene(S, root, options, o.view, (step) => {
		legs[0].position.z = step * 0.11;
		legs[1].position.z = -step * 0.11;
		legs[0].position.y = step < 0 ? 0.02 : (step > 0 ? -0.04 : 0);
		legs[1].position.y = step > 0 ? 0.02 : (step < 0 ? -0.04 : 0);
		body.position.y = step === 0 ? 0 : 0.04;
		arms[0].rotation.x = step * 0.55;
		arms[1].rotation.x = -step * 0.55;
		ball.rotation.z = step * 0.06;
	});
}

export function poliwhirl(THREE, S, options) {
	return frog(THREE, S, options, { k: 1, blue: "#3048f4", deep: "#222c9c", w: 0.7, belly: 0.25, arm: 0.11, glove: 0.18, view: { name: "tetarte", unit: 35, big: { span: 1.5, y: 0.48 } } });
}

export function poliwrath(THREE, S, options) {
	return frog(THREE, S, options, { k: 1.12, blue: "#1c40d8", deep: "#14246e", w: 0.8, belly: 0.27, arm: 0.17, glove: 0.22, angry: true, view: { name: "tartard", unit: 42, big: { span: 1.65, y: 0.52 } } });
}
