// Staross (Starmie), in the manner of Cube World : two puffy purple stars, one behind the other turned by half an arm,
// standing on the points of the front one, the gold setting and its great red gem. The walk : the back star turns, the
// front one rocks and bobs
import { block, decal, spike, scene } from "./water_parts.js";

const BODY = "#6c3ce0";
const BODY_PALE = "#a078f8";
const BACK = "#44249c";
const BACK_PALE = "#6446c4";
const GOLD = "#f6c828";
const GEM = "#f02c34";

function star(THREE, S, color, pale, outer, depth) {
	const group = new THREE.Group();
	const core = block(S, group, 0.34, 0.34, depth * 1.1, color, 0, 0, 0, 0.4);
	core.rotation.z = Math.PI / 4;
	for (let i = 0; i < 5; i++) {
		const arm = new THREE.Group();
		arm.rotation.z = i * 2 * Math.PI / 5;
		group.add(arm);
		// An arm : a faceted point, a pale ridge along it
		spike(THREE, S, arm, 0.23, outer - 0.03, color, [0, 0.03, 0], [0, 1, 0], { sides: 4, flat: depth / 0.28 });
		spike(THREE, S, arm, 0.065, outer * 0.6, pale, [0, outer * 0.4, 0.005], [0, 1, 0], { sides: 4, flat: depth / 0.12 });
	}
	return group;
}

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const outer = 0.55;
	const centre = Math.cos(Math.PI / 5) * outer + 0.05;
	const whole = new THREE.Group();
	whole.position.y = centre;
	body.add(whole);
	const back = star(THREE, S, BACK, BACK_PALE, outer, 0.14);
	back.position.z = -0.13;
	back.rotation.z = Math.PI / 5;
	whole.add(back);
	const front = star(THREE, S, BODY, BODY_PALE, outer, 0.17);
	front.position.z = 0.04;
	whole.add(front);
	// The setting : a gold ring, its corners, the gem cut in facets
	const ring = S.part(new THREE.CylinderGeometry(0.19, 0.21, 0.12, 10), GOLD, { facets: true });
	ring.rotation.x = Math.PI / 2;
	ring.position.z = 0.17;
	front.add(ring);
	for (let i = 0; i < 5; i++) {
		const angle = Math.PI / 2 + Math.PI / 5 + i * 2 * Math.PI / 5;
		block(S, front, 0.09, 0.09, 0.07, GOLD, Math.cos(angle) * 0.2, Math.sin(angle) * 0.2, 0.17, 0.4);
	}
	const gem = S.blob(0.14, 0.14, 0.1, GEM, { facets: true });
	gem.position.z = 0.23;
	front.add(gem);
	decal(S, front, 0.05, 0.06, 0.02, "#ffffff", -0.045, 0.05, 0.335);
	// The back of the core
	const knob = S.blob(0.15, 0.15, 0.08, BACK_PALE, { facets: true });
	knob.position.z = -0.23;
	whole.add(knob);
	return scene(S, root, options, { name: "staross", unit: 43, big: { span: 1.5, y: 0.5 } }, (step) => {
		back.rotation.z = Math.PI / 5 + step * 0.35;
		front.rotation.z = step * 0.13;
		whole.position.y = centre + (step === 0 ? 0 : 0.05);
		whole.scale.set(1 + Math.abs(step) * 0.03, 1 - Math.abs(step) * 0.04, 1);
	});
}
