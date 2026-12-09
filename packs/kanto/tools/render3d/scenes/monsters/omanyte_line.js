// The line of Amonita (138 Amonita, 139 Amonistar), in the manner of Cube World : a coiled shell of stepped soft blocks,
// banded, carried on the back, the blue body under its opening : the big eyes and the tentacles. Amonistar : a greater
// shell bristling with spikes, the beak with its teeth, longer tentacles
import { block, decal, spike, tube, scene } from "./water_parts.js";

const SHELL = "#f0c484";
const BAND = "#b8844c";
const BLUE = "#1e9cec";
const PALE = "#74ccfc";

// The shell : rings of the coil from its mouth (front, low) over the top and curled behind
function coil(THREE, S, parent, k, width, spikes) {
	const centre = [0, 0.36 * k, -0.12 * k];
	// The core and the whorl on the sides
	const core = S.blob(width * 0.46 * k, 0.25 * k, 0.25 * k, SHELL);
	core.position.set(...centre);
	parent.add(core);
	for (const side of [-1, 1]) {
		for (const [r, color, out] of [[0.17, BAND, 0.43], [0.12, SHELL, 0.48], [0.065, BAND, 0.52]]) {
			const ring = S.blob(0.04 * k, r * k, r * k, color);
			ring.position.set(side * width * out * k, centre[1] - 0.02 * k, centre[2] - 0.02 * k);
			parent.add(ring);
		}
	}
	// The segments around it, thicker towards the mouth
	const count = 9;
	for (let i = 0; i < count; i++) {
		const t = i / (count - 1);
		const a = -2.1 + t * 3.55;
		const size = 0.62 + t * 0.38;
		const piece = new THREE.Group();
		piece.position.set(0, centre[1] + Math.cos(a) * 0.22 * k, centre[2] + Math.sin(a) * 0.22 * k);
		piece.rotation.x = a;
		parent.add(piece);
		block(S, piece, width * size * k, 0.17 * size * k, 0.19 * size * k, i % 2 ? BAND : SHELL, 0, 0, 0, 0.45);
		if (spikes && i >= 1 && i % 2 === 0) {
			for (const x of [-0.38, 0, 0.38]) {
				spike(THREE, S, piece, 0.065 * k, 0.19 * k, "#fbe4b8", [x * width * size * k, 0.06 * k, 0], [x * 1.2, 1, 0], { sides: 5 });
			}
		}
	}
}

function ammonite(THREE, S, options, o) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const k = o.k;
	const shell = new THREE.Group();
	shell.position.set(0, 0.09 * k, -0.03 * k);
	body.add(shell);
	coil(THREE, S, shell, k * 1.18, o.width, o.spikes);
	// The head, under the mouth of the shell
	const head = new THREE.Group();
	head.position.set(0, 0.25 * k, 0.27 * k);
	head.scale.setScalar(1.12);
	body.add(head);
	block(S, head, 0.42 * k, 0.27 * k, 0.24 * k, BLUE, 0, 0, 0, 0.48);
	for (const side of [-1, 1]) {
		decal(S, head, 0.16 * k, 0.17 * k, 0.04, "#ffffff", side * 0.115 * k, 0.025 * k, 0.122 * k, 0.5);
		decal(S, head, 0.08 * k, 0.115 * k, 0.04, "#1c1a22", side * 0.095 * k, 0.018 * k, 0.122 * k + 0.017);
		decal(S, head, 0.025 * k, 0.032 * k, 0.02, "#ffffff", side * 0.095 * k - 0.012, 0.04 * k, 0.122 * k + 0.04);
		if (o.spikes) {
			const brow = decal(S, head, 0.15 * k, 0.04 * k, 0.04, "#14486c", side * 0.11 * k, 0.1 * k, 0.122 * k + 0.02);
			brow.rotation.z = side * 0.35;
		}
	}
	if (o.spikes) {
		// The mouth and its teeth
		decal(S, head, 0.17 * k, 0.07 * k, 0.04, "#5c2430", 0, -0.085 * k, 0.122 * k + 0.004);
		for (const x of [-0.055, 0.055]) {
			spike(THREE, S, head, 0.028 * k, 0.09 * k, "#ffe878", [x * k, -0.06 * k, 0.15 * k], [0, -1, 0.15]);
		}
	}
	// The tentacles : in front and at the sides, along the ground
	const tentacles = [];
	for (const [x, z, dx, dz, phase] of o.tentacles) {
		const tentacle = new THREE.Group();
		tentacle.position.set(x * k, 0.18 * k, z * k);
		body.add(tentacle);
		tube(THREE, S, tentacle, [[0, 0, 0], [dx * 0.45 * k, -0.09 * k, dz * 0.45 * k], [dx * 0.8 * k, -0.135 * k, dz * 0.8 * k], [dx * 1.1 * k, -0.08 * k, dz * 1.1 * k]], (t) => (0.062 - t * 0.032) * k, phase > 0 ? BLUE : PALE, { rings: 14, sides: 10 });
		tentacle.userData.phase = phase;
		tentacles.push(tentacle);
	}
	return scene(S, root, options, o.view, (step) => {
		for (const tentacle of tentacles) {
			const p = tentacle.userData.phase * step;
			tentacle.rotation.y = p * 0.35;
			tentacle.position.y = 0.18 * k + (p > 0 ? 0.05 * k : 0);
		}
		body.position.y = step === 0 ? 0 : 0.025;
		shell.rotation.z = step * 0.09;
		head.rotation.z = -step * 0.05;
	});
}

export function omanyte(THREE, S, options) {
	return ammonite(THREE, S, options, {
		k: 1, width: 0.42, spikes: false,
		tentacles: [[-0.07, 0.3, -0.08, 0.18, 1], [0.07, 0.3, 0.08, 0.18, -1], [-0.16, 0.25, -0.2, 0.12, -1], [0.16, 0.25, 0.2, 0.12, 1], [-0.18, 0.08, -0.24, -0.02, 1], [0.18, 0.08, 0.24, -0.02, -1]],
		view: { name: "amonita", unit: 37, big: { span: 1.45, y: 0.36 } },
	});
}

export function omastar(THREE, S, options) {
	return ammonite(THREE, S, options, {
		k: 1.2, width: 0.46, spikes: true,
		tentacles: [[-0.09, 0.29, -0.13, 0.22, 1], [0.09, 0.29, 0.13, 0.22, -1], [-0.17, 0.24, -0.31, 0.15, -1], [0.17, 0.24, 0.31, 0.15, 1], [-0.19, 0.06, -0.36, -0.03, 1], [0.19, 0.06, 0.36, -0.03, -1], [-0.16, -0.08, -0.28, -0.2, -1], [0.16, -0.08, 0.28, -0.2, 1]],
		view: { name: "amonistar", unit: 32, big: { span: 1.75, y: 0.48 } },
	});
}
