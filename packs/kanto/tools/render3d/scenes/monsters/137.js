// Porygon : the made one, all facets. A pink polygon head with a cyan beak and round white eyes, a pink neck and body,
// cyan block feet, a pointed cyan tail. Its walk : it hovers and jerks like a program, the head tilting, the feet in turn
import { kit, scene } from "./kit.js";

export function build(THREE, S, options = {}) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const body = k.group(root);
	const PINK = "#f4549c", PINK_DEEP = "#c42c74", CYAN = "#28c4d4", CYAN_DEEP = "#14849c";
	// A faceted solid : a low sphere
	const solid = (parent, [rx, ry, rz], color, at, w = 8, h = 5) => {
		const geometry = new THREE.SphereGeometry(1, w, h);
		geometry.rotateY(Math.PI / w);
		geometry.scale(rx, ry, rz);
		return k.place(parent, S.part(geometry.toNonIndexed(), color, { facets: true, steps: 3 }), at);
	};
	// A bevelled block of facets
	const cut = (parent, size, color, at, rotation) => k.block(parent, size, color, at, rotation, 0.22, { facets: true, steps: 3 });
	const feet = [-1, 1].map((side) => {
		const foot = k.group(body, [side * 0.22, 0, 0.02]);
		cut(foot, [0.16, 0.2, 0.34], CYAN, [0, 0.11, 0.02], [0, side * 0.12, -side * 0.15]);
		return foot;
	});
	const torso = k.group(body, [0, 0.27, -0.02]);
	solid(torso, [0.23, 0.18, 0.28], PINK_DEEP, [0, 0, 0], 6, 4);
	cut(torso, [0.3, 0.1, 0.22], CYAN_DEEP, [0, -0.04, 0.17], [0.4, 0, 0]);
	const neck = k.limb(torso, [0, 0.05, 0.02], [0, 0.25, 0.09], 0.14, PINK);
	neck.name = "neck";
	const tail = k.group(torso, [0, 0, -0.22]);
	k.spike(tail, [0, 0, 0.05], [0, 0.23, -0.34], 0.14, CYAN, 0.8);
	const head = k.group(body, [0, 0.7, 0.07]);
	solid(head, [0.32, 0.27, 0.31], PINK, [0, 0, 0]);
	// The beak
	const beak = new THREE.CylinderGeometry(0.075, 0.17, 0.27, 6);
	beak.rotateX(Math.PI / 2);
	beak.scale(1, 0.85, 1);
	k.place(head, S.part(beak.toNonIndexed(), CYAN, { facets: true, steps: 3 }), [0, -0.1, 0.37], [0.12, 0, 0]);
	// The eyes : white, on the front corners, a black dot
	for (const side of [-1, 1]) {
		const eye = k.group(head, [side * 0.19, 0.035, 0.245]);
		eye.rotation.y = side * 0.55;
		k.mark(eye, [0.14, 0.14, 0.035], "#ffffff", [0, 0, 0.012], [0, 0, 0], 0.5);
		k.mark(eye, [0.055, 0.065, 0.02], "#222028", [-side * 0.008, -0.006, 0.036]);
	}
	return scene(S, root, "porygon", 38, options, (step) => {
		body.position.y = step === 0 ? 0 : 0.045;
		feet.forEach((foot, i) => {
			const s = (i === 0 ? 1 : -1) * step;
			foot.position.z = 0.02 + s * 0.08;
			foot.position.y = Math.max(0, s) * 0.05;
		});
		head.rotation.z = step * 0.18;
		tail.rotation.y = -step * 0.35;
	}, { y: 0.48, span: 1.5 });
}
