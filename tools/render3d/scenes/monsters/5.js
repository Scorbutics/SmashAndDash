// Reptincel (Charmeleon), in the manner of Cube World : the lizard of the line grown, crimson, taller, its head longer
// with a horn swept back, a stern brow, claws, and the tail longer with its flame
import { sheet } from "./common.js";
import { biped, flat } from "./charmander_line.js";

export function build(THREE, S, options = {}) {
	const skin = "#e4513c";
	const m = biped(THREE, S, {
		k: 1.22, skin, belly: "#f6d9a2", legs: 0.17, torso: [0.34, 0.38, 0.3], head: [0.52, 0.46, 0.52], snout: [0.4, 0.22, 0.1],
		arm: 0.2, flame: 1.25, eyeSize: 1.2, eyeY: 0.04, eyeSpread: 0.13,
		tail: [[0.2, 0.14], [0.17, 0.12], [0.15, 0.1], [0.12, 0.08]], tailBend: 0.42, tailStart: 0.3, tailYaw: 0.65, tailSway: 0.12,
	});
	const { root, head, k, hh, hd } = m;
	// The horn : out of the back of the head, swept back and up
	const horn = new THREE.Group();
	horn.position.set(0, hh * 0.42, -hd / 2 + 0.06 * k);
	horn.rotation.x = -0.4;
	head.add(horn);
	const spike = S.box(0.11 * k, 0.11 * k, 0.3 * k, skin, 0.42);
	spike.position.z = -0.15 * k;
	horn.add(spike);
	const point = S.box(0.07 * k, 0.07 * k, 0.1 * k, skin, 0.42);
	point.position.set(0, 0.02 * k, -0.31 * k);
	point.rotation.x = 0.3;
	horn.add(point);
	// The stern brow over the eyes
	for (const side of [-1, 1]) flat(S, head, 0.1 * k, 0.03 * k, 0.02, "#7a2420", [side * 0.13 * k, 0.04 * k + 0.1 * k, hd / 2 + 0.012], [0, 0, side * 0.35]);
	S.ink(root);
	const views = sheet(S, "reptincel", 36, options, { span: 1.7, y: 0.62 });
	return { root, views, pose: m.pose };
}
