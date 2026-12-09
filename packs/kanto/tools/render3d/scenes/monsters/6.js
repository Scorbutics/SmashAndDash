// Dracaufeu (Charizard), in the manner of Cube World : the lizard of the line grown into a dragon, orange, upright, its
// cream belly, its head raised on a neck with two horns swept back, and its signatures : the wings spread behind it
// (orange, their front teal, scalloped) and the big flame of the tail
import { sheet } from "./common.js";
import { biped, flat } from "./charmander_line.js";

export function build(THREE, S, options = {}) {
	const skin = "#f28a34", teal = "#2f8f9e";
	const m = biped(THREE, S, {
		k: 1.3, skin, belly: "#f8dc94", legs: 0.2, torso: [0.42, 0.44, 0.36], head: [0.46, 0.4, 0.46], snout: [0.36, 0.2, 0.14],
		arm: 0.2, flame: 1.25, neck: 0.08, headZ: 0.06, eyeSize: 1.05, eyeY: 0.05, eyeSpread: 0.12,
		tail: [[0.2, 0.16], [0.18, 0.13], [0.16, 0.11], [0.12, 0.09]], tailBend: 0.42, tailStart: 0.3, tailYaw: 0.6, tailSway: 0.12,
	});
	const { root, body, torso, head, k, hh, hd, th, td } = m;
	// The neck between the body and the head
	const neck = S.box(0.22 * k, 0.24 * k, 0.22 * k, skin, 0.42);
	neck.position.set(0, torso.position.y + th / 2 + 0.04 * k, 0.03 * k);
	neck.userData.noInk = true;
	body.add(neck);
	flat(S, neck, 0.13 * k, 0.2 * k, 0.1 * k, "#f8dc94", [0, -0.01 * k, 0.07 * k]);
	// The horns : two, out of the back of the head, swept back
	for (const side of [-1, 1]) {
		const horn = new THREE.Group();
		horn.position.set(side * 0.12 * k, hh * 0.4, -hd / 2 + 0.06 * k);
		horn.rotation.set(-0.35, side * -0.25, 0);
		head.add(horn);
		const spike = S.box(0.08 * k, 0.08 * k, 0.24 * k, skin, 0.42);
		spike.position.z = -0.12 * k;
		horn.add(spike);
	}
	// The brow
	for (const side of [-1, 1]) flat(S, head, 0.09 * k, 0.025 * k, 0.02, "#8a3a18", [side * 0.12 * k, 0.05 * k + 0.08 * k, hd / 2 + 0.012], [0, 0, side * 0.3]);
	// The wings : a scalloped shape (x out, y up), orange, its front teal ; on the back, spread out and a little back
	const outline = [[0, 0], [0.08, 0.18], [0.22, 0.36], [0.42, 0.5], [0.62, 0.56], [0.6, 0.4], [0.52, 0.3], [0.44, 0.26], [0.38, 0.14], [0.3, 0.1], [0.22, 0.0], [0.1, -0.05]];
	function shape(scale) {
		const s = new THREE.Shape();
		outline.forEach(([x, y], i) => (i ? s.lineTo(x * scale, y * scale) : s.moveTo(x * scale, y * scale)));
		s.closePath();
		return s;
	}
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		wing.position.set(side * 0.1 * k, th * 0.3, -td / 2 + 0.02 * k);
		torso.add(wing);
		const inner = new THREE.Group();
		inner.scale.set(side, 1, 1);
		wing.add(inner);
		const membrane = S.part(new THREE.ExtrudeGeometry(shape(k * 0.95), { depth: 0.035 * k, bevelEnabled: false }), skin, { side: THREE.DoubleSide });
		membrane.position.z = -0.0175 * k;
		inner.add(membrane);
		const front = S.part(new THREE.ExtrudeGeometry(shape(k * 0.95 * 0.86), { depth: 0.01, bevelEnabled: false }), teal, { flat: true, side: THREE.DoubleSide });
		front.position.set(0.04 * k, 0.035 * k, 0.02 * k);
		front.userData.noInk = true;
		inner.add(front);
		const back = front.clone();
		back.position.z = -0.03 * k;
		back.material = S.toon("#c9601f", { flat: true, side: THREE.DoubleSide });
		inner.add(back);
		// The bone along its top edge
		const [ax, ay, bx, by] = [0.08, 0.17, 0.62, 0.56];
		const w = 0.95 * k;
		const bone = S.box(Math.hypot(bx - ax, by - ay) * w, 0.06 * k, 0.06 * k, skin, 0.45);
		bone.position.set((ax + bx) / 2 * w, (ay + by) / 2 * w, 0);
		bone.rotation.z = Math.atan2(by - ay, bx - ax);
		inner.add(bone);
		wing.userData.side = side;
		wings.push(wing);
	}
	S.ink(root);
	const views = sheet(S, "dracaufeu", 32, options, { span: 2.4, y: 0.85 });
	return {
		root, views,
		pose(view) {
			m.pose(view);
			const s = view.column === 1 || view.column === undefined ? 0 : 1;
			for (const wing of wings) {
				const side = wing.userData.side;
				// Spread a little back, beating with the steps
				wing.rotation.set(-0.3, side * (0.35 + s * 0.1), side * 0.3);
			}
		},
	};
}
