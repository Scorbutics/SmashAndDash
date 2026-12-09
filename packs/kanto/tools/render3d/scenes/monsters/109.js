// Smogo : a floating ball of violet gas full of craters, a lazy grin, the skull and bones under it, yellow puffs of gas
// around. Its walk : it bobs, the puffs drifting
import { sheet, turn, step as stepOf } from "./common.js";
import { head, cloud, drift } from "./koffing_line.js";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const holder = new THREE.Group();
	holder.position.y = 0.45;
	body.add(holder);
	const ball = head(THREE, S, holder, 0.38);
	const clouds = [
		cloud(THREE, S, holder, [-0.55, 0.28, -0.08], 0.085),
		cloud(THREE, S, holder, [0.52, 0.42, -0.12], 0.1),
		cloud(THREE, S, holder, [0.52, -0.2, -0.05], 0.065),
	];
	S.ink(root);
	return {
		root,
		views: sheet(S, "smogo", 38, options, { span: 1.75, y: 0.5 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			body.position.y = step === 0 ? 0 : 0.1;
			ball.rotation.z = step * 0.13;
			drift(clouds, step);
		},
	};
}
