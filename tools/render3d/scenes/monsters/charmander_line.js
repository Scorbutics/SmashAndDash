// The body that Salamèche, Reptincel and Dracaufeu share (scenes/monsters/4.js, 5.js, 6.js) : a biped lizard in the
// manner of Cube World, stubby feet, a round body with a cream belly, little arms, a big head with a snout, the tail
// curving up behind it and its flame (the light colours flat : it glows). Its walk : the feet in turn, the arms swinging,
// a bounce, the tail and its flame swaying
import { turn, step as stepOf } from "./common.js";

// A flat accent (no ink)
export function flat(S, parent, w, h, d, color, [x, y, z], rotation = [0, 0, 0]) {
	const mesh = S.box(w, h, d, color, 0.45, { flat: true });
	mesh.position.set(x, y, z);
	mesh.rotation.set(...rotation);
	mesh.userData.noInk = true;
	parent.add(mesh);
	return mesh;
}

// The flame of the tail : an outer red-orange tongue, a yellow heart, its tip up ("size" : its scale)
export function flame(THREE, S, size = 1) {
	const g = new THREE.Group();
	const outer = S.box(0.15 * size, 0.2 * size, 0.15 * size, "#f4602a", 0.5, { flat: true });
	outer.position.y = 0.09 * size;
	g.add(outer);
	const top = S.box(0.09 * size, 0.14 * size, 0.09 * size, "#f4602a", 0.5, { flat: true });
	top.position.set(0, 0.22 * size, -0.01 * size);
	top.rotation.x = -0.2;
	g.add(top);
	const mid = S.box(0.11 * size, 0.16 * size, 0.165 * size, "#ffa12e", 0.5, { flat: true });
	mid.position.y = 0.08 * size;
	mid.userData.noInk = true;
	g.add(mid);
	const heart = S.box(0.07 * size, 0.1 * size, 0.18 * size, "#ffe466", 0.5, { flat: true });
	heart.position.y = 0.06 * size;
	heart.userData.noInk = true;
	g.add(heart);
	const side = S.box(0.17 * size, 0.1 * size, 0.07 * size, "#ffa12e", 0.5, { flat: true });
	side.position.y = 0.07 * size;
	side.userData.noInk = true;
	g.add(side);
	return g;
}

// The biped. "o" : the stage (k : its scale ; skin, belly ; legs, torso [w, h, d], head [w, h, d], snout [w, h, d],
// neck : the head raised ; tail : its segments [length, width] ; flame : its size ; eyes : options of S.eyes)
export function biped(THREE, S, o) {
	const k = o.k ?? 1;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	// (The tail behind : the whole moved forward a little, so it turns around its middle)
	body.position.z = (o.center ?? 0.06) * k;
	const legH = (o.legs ?? 0.12) * k;
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		const sole = S.box(0.15 * k, 0.08 * k, 0.19 * k, o.skin, 0.42);
		sole.position.set(0, 0.04 * k, 0.02 * k);
		foot.add(sole);
		for (const t of [-1, 0, 1]) flat(S, foot, 0.024 * k, 0.03 * k, 0.02, S.PAL.white, [t * 0.04 * k, 0.03 * k, 0.115 * k + 0.004]);
		const thigh = S.box(0.15 * k, legH + 0.04 * k, 0.15 * k, o.skin, 0.42);
		thigh.position.set(0, 0.06 * k + legH / 2, -0.01 * k);
		foot.add(thigh);
		foot.userData.x = side * (o.hips ?? 0.1) * k;
		foot.position.x = foot.userData.x;
		body.add(foot);
		feet.push(foot);
	}
	const [tw, th, td] = (o.torso ?? [0.36, 0.34, 0.3]).map((v) => v * k);
	const torso = new THREE.Group();
	torso.position.y = 0.06 * k + legH + th / 2 - 0.02 * k;
	body.add(torso);
	torso.add(S.box(tw, th, td, o.skin, 0.42));
	// (The belly : a deep block sunk in the body, so its corners round)
	flat(S, torso, tw * 0.68, th * 0.82, 0.14 * k, o.belly, [0, -th * 0.06, td / 2 - 0.068 * k]);
	// The arms : little blocks at the sides, the hands forward, white claws
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * (tw / 2 + 0.03 * k), th * 0.22, 0.02 * k);
		const upper = S.box(0.09 * k, (o.arm ?? 0.16) * k, 0.09 * k, o.skin, 0.45);
		upper.position.y = -(o.arm ?? 0.16) * k / 2 + 0.03 * k;
		arm.add(upper);
		const hand = S.box(0.1 * k, 0.09 * k, 0.1 * k, o.skin, 0.45);
		hand.position.set(0, -(o.arm ?? 0.16) * k + 0.02 * k, 0.04 * k);
		arm.add(hand);
		flat(S, arm, 0.06 * k, 0.025 * k, 0.02, S.PAL.white, [0, -(o.arm ?? 0.16) * k - 0.01 * k, 0.09 * k + 0.003]);
		arm.rotation.x = -0.35;
		arm.rotation.z = side * 0.15;
		torso.add(arm);
		arms.push(arm);
	}
	// The head : on the body (or on a neck), the snout forward and lower, the nostrils, the smile
	const [hw, hh, hd] = (o.head ?? [0.56, 0.5, 0.5]).map((v) => v * k);
	const head = new THREE.Group();
	head.position.set(0, torso.position.y + th / 2 + hh / 2 - 0.04 * k + (o.neck ?? 0) * k, (o.headZ ?? 0.02) * k);
	body.add(head);
	head.add(S.box(hw, hh, hd, o.skin, 0.38));
	const [sw, sh, sd] = (o.snout ?? [0.44, 0.24, 0.05]).map((v) => v * k);
	const snout = S.box(sw, sh, sd + 0.1 * k, o.skin, 0.42);
	snout.position.set(0, -hh / 2 + sh / 2 + 0.02 * k, hd / 2 + sd / 2 - 0.05 * k);
	head.add(snout);
	const front = hd / 2 + sd;
	for (const side of [-1, 1]) flat(S, head, 0.022 * k, 0.02 * k, 0.02, "#3a2a24", [side * 0.05 * k, -hh / 2 + sh * 0.85, front - 0.04 * k], [-0.6, 0, 0]);
	flat(S, head, sw * 0.6, 0.022 * k, 0.02, "#5a2a24", [0, -hh / 2 + sh * 0.3, front + 0.005], [0, 0, 0]);
	for (const side of [-1, 1]) flat(S, head, 0.05 * k, 0.022 * k, 0.02, "#5a2a24", [side * sw * 0.33, -hh / 2 + sh * 0.36, front + 0.003], [0, 0, side * 0.5]);
	S.eyes(THREE, head, { y: (o.eyeY ?? 0.03) * k, spread: (o.eyeSpread ?? 0.14) * k, face: hd / 2 + 0.005, size: (o.eyeSize ?? 1.2) * k, blush: null, ...(o.eyes ?? {}) });
	// The tail : segments from the back of the body, going back and curving up, the flame at its tip
	const tail = new THREE.Group();
	tail.position.set(0, torso.position.y - th * 0.3, -td / 2 + 0.02 * k);
	const tailYaw = o.tailYaw ?? 0.45;
	body.add(tail);
	let parent = tail;
	const segments = o.tail ?? [[0.18, 0.14], [0.16, 0.12], [0.14, 0.1]];
	const bend = o.tailBend ?? 0.45;
	segments.forEach(([len, w], i) => {
		const seg = new THREE.Group();
		seg.rotation.x = i === 0 ? (o.tailStart ?? 0.3) : bend;
		const block = S.box(w * k, w * k, len * k + w * k * 0.4, o.skin, 0.45);
		block.position.z = -len * k / 2;
		seg.add(block);
		parent.add(seg);
		const next = new THREE.Group();
		next.position.z = -len * k;
		seg.add(next);
		parent = next;
	});
	// The flame stands up, whatever the bend of the tail
	const tip = parent;
	const fire = flame(THREE, S, (o.flame ?? 1) * k);
	tip.add(fire);
	const totalBend = (o.tailStart ?? 0.3) + bend * (segments.length - 1);
	fire.rotation.x = -totalBend;

	function pose(view) {
		turn(S, root, view);
		const step = stepOf(view);
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.set(foot.userData.x, Math.max(0, s) * 0.03 * k, s * 0.07 * k);
		});
		arms.forEach((arm, i) => { arm.rotation.x = -0.35 - (i === 0 ? -1 : 1) * step * 0.35; });
		body.position.y = step === 0 ? 0 : 0.03 * k;
		head.rotation.z = -step * 0.05;
		tail.rotation.y = tailYaw + step * (o.tailSway ?? 0.18);
		fire.rotation.z = step * 0.2;
	}
	return { root, body, torso, head, tail, fire, feet, arms, pose, k, hh, hw, hd, th, tw, td };
}
