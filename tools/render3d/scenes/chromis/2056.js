// Obscurine (Esprit) : a camera obscura, a box of dark wood on four short legs, a brass lens in front under its eyes ; at its
// back the frosted glass where the world shows upside down (a little tree, its crown below). It vanishes and appears
// elsewhere. It never evolves. It patters
import { sheet, turn, step as stepOf } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { wood: "#6a4a32", edge: "#3e2a1e", brass: "#d8a840", lens: "#3a4a6a", glass: "#e6eef0", tree: "#5a9a3a", trunk: "#7a5a3a", sky: "#a8cce0" };
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const [x, z] of [[-1, 1], [1, 1], [-1, -1], [1, -1]]) {
		const leg = S.box(0.05, 0.08, 0.05, C.edge, 0.4);
		leg.position.set(x * 0.11, 0.04, z * 0.11);
		body.add(leg);
		legs.push(leg);
	}
	const box = new THREE.Group();
	box.position.y = 0.22;
	body.add(box);
	box.add(S.box(0.3, 0.28, 0.32, C.wood, 0.25));
	for (const [x, y] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) {
		const corner = S.box(0.035, 0.035, 0.33, C.edge, 0.3);
		corner.position.set(x * 0.135, y * 0.125, 0);
		box.add(corner);
	}
	// The lens : a brass tube, the dark glass
	const tube = S.part(new THREE.CylinderGeometry(0.06, 0.06, 0.07, 16), C.brass);
	tube.rotation.x = Math.PI / 2;
	tube.position.set(0, -0.04, 0.19);
	box.add(tube);
	const lens = S.part(new THREE.CylinderGeometry(0.045, 0.045, 0.01, 16), C.lens, { flat: true });
	lens.rotation.x = Math.PI / 2;
	lens.position.set(0, -0.04, 0.226);
	box.add(lens);
	S.eyes(THREE, box, { y: 0.07, spread: 0.07, face: 0.161, size: 0.8, blush: "#e8a090" });
	// The frosted glass at its back : the world upside down
	const screen = S.box(0.22, 0.2, 0.01, C.sky, 0.3, { flat: true });
	screen.position.set(0, 0, -0.163);
	box.add(screen);
	const crown = S.blob(0.06, 0.05, 0.005, C.tree, { flat: true });
	crown.position.set(0, -0.04, -0.17);
	box.add(crown);
	const trunk = S.box(0.02, 0.06, 0.005, C.trunk, 0.3, { flat: true });
	trunk.position.set(0, 0.035, -0.17);
	box.add(trunk);
	for (const m of [screen, crown, trunk]) m.userData.noInk = true;
	// A hood of cloth on its top, folded back
	const hood = S.box(0.3, 0.03, 0.18, "#2a2a32", 0.4);
	hood.position.set(0, 0.155, -0.06);
	hood.rotation.x = 0.15;
	box.add(hood);
	S.ink(root);
	return {
		root,
		views: sheet(S, "obscurine", 40, options, { span: 1.1, y: 0.25 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			legs[0].position.z = 0.11 + step * 0.03;
			legs[3].position.z = -0.11 + step * 0.03;
			legs[1].position.z = 0.11 - step * 0.03;
			legs[2].position.z = -0.11 - step * 0.03;
			box.position.y = 0.22 + Math.abs(step) * 0.012;
		},
	};
}
