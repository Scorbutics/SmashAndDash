// The line of Hypotrempe (116 Hypotrempe, 117 Hypocéan), in the manner of Cube World : blue sea horses upright on their
// curled tail, the long snout, the ridged cream belly, the red eyes. Hypotrempe : small, big headed, the fin on its
// back, the pointed crest. Hypocéan : taller, bristling with spikes, its wide fins ribbed with cream
import { block, decal, spike, plate, tube, scene } from "./water_parts.js";

const CREAM = "#f6d49c";

function seahorse(THREE, S, options, o) {
	const B = o.blue;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const lift = new THREE.Group();
	body.add(lift);
	// The tail curled on the ground : from the belly back, down, forward and curled in
	const tail = new THREE.Group();
	lift.add(tail);
	tube(THREE, S, tail, [[0, 0.35, -0.02], [0, 0.18, -0.12], [0, 0.07, -0.02], [0, 0.07, 0.15], [0.03, 0.16, 0.22], [0.05, 0.22, 0.14]], (t) => 0.12 * o.girth - t * 0.085 * o.girth, B, { rings: 36 });
	block(S, lift, 0.32 * o.girth, 0.36, 0.28 * o.girth, B, 0, 0.42, -0.02, 0.5);
	block(S, lift, 0.23 * o.girth, 0.3, 0.12, CREAM, 0, 0.39, 0.11 * o.girth, 0.48);
	for (const y of [0.46, 0.39, 0.32]) decal(S, lift, 0.19 * o.girth, 0.016, 0.02, "#c89c58", 0, y, 0.11 * o.girth + 0.063);
	const head = new THREE.Group();
	head.position.set(0, 0.77, 0.02);
	lift.add(head);
	block(S, head, 0.44, 0.38, 0.38, B, 0, 0, 0, 0.48);
	// The snout : a tube with its ring at the end
	tube(THREE, S, head, [[0, -0.07, 0.12], [0, -0.095, 0.27], [0, -0.1, 0.36]], () => 0.07, B, { rings: 6 });
	const mouth = block(S, head, 0.17, 0.17, 0.08, o.pale, 0, -0.1, 0.43, 0.5);
	decal(S, head, 0.06, 0.06, 0.02, "#23406a", 0, -0.1, 0.475, 0.5);
	for (const side of [-1, 1]) {
		decal(S, head, 0.12, 0.13, 0.035, "#ffffff", side * 0.14, 0.045, 0.186, 0.5);
		decal(S, head, 0.07, 0.09, 0.035, "#8c1c28", side * 0.125, 0.04, 0.203);
		decal(S, head, 0.025, 0.03, 0.02, "#ffffff", side * 0.125 - 0.012, 0.065, 0.223);
		if (o.angry) {
			const brow = block(S, head, 0.16, 0.045, 0.05, o.deep, side * 0.14, 0.13, 0.19);
			brow.rotation.z = side * 0.4;
		}
	}
	const fins = [];
	o.dress(head, lift, fins);
	return scene(S, root, options, o.view, (step) => {
		// It hops on its curled tail, the fins beating
		lift.position.y = step === 0 ? 0 : 0.06;
		lift.rotation.z = step * 0.1;
		head.rotation.z = -step * 0.1;
		tail.rotation.y = step * 0.2;
		for (const fin of fins) fin.rotation.y = fin.userData.yaw + fin.userData.side * step * 0.45;
	});
}

export function horsea(THREE, S, options) {
	const B = "#0c8cff";
	const PALE = "#8cd0fa";
	return seahorse(THREE, S, options, {
		blue: B, pale: PALE, deep: "#2468a8", girth: 1,
		view: { name: "hypotrempe", unit: 34, big: { span: 1.55, y: 0.5 } },
		dress(head, lift, fins) {
			for (const [x, y, dx, dy, len] of [[0, 0.16, 0, 0.7, 0.24], [-0.15, 0.12, -0.7, 0.6, 0.2], [0.15, 0.12, 0.7, 0.6, 0.2]]) {
				spike(THREE, S, head, 0.08, len, B, [x, y, -0.07], [dx, dy, -0.5], { sides: 5 });
			}
			// The side fins and the back one
			for (const side of [-1, 1]) {
				const fin = new THREE.Group();
				fin.position.set(side * 0.15, 0.48, -0.02);
				fin.userData = { yaw: 0, side };
				plate(THREE, S, fin, [[0, 0.04], [side * 0.17, 0.12], [side * 0.15, 0.02], [side * 0.19, -0.07], [0, -0.06]], 0.03, CREAM);
				lift.add(fin);
				fins.push(fin);
			}
			const back = plate(THREE, S, lift, [[0, 0.14], [0.2, 0.17], [0.15, 0.04], [0.21, -0.1], [0, -0.1]], 0.035, PALE);
			back.rotation.y = Math.PI / 2;
			back.position.set(0, 0.43, -0.15);
		},
	});
}

export function seadra(THREE, S, options) {
	const B = "#066ef4";
	const PALE = "#78c4fa";
	return seahorse(THREE, S, options, {
		blue: B, pale: PALE, deep: "#17406c", girth: 1.1, angry: true,
		view: { name: "hypocean", unit: 38, big: { span: 1.75, y: 0.6 } },
		dress(head, lift, fins) {
			// The crown of spikes
			for (const [x, y, dx, dy, len] of [[0, 0.16, 0, 0.9, 0.38], [-0.16, 0.12, -0.55, 0.75, 0.34], [0.16, 0.12, 0.55, 0.75, 0.34], [-0.19, -0.01, -0.9, 0.25, 0.28], [0.19, -0.01, 0.9, 0.25, 0.28]]) {
				spike(THREE, S, head, 0.08, len, B, [x, y, -0.07], [dx, dy, -0.5], { sides: 5 });
				const d = new THREE.Vector3(dx, dy, -0.5).normalize().multiplyScalar(len * 0.62);
				spike(THREE, S, head, 0.035, len * 0.45, PALE, [x + d.x, y + d.y, -0.07 + d.z], [dx, dy, -0.5], { sides: 5 });
			}
			// The wide fins, their cream spines
			for (const side of [-1, 1]) {
				const fin = new THREE.Group();
				fin.position.set(side * 0.16, 0.47, -0.07);
				fin.userData = { yaw: side * 0.15, side };
				plate(THREE, S, fin, [[0, 0.08], [side * 0.3, 0.24], [side * 0.23, 0.08], [side * 0.34, 0.01], [side * 0.22, -0.06], [side * 0.27, -0.18], [0, -0.1]], 0.035, B);
				for (const [x, y] of [[0.3, 0.24], [0.34, 0.01], [0.27, -0.18]]) {
					spike(THREE, S, fin, 0.032, Math.hypot(x, y) * 0.55, CREAM, [side * x * 0.52, y * 0.52, 0.025], [side * x, y, 0]);
				}
				lift.add(fin);
				fins.push(fin);
			}
			for (const [y, len] of [[0.56, 0.24], [0.4, 0.2], [0.24, 0.16]]) {
				spike(THREE, S, lift, 0.07, len, PALE, [0, y, -0.15], [0, 0.35, -1], { sides: 5, flat: 0.6 });
			}
		},
	});
}
