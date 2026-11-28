// Léviator (Gyarados), in the manner of Cube World : a long sea serpent of soft blue blocks coiled upright, its tail
// curled on the ground, its body rising in an S to the head held high : the cream plates of its belly, the white fins
// along its back, the big head with its crest and its white side fins, the angry eyes, the gaping mouth (cream jaw, white
// fangs), the red-brown whiskers ; the blue fan of its tail. The walk : the S sways (three bodies built, one per step).
// Its character sheet for the map (8 directions, the whole coil inside the frame) and a big view
import { sheet, turn, step as stepOf } from "./common.js";

const BLUE = "#3388f0";
const BLUE_DEEP = "#2b69c0";
const BELLY = "#f4e4aa";
const FIN = "#eef4f6";
const WHISKER = "#f2e6c4";
const MOUTH = "#b8323a";
const JAW = "#f4e4aa";

// The spine : from the tip of the tail (curled on the ground) up to the neck, an S rising to the head ; "sway" bends it
function spine(THREE, sway) {
	const points = [
		[0.26, 0.07, 0.3], [0.38, 0.08, 0.04], [0.24, 0.1, -0.24], [-0.06, 0.13, -0.32], [-0.3, 0.22, -0.1],
		[-0.24 + sway * 0.1, 0.44, 0.12], [0.02 + sway * 0.17, 0.66, 0.16], [0.14 + sway * 0.12, 0.88, -0.02],
		[0.04 + sway * 0.04, 1.08, -0.12], [-0.02 - sway * 0.06, 1.24, -0.02],
	];
	return new THREE.CatmullRomCurve3(points.map(([x, y, z]) => new THREE.Vector3(x, y * 0.86, z)), false, "centripetal");
}

// The thickness of the body along the spine (0 the tail tip, 1 the neck)
function radius(t) {
	const s = Math.min(1, t / 0.55);
	return 0.07 + 0.135 * s * s * (3 - 2 * s) - (t > 0.85 ? (t - 0.85) * 0.25 : 0);
}

function serpent(THREE, S, sway) {
	const group = new THREE.Group();
	const curve = spine(THREE, sway);
	const count = 30;
	const up = new THREE.Vector3();
	const belly = new THREE.Vector3();
	const side = new THREE.Vector3();
	const toward = new THREE.Vector3(0, -1, 1).normalize();
	for (let i = 0; i <= count; i++) {
		const t = i / count;
		const r = radius(t);
		const at = curve.getPointAt(t);
		up.copy(curve.getTangentAt(t));
		// The belly faces the front (rising) or the ground (lying) : the part of (0, -1, 1) across the spine
		belly.copy(toward).addScaledVector(up, -toward.dot(up)).normalize();
		side.crossVectors(up, belly).normalize();
		belly.crossVectors(side, up).normalize();
		const basis = new THREE.Matrix4().makeBasis(side, up, belly);
		const segment = new THREE.Group();
		segment.position.copy(at);
		segment.quaternion.setFromRotationMatrix(basis);
		group.add(segment);
		const length = curve.getLength() / count * 1.5;
		segment.add(S.box(r * 2.05, length, r * 1.9, i % 2 ? BLUE : BLUE_DEEP, 0.42));
		// The belly plate
		const plate = S.box(r * 1.5, length * 0.8, r * 0.5, BELLY, 0.45);
		plate.position.z = r * 0.78;
		segment.add(plate);
		// The fins along the back, white, every third block of the body
		if (i % 3 === 1 && t > 0.3 && t < 0.92) {
			const fin = S.box(0.035, 0.16, 0.13, FIN, 0.4);
			fin.position.set(0, 0.03, -r * 0.95 - 0.05);
			fin.rotation.x = -0.6;
			segment.add(fin);
		}
	}
	// The fan of the tail : three blue blades at the tip
	const tip = curve.getPointAt(0);
	const tangent = curve.getTangentAt(0).negate();
	const fan = new THREE.Group();
	fan.position.copy(tip).addScaledVector(tangent, 0.05);
	fan.position.y += 0.06;
	fan.lookAt(fan.position.clone().add(tangent));
	group.add(fan);
	for (const [angle, length] of [[-0.75, 0.16], [0, 0.2], [0.75, 0.16]]) {
		const blade = S.box(0.04, length, 0.08, FIN, 0.4);
		blade.geometry.translate(0, length / 2, 0);
		blade.rotation.x = Math.PI / 2 - 0.5;
		blade.rotation.y = angle;
		const holder = new THREE.Group();
		holder.rotation.z = angle;
		holder.add(blade);
		fan.add(holder);
	}
	// Where the head goes : the end of the neck
	const neck = curve.getPointAt(1);
	return { group, neck };
}

function head(THREE, S) {
	const P = S.PAL;
	const group = new THREE.Group();
	group.add(S.box(0.48, 0.34, 0.42, BLUE, 0.38));
	// The forehead ridge and the snout
	const snout = S.box(0.38, 0.13, 0.2, BLUE, 0.4);
	snout.position.set(0, 0.02, 0.26);
	group.add(snout);
	// The open mouth : the red inside, the cream lower jaw hanging, white fangs
	const inside = S.box(0.32, 0.12, 0.2, MOUTH, 0.35, { flat: true });
	inside.position.set(0, -0.12, 0.22);
	inside.userData.noInk = true;
	group.add(inside);
	const jaw = S.box(0.34, 0.09, 0.26, JAW, 0.42);
	jaw.position.set(0, -0.22, 0.2);
	jaw.rotation.x = 0.28;
	group.add(jaw);
	for (const x of [-1, 1]) {
		const fang = S.box(0.04, 0.07, 0.04, "#ffffff", 0.35);
		fang.position.set(x * 0.13, -0.07, 0.33);
		group.add(fang);
		const low = S.box(0.035, 0.05, 0.035, "#ffffff", 0.35);
		low.position.set(x * 0.11, -0.16, 0.3);
		group.add(low);
	}
	// The eyes, big and angry : dark blocks under a frowning brow
	S.eyes(THREE, group, { y: 0.07, spread: 0.12, face: 0.215, size: 1.05, blush: null });
	for (const x of [-1, 1]) {
		const brow = S.box(0.13, 0.04, 0.04, BLUE_DEEP, 0.4, { flat: true });
		brow.position.set(x * 0.12, 0.155, 0.22);
		brow.rotation.z = x * 0.38;
		brow.userData.noInk = true;
		group.add(brow);
	}
	// The crest : three blue blades on the top, the middle one tall, pale tips
	for (const [x, h, tilt] of [[-0.11, 0.16, 0.35], [0, 0.26, 0], [0.11, 0.16, -0.35]]) {
		const blade = new THREE.Group();
		blade.position.set(x, 0.15, 0.02);
		blade.rotation.z = tilt;
		blade.rotation.x = -0.35;
		group.add(blade);
		const base = S.box(0.06, h, 0.12, BLUE, 0.4);
		base.position.y = h / 2;
		blade.add(base);
		const tip = S.box(0.05, 0.07, 0.09, FIN, 0.4);
		tip.position.y = h + 0.01;
		blade.add(tip);
	}
	// The white fins at the sides of the head : swept back, flat to the sides (seen whole from the side)
	for (const x of [-1, 1]) {
		const fin = new THREE.Group();
		fin.position.set(x * 0.24, 0.04, -0.12);
		fin.rotation.z = -x * 0.45;
		group.add(fin);
		for (const [y, h, lean] of [[0.0, 0.24, -1.3], [-0.04, 0.17, -1.8]]) {
			const blade = S.box(0.04, h, 0.1, FIN, 0.4);
			blade.geometry.translate(0, h / 2, 0);
			blade.position.y = y;
			blade.rotation.x = lean;
			fin.add(blade);
		}
	}
	// The whiskers : from the sides of the snout, a short stub out then hanging down (upright :
	// never seen end on from the camera)
	for (const x of [-1, 1]) {
		const whisker = new THREE.Group();
		whisker.position.set(x * 0.2, 0.0, 0.24);
		group.add(whisker);
		const stub = S.box(0.08, 0.045, 0.045, WHISKER, 0.45);
		stub.position.x = x * 0.04;
		whisker.add(stub);
		const down = S.box(0.045, 0.22, 0.045, WHISKER, 0.45);
		down.position.set(x * 0.085, -0.1, 0.0);
		down.rotation.z = x * 0.12;
		whisker.add(down);
	}
	return group;
}

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const bodies = [];
	for (const sway of [1, 0, -1]) {
		const { group, neck } = serpent(THREE, S, sway);
		const top = head(THREE, S);
		top.scale.setScalar(1.22);
		top.position.copy(neck).add(new THREE.Vector3(0, 0.1, 0.14));
		top.rotation.z = -sway * 0.1;
		top.rotation.x = 0.1;
		group.add(top);
		root.add(group);
		bodies.push(group);
	}
	S.ink(root);

	const views = sheet(S, "leviator", 35, options, { span: 2.2, y: 0.8 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			bodies.forEach((body, i) => { body.visible = i === 1 - step; });
		},
	};
}
