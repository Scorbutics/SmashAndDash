// The crabs of the line of Krabby (98 Krabby, 99 Krabboss), in the manner of Cube World : a soft block of a shell, red
// above and cream below, big eyes on short stalks, spikes on top, the mouth blowing bubbles, two claws held up ahead (one
// huge for Krabboss), three stubby legs a side. They walk ahead as the others do (scenes 98.js, 99.js)
import { sheet, turn, step as stepOf } from "./common.js";

// "o" : { name, unit, big, k : the size, red, redDeep, cream, eyeBall, claws : [left scale, right scale], tilts : the
// claws raised (radians), clawZ : how far ahead the claws are, spikes : [[x, z, height, tilt]], ridges : spikes on the big claw, bubbles : [[x, y, z, radius]],
// offsetX : the body moved sideways }
export function buildCrab(THREE, S, options, o) {
	const P = S.PAL;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const k = o.k;
	// (an uneven crab : its middle on the axis it turns around)
	body.position.x = (o.offsetX ?? 0) * k;

	// The legs : three a side, out and down
	const legs = [];
	for (const side of [-1, 1]) {
		for (const [i, z] of [[0, 0.1], [1, -0.03], [2, -0.15]]) {
			const leg = new THREE.Group();
			const upper = S.box(0.16 * k, 0.07 * k, 0.07 * k, o.red, 0.45);
			upper.position.set(side * 0.08 * k, 0, 0);
			upper.rotation.z = side * 0.5;
			leg.add(upper);
			const lower = S.box(0.06 * k, 0.1 * k, 0.06 * k, o.redDeep, 0.45);
			lower.position.set(side * 0.155 * k, -0.06 * k, 0);
			leg.add(lower);
			leg.userData.base = [side * 0.24 * k, 0.13 * k, z * k];
			leg.userData.phase = (i % 2 === 0 ? 1 : -1) * side;
			leg.position.set(...leg.userData.base);
			body.add(leg);
			legs.push(leg);
		}
	}
	// The shell : red above, the cream belly below
	const shell = new THREE.Group();
	shell.position.y = 0.24 * k;
	body.add(shell);
	shell.add(S.box(0.52 * k, 0.3 * k, 0.42 * k, o.red, 0.5));
	const under = S.box(0.5 * k, 0.1 * k, 0.4 * k, o.cream, 0.45);
	under.position.y = -0.13 * k;
	shell.add(under);
	// (the face : a cream band at the front, the mouth and its bubbles)
	const face = 0.22 * k;
	const mouth = S.box(0.2 * k, 0.06 * k, 0.03 * k, o.cream, 0.4, { flat: true });
	mouth.position.set(0, -0.06 * k, face + 0.005);
	mouth.userData.noInk = true;
	shell.add(mouth);
	const lip = S.box(0.12 * k, 0.02 * k, 0.02 * k, o.redDeep, 0.4, { flat: true });
	lip.position.set(0, -0.06 * k, face + 0.02 * k);
	lip.userData.noInk = true;
	shell.add(lip);
	for (const [x, y, z, r] of o.bubbles) {
		const bubble = S.blob(r * k, r * k, r * k, "#e4f4ff");
		bubble.position.set(x * k, y * k, z * k);
		shell.add(bubble);
		const shine = S.box(r * k * 0.5, r * k * 0.5, 0.01, "#ffffff", 0.45, { flat: true });
		shine.position.set((x - r * 0.3) * k, (y + r * 0.35) * k, (z + r) * k);
		shine.userData.noInk = true;
		shell.add(shine);
	}
	// The spikes on top
	for (const [x, z, h, tilt] of o.spikes) {
		const spike = S.part(new THREE.ConeGeometry(0.06 * k, h * k, 6), o.red);
		spike.position.set(x * k, (0.13 + h / 2 - 0.02) * k, z * k);
		spike.rotation.z = -tilt;
		spike.rotation.x = -0.2;
		shell.add(spike);
	}
	// The eyes : on short stalks, big, looking ahead
	const eyes = new THREE.Group();
	eyes.position.set(0, 0.12 * k, 0.12 * k);
	shell.add(eyes);
	for (const side of [-1, 1]) {
		const stalk = S.box(0.06 * k, 0.1 * k, 0.06 * k, o.red, 0.45);
		stalk.position.set(side * 0.11 * k, 0.04 * k, 0);
		eyes.add(stalk);
		const ball = S.box(0.16 * k, 0.17 * k, 0.12 * k, o.eyeBall, 0.5);
		ball.position.set(side * 0.11 * k, 0.15 * k, 0.01 * k);
		eyes.add(ball);
		const eye = S.box(0.09 * k, 0.12 * k, 0.03 * k, P.black, 0.45, { flat: true });
		eye.position.set(side * 0.11 * k + side * 0.012 * k, 0.14 * k, 0.07 * k);
		eye.userData.noInk = true;
		eyes.add(eye);
		const glint = S.box(0.03 * k, 0.035 * k, 0.02 * k, "#ffffff", 0.45, { flat: true });
		glint.position.set(side * 0.11 * k - 0.006 * k, 0.17 * k, 0.086 * k);
		glint.userData.noInk = true;
		eyes.add(glint);
	}
	// The claws : an arm out of the shell, the pincer held up ahead (the upper jaw red, the lower one cream)
	const claws = [];
	for (const [index, side] of [[0, -1], [1, 1]]) {
		const c = o.claws[index];
		const claw = new THREE.Group();
		const arm = S.box(0.13 * k, 0.07 * k, 0.07 * k, o.red, 0.45);
		arm.position.set(side * 0.05 * k, 0.02 * k, 0.03 * k);
		arm.rotation.y = -side * 0.6;
		arm.rotation.z = side * 0.4;
		claw.add(arm);
		// (the pincer : its jaws ahead and up, a little inwards)
		const pincer = new THREE.Group();
		pincer.position.set(side * (0.1 + 0.06 * c) * k, (0.06 + 0.04 * c) * k, (0.06 + 0.02 * c) * k);
		pincer.scale.setScalar(c);
		pincer.rotation.x = -(o.tilts?.[index] ?? 0.35);
		pincer.rotation.y = -side * 0.2;
		claw.add(pincer);
		const palm = S.box(0.18 * k, 0.17 * k, 0.2 * k, o.red, 0.45);
		pincer.add(palm);
		const upper = S.box(0.14 * k, 0.1 * k, 0.18 * k, o.red, 0.45);
		upper.position.set(0, 0.05 * k, 0.16 * k);
		upper.rotation.x = -0.45;
		pincer.add(upper);
		const lower = S.box(0.12 * k, 0.07 * k, 0.15 * k, o.cream, 0.45);
		lower.position.set(0, -0.07 * k, 0.13 * k);
		lower.rotation.x = 0.5;
		pincer.add(lower);
		for (const [x, z, h] of c > 1 ? o.ridges : []) {
			const ridge = S.part(new THREE.ConeGeometry(0.035 * k, h * k, 5), o.red);
			ridge.position.set(x * k, (0.085 + h / 2 - 0.01) * k, z * k);
			pincer.add(ridge);
		}
		claw.userData.base = [side * 0.27 * k, 0.2 * k, (o.clawZ?.[index] ?? 0.14) * k];
		claw.position.set(...claw.userData.base);
		body.add(claw);
		claws.push(claw);
	}
	S.ink(root);

	const views = sheet(S, o.name, o.unit, options, o.big);
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// The walk : the legs in turn (the first and the third of a side with the second of the other), a bounce, the
			// claws bob against each other
			const step = stepOf(view);
			for (const leg of legs) {
				const [x, y, z] = leg.userData.base;
				const p = leg.userData.phase * step;
				leg.position.set(x, y + (p > 0 ? 0.03 * k : 0), z + p * 0.04 * k);
			}
			body.position.y = step === 0 ? 0 : 0.025 * k;
			shell.rotation.z = step * 0.04;
			for (let i = 0; i < 2; i++) {
				const [x, y, z] = claws[i].userData.base;
				claws[i].position.set(x, y + (i === 0 ? 1 : -1) * step * 0.03 * k, z);
			}
		},
	};
}
