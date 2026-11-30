// The line of Poissirène (118 Poissirène, 119 Poissoroy), in the manner of Cube World : fish with a horn and long flowing
// fins, floating just above the ground. Poissirène : white, orange red patches, big eyes, pink lips, the veil of its
// tail. Poissoroy : orange red, black patches, the long horn, its great white fins raised like wings
import { block, decal, spike, plate, scene } from "./water_parts.js";

const WHITE = "#e8ecff";
const RED = "#f43c14";
const HORN = "#f8dc88";

// A veil : a fin from a pivot, "points" [z back, y up] its shape, turning around y (kept for the walk)
function veil(THREE, S, parent, points, color, position, yaw, roll, fins, side) {
	const fin = new THREE.Group();
	fin.position.set(...position);
	fin.rotation.set(0, yaw, roll);
	const sheet = plate(THREE, S, fin, points, 0.035, color);
	sheet.rotation.y = Math.PI / 2;
	parent.add(fin);
	fins.push({ fin, yaw, roll, side });
	return fin;
}

function fish(THREE, S, options, o) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const swim = new THREE.Group();
	swim.position.y = o.height;
	body.add(swim);
	block(S, swim, 0.44, 0.44, 0.48, o.skin, 0, 0, 0.02, 0.5);
	block(S, swim, 0.28, 0.3, 0.22, o.skin, 0, 0, -0.25, 0.5);
	// The eyes at the front corners, the lips
	for (const side of [-1, 1]) {
		const eye = new THREE.Group();
		eye.position.set(side * 0.15, 0.04, 0.235);
		eye.rotation.y = side * 0.45;
		swim.add(eye);
		decal(S, eye, 0.13, 0.15, 0.04, "#ffffff", 0, 0, 0.012, 0.5);
		decal(S, eye, 0.07, 0.095, 0.04, "#1c1a22", -side * 0.008, -0.004, 0.028);
		decal(S, eye, 0.025, 0.032, 0.02, "#ffffff", -0.016, 0.022, 0.05);
		if (o.angry) {
			const brow = decal(S, eye, 0.16, 0.035, 0.03, "#1c1a22", 0, 0.088, 0.03);
			brow.rotation.z = side * 0.35;
		}
	}
	block(S, swim, 0.15, 0.065, 0.1, "#f4708c", 0, -0.08, 0.27, 0.5);
	block(S, swim, 0.12, 0.05, 0.08, "#d84868", 0, -0.145, 0.25, 0.5);
	const fins = [];
	o.dress(swim, fins);
	return scene(S, root, options, o.view, (step) => {
		// It swims in the air : a bob, the body swaying, the veils beating
		swim.position.y = o.height + (step === 0 ? 0 : 0.045);
		swim.rotation.y = step * 0.14;
		swim.rotation.z = step * 0.07;
		for (const { fin, yaw, roll, side } of fins) {
			fin.rotation.y = yaw + (side === 0 ? -step * 0.55 : side * step * 0.3);
			fin.rotation.z = roll + side * Math.abs(step) * 0.22;
		}
	});
}

export function goldeen(THREE, S, options) {
	return fish(THREE, S, options, {
		skin: WHITE, height: 0.45, view: { name: "poissirene", unit: 41, big: { span: 1.55, y: 0.45 } },
		dress(swim, fins) {
			// The red patches : the forehead, the back, the flanks
			block(S, swim, 0.3, 0.12, 0.38, RED, 0, 0.175, 0.07, 0.48);
			block(S, swim, 0.14, 0.11, 0.05, RED, 0, 0.13, 0.245, 0.45);
			block(S, swim, 0.3, 0.2, 0.08, RED, 0, 0.0, -0.33, 0.45);
			for (const side of [-1, 1]) block(S, swim, 0.05, 0.22, 0.2, RED, side * 0.208, -0.06, -0.09, 0.45);
			spike(THREE, S, swim, 0.06, 0.3, HORN, [0, 0.16, 0.19], [0, 0.85, 0.6]);
			// The dorsal fin
			veil(THREE, S, swim, [[-0.08, 0], [0.04, 0.17], [0.3, 0.2], [0.22, 0.06], [0.2, -0.02]], WHITE, [0, 0.19, -0.03], 0, 0, fins, 0);
			// The tail : two long veils, a red root
			for (const side of [-1, 1]) {
				veil(THREE, S, swim, [[0, 0.03], [0.14, 0.24], [0.36, 0.27], [0.28, 0.08], [0.18, 0], [0.31, -0.1], [0.34, -0.26], [0.14, -0.2], [0, -0.05]], WHITE, [side * 0.07, 0, -0.34], -side * 0.5, -side * 0.2, fins, 0);
			}
			// The side fins
			for (const side of [-1, 1]) {
				veil(THREE, S, swim, [[-0.04, 0.03], [0.16, 0.08], [0.28, -0.03], [0.22, -0.2], [0.06, -0.14]], WHITE, [side * 0.23, -0.08, 0.0], -side * 0.75, side * 0.25, fins, side);
			}
		},
	});
}

export function seaking(THREE, S, options) {
	const BLACK = "#2a2630";
	return fish(THREE, S, options, {
		skin: RED, height: 0.5, angry: true, view: { name: "poissoroy", unit: 42, big: { span: 1.8, y: 0.62 } },
		dress(swim, fins) {
			block(S, swim, 0.19, 0.07, 0.38, BLACK, 0, 0.2, -0.07, 0.45);
			block(S, swim, 0.1, 0.18, 0.08, BLACK, 0, -0.02, -0.34, 0.45);
			for (const side of [-1, 1]) {
				block(S, swim, 0.04, 0.16, 0.14, BLACK, side * 0.212, 0.03, -0.06, 0.45);
				block(S, swim, 0.03, 0.11, 0.11, BLACK, side * 0.135, -0.04, -0.27, 0.45);
			}
			block(S, swim, 0.3, 0.1, 0.34, WHITE, 0, -0.19, 0.02, 0.45);
			spike(THREE, S, swim, 0.065, 0.4, HORN, [0, 0.2, 0.15], [0, 0.95, 0.4]);
			veil(THREE, S, swim, [[-0.1, 0], [0.04, 0.22], [0.3, 0.3], [0.21, 0.1], [0.28, 0]], WHITE, [0, 0.19, -0.1], 0, 0, fins, 0);
			for (const side of [-1, 1]) {
				veil(THREE, S, swim, [[0, 0.04], [0.12, 0.3], [0.34, 0.36], [0.28, 0.12], [0.18, 0], [0.32, -0.14], [0.34, -0.32], [0.12, -0.24], [0, -0.06]], WHITE, [side * 0.07, 0, -0.34], -side * 0.5, -side * 0.2, fins, 0);
			}
			// The great fins : raised at the sides like wings, seen from the front
			for (const side of [-1, 1]) {
				const wing = new THREE.Group();
				wing.position.set(side * 0.2, -0.02, -0.06);
				swim.add(wing);
				plate(THREE, S, wing, [[0, 0.04], [0.08, 0.28], [0.22, 0.5], [0.32, 0.46], [0.27, 0.28], [0.33, 0.1], [0.24, -0.02], [0.31, -0.18], [0.14, -0.2], [0, -0.1]].map(([x, y]) => [side * x, y]), 0.035, WHITE);
				wing.rotation.y = side * 0.45;
				fins.push({ fin: wing, yaw: side * 0.45, roll: 0, side });
			}
		},
	});
}
