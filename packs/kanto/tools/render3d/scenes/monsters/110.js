// Smogogo : two balls of gas joined, the great one with its toothy grin and its skull, the small one frowning beside it,
// yellow clouds around. Its walk : the two heads bob in turn
import { sheet, turn, step as stepOf } from "./common.js";
import { lit, tube } from "./surface.js";
import { head, cloud, drift, BODY, BODY_LIT } from "./koffing_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const big = new THREE.Group();
	big.position.set(-0.17, 0.46, 0.03);
	body.add(big);
	const small = new THREE.Group();
	small.position.set(0.42, 0.72, -0.1);
	small.rotation.y = 0.3;
	body.add(small);
	head(THREE, S, big, 0.4, { craters: [[0, 72, 1], [-80, 32, 1], [140, 5, 1.2], [-135, 40, 1.1], [185, 42, 1.15], [-110, -15, 1], [-160, -25, 0.9], [-40, 58, 0.8]] });
	head(THREE, S, small, 0.25, { mouth: "frown", skull: false, craters: [[0, 75, 1.1], [80, 35, 1.2], [160, 10, 1.2], [-170, 50, 1]] });
	// The neck of gas between them
	const neck = tube(THREE, S, [[0.0, 0.56, -0.08], [0.18, 0.66, -0.13], [0.34, 0.72, -0.12]], 0.1, BODY);
	neck.traverse((m) => { if (m.isMesh) lit(m, BODY_LIT); });
	body.add(neck);
	const clouds = [
		cloud(THREE, S, body, [-0.68, 0.85, -0.1], 0.095),
		cloud(THREE, S, body, [0.1, 1.07, -0.15], 0.065),
		cloud(THREE, S, body, [0.58, 0.24, -0.05], 0.1),
		cloud(THREE, S, body, [-0.65, 0.17, -0.05], 0.06),
	];
	S.ink(root);
	return {
		root,
		views: sheet(S, "smogogo", 36, options, { span: 2.1, y: 0.6 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			body.position.y = step === 0 ? 0 : 0.07;
			big.position.y = 0.46 + step * 0.04;
			big.rotation.z = step * 0.1;
			small.position.y = 0.72 - step * 0.07;
			small.rotation.z = -step * 0.18;
			drift(clouds, step);
		},
	};
}
