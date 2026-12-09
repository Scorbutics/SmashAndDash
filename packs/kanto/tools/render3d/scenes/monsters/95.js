// Onix, in the manner of Cube World : a chain of grey boulders coiled on the ground and rising high, the big head of
// rock with its blade of a horn, its jaw, its small eyes. The walk : the chain sways (three bodies built, one per step).
// Its character sheet for the map (8 directions, the whole coil inside the frame) and a big view
import { v, group, block, paint, spike, eye, scene } from "./kit_kanto.js";

const ROCK = "#48568c", DEEP = "#303a66", PALE = "#6676a8";

function boulders(THREE, S, sway) {
	const body = new THREE.Group();
	const curve = new THREE.CatmullRomCurve3([
		[0.58, 0.09, 0.26], [0.52, 0.11, -0.12 - sway * 0.05], [0.22, 0.14, -0.38], [-0.2 - sway * 0.04, 0.17, -0.34],
		[-0.38 - sway * 0.07, 0.2, 0.0], [-0.14, 0.23, 0.2], [0.14 + sway * 0.08, 0.36, 0.06],
		[0.12 + sway * 0.13, 0.62, -0.14], [-0.04 + sway * 0.1, 0.86, -0.18], [-sway * 0.03, 1.03, -0.04],
	].map((p) => v(THREE, p)), false, "centripetal");
	// The boulders along it, bigger towards the head
	const length = curve.getLength();
	let along = 0;
	for (let i = 0; along < length - 0.12; i++) {
		const t = along / length;
		const r = 0.07 + 0.11 * Math.min(1, t / 0.65);
		const at = curve.getPointAt(Math.min(1, (along + r * 0.4) / length));
		const tangent = curve.getTangentAt(Math.min(1, (along + r * 0.4) / length));
		const rock = group(THREE, body, [at.x, at.y, at.z]);
		rock.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), tangent);
		const turned = group(THREE, rock, [0, 0, 0], [0, i * 0.7, 0]);
		block(S, turned, [r * 1.95, r * 1.65, r * 1.95], i % 2 ? ROCK : PALE, [0, 0, 0], [0, 0, 0], 0.34);
		along += r * 1.5;
	}
	return { body, neck: curve.getPointAt(1) };
}

function head(THREE, S) {
	const g = new THREE.Group();
	block(S, g, [0.45, 0.35, 0.46], ROCK, [0, 0, 0], [0, 0, 0], 0.36);
	block(S, g, [0.36, 0.23, 0.26], PALE, [0, -0.03, 0.24], [0.1, 0, 0], 0.4);
	// The jaw
	block(S, g, [0.37, 0.11, 0.34], DEEP, [0, -0.2, 0.13], [0.15, 0, 0], 0.35);
	paint(S, g, [0.29, 0.022, 0.014], "#26242c", [0, -0.135, 0.372]);
	for (const x of [-1, 1]) {
		eye(THREE, S, g, [x * 0.14, 0.045, 0.345], { w: 0.085, h: 0.085, color: "#1c1a24", white: "#fbf8ef", yaw: x * 0.42 });
		block(S, g, [0.18, 0.065, 0.1], DEEP, [x * 0.14, 0.135, 0.315], [0, x * 0.42, x * 0.36], 0.35);
		spike(THREE, S, g, 0.07, 0.15, DEEP, [x * 0.21, -0.03, -0.07], [x, 0.25, -0.55]);
	}
	// The horn : a tall blade, swept back
	spike(THREE, S, g, 0.13, 0.4, PALE, [0, 0.13, 0.03], [0, 1, -0.2], 4, 0.55);
	spike(THREE, S, g, 0.075, 0.19, DEEP, [0, 0.13, -0.14], [0, 0.7, -1], 4, 0.55);
	return g;
}

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const bodies = [];
	for (const sway of [1, 0, -1]) {
		const { body, neck } = boulders(THREE, S, sway);
		const top = head(THREE, S);
		top.position.copy(neck).add(new THREE.Vector3(0, 0.08, 0.07));
		top.rotation.set(0.1, sway * 0.12, -sway * 0.12);
		body.add(top);
		root.add(body);
		bodies.push(body);
	}
	return scene(S, root, options, { name: "onix", unit: 38, big: { span: 2.2, y: 0.7 } }, (step) => {
		bodies.forEach((body, i) => { body.visible = i === 1 - step; });
	});
}
