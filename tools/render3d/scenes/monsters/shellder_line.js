// The line of Kokiyas (90 Kokiyas, 91 Crustabri), in the manner of Cube World : purple bivalves, the dark inside, the
// face in it. Kokiyas : a small clam open, big eyes, its pink tongue hanging. Crustabri : the great shell and its
// spikes all around, the pale lip, the black pearl of a head grinning inside, its horn
import { block, decal, spike, tube, scene } from "./water_parts.js";

const DARK = "#15101e";

export function shellder(THREE, S, options) {
	const SHELL = "#5c38e4";
	const RIB = "#3c20a0";
	const LIP = "#a894f8";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const clam = new THREE.Group();
	clam.position.y = 0.32;
	body.add(clam);
	// The two valves : ribbed domes hinged behind, open in front
	const valves = [];
	for (const up of [1, -1]) {
		const valve = new THREE.Group();
		valve.position.set(0, 0, -0.26);
		clam.add(valve);
		const h = up > 0 ? 0.34 : 0.22;
		const dome = new THREE.Group();
		dome.position.set(0, up * 0.08, 0.26);
		valve.add(dome);
		const half = S.part(new THREE.SphereGeometry(1, 12, 6, 0, Math.PI * 2, 0, Math.PI / 2), SHELL, { facets: true, side: THREE.DoubleSide });
		half.scale.set(0.36, up * h, 0.31);
		dome.add(half);
		const lip = S.part(new THREE.TorusGeometry(1, 0.085, 8, 24), LIP);
		lip.rotation.x = Math.PI / 2;
		lip.scale.set(0.35, 0.3, 0.3);
		dome.add(lip);
		// The ribs : from the hinge over the dome
		for (const x of [-0.62, 0, 0.62]) {
			const w = Math.sqrt(1 - x * x * 0.8);
			const points = [];
			for (let i = 0; i <= 6; i++) {
				const a = 0.25 + i / 6 * 2.3;
				points.push([x * 0.36 * Math.sin(0.5 + a * 0.55), up * Math.sin(a) * h * w * 1.02, -Math.cos(a) * 0.31 * w]);
			}
			tube(THREE, S, dome, points, () => 0.032, RIB, { rings: 14, sides: 8 });
		}
		valve.rotation.x = -up * 0.15;
		valves.push(valve);
	}
	// The inside, the eyes, the tongue
	const inside = S.blob(0.29, 0.17, 0.22, DARK);
	inside.position.z = -0.03;
	clam.add(inside);
	for (const side of [-1, 1]) {
		decal(S, clam, 0.15, 0.15, 0.04, "#ffffff", side * 0.13, 0.035, 0.18, 0.5);
		decal(S, clam, 0.065, 0.085, 0.04, "#1c1a22", side * 0.115, 0.028, 0.2);
		decal(S, clam, 0.025, 0.03, 0.02, "#ffffff", side * 0.115 - 0.012, 0.05, 0.222);
	}
	const tongue = new THREE.Group();
	tongue.position.set(0, -0.11, 0.18);
	clam.add(tongue);
	block(S, tongue, 0.17, 0.06, 0.2, "#f468b8", 0, 0, 0.06, 0.45);
	const tip = block(S, tongue, 0.15, 0.15, 0.06, "#f468b8", 0, -0.07, 0.17, 0.45);
	tip.rotation.x = -0.2;
	decal(S, tongue, 0.018, 0.11, 0.02, "#b83c84", 0, -0.07, 0.205);
	// The little spikes of the hinge
	spike(THREE, S, clam, 0.09, 0.2, RIB, [0, 0.12, -0.24], [0, 0.6, -1]);
	return scene(S, root, options, { name: "kokiyas", unit: 34, big: { span: 1.4, y: 0.35 } }, (step) => {
		// It hops, its shell clapping, the tongue swinging
		clam.position.y = 0.32 + (step === 0 ? 0 : 0.07);
		clam.rotation.z = step * 0.14;
		valves[0].rotation.x = -0.15 - Math.abs(step) * 0.14;
		tongue.rotation.y = step * 0.4;
	});
}

export function cloyster(THREE, S, options) {
	const SHELL = "#6c30c4";
	const DEEP = "#46208c";
	const LIP = "#bc9cf8";
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const shell = new THREE.Group();
	shell.position.y = 0.54;
	body.add(shell);
	// The back : a faceted dome
	const back = S.blob(0.3, 0.38, 0.24, SHELL, { facets: true });
	back.position.z = -0.13;
	shell.add(back);
	// (a spike : purple, its pale point)
	const thorn = (x, y, z, dx, dy, dz, len, r = 0.1) => {
		spike(THREE, S, shell, r, len, SHELL, [x, y, z], [dx, dy, dz], { sides: 5 });
		const d = new THREE.Vector3(dx, dy, dz).normalize().multiplyScalar(len * 0.6);
		spike(THREE, S, shell, r * 0.46, len * 0.46, LIP, [x + d.x, y + d.y, z + d.z], [dx, dy, dz], { sides: 5 });
	};
	for (const side of [-1, 1]) {
		// The two sides of the shell, open in front, rising to a point
		const half = new THREE.Group();
		half.position.set(side * 0.24, -0.02, 0.0);
		half.rotation.z = -side * 0.22;
		half.rotation.y = side * 0.25;
		shell.add(half);
		const wall = S.blob(0.14, 0.4, 0.23, SHELL, { facets: true });
		half.add(wall);
		tube(THREE, S, half, [[-side * 0.03, -0.34, 0.12], [-side * 0.1, -0.12, 0.2], [-side * 0.09, 0.14, 0.2], [-side * 0.01, 0.38, 0.1]], (t) => 0.028 + Math.sin(t * Math.PI) * 0.022, LIP, { rings: 16, sides: 8 });
		// The great points on top, and those around
		thorn(side * 0.22, 0.24, -0.06, side * 0.45, 1, 0, 0.38, 0.11);
		thorn(side * 0.31, 0.12, 0, side, 0.55, 0.05, 0.36);
		thorn(side * 0.34, -0.1, 0, side, -0.05, 0.1, 0.33);
		thorn(side * 0.27, -0.26, 0, side, -0.55, 0.1, 0.26, 0.09);
		thorn(side * 0.17, -0.02, -0.28, side * 0.5, 0.1, -1, 0.22, 0.09);
	}
	thorn(0, 0.2, -0.3, 0, 0.55, -1, 0.26);
	thorn(0, -0.16, -0.32, 0, -0.15, -1, 0.2, 0.09);
	// The dark of the inside
	const hollow = S.blob(0.23, 0.31, 0.1, "#2a2438", { flat: true });
	hollow.position.z = 0.04;
	shell.add(hollow);
	// The feet of the shell
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		foot.position.set(side * 0.18, 0.2, 0.02);
		spike(THREE, S, foot, 0.1, 0.22, DEEP, [0, 0.05, 0], [side * 0.25, -1, 0.15], { sides: 5 });
		body.add(foot);
		feet.push(foot);
	}
	// The head : the black pearl, its eyes and grin, the horn
	const head = new THREE.Group();
	head.position.set(0, -0.04, 0.12);
	shell.add(head);
	head.add(S.blob(0.19, 0.2, 0.14, DARK));
	for (const side of [-1, 1]) {
		const white = decal(S, head, 0.11, 0.095, 0.04, "#ffffff", side * 0.08, 0.05, 0.13, 0.5);
		white.rotation.z = side * 0.35;
		decal(S, head, 0.042, 0.055, 0.04, "#1c1a22", side * 0.065, 0.04, 0.152);
	}
	decal(S, head, 0.15, 0.04, 0.04, "#ffffff", 0, -0.085, 0.13, 0.4);
	for (const side of [-1, 1]) {
		const corner = decal(S, head, 0.048, 0.032, 0.04, "#ffffff", side * 0.08, -0.067, 0.129);
		corner.rotation.z = side * 0.6;
	}
	spike(THREE, S, shell, 0.075, 0.36, "#eeeaff", [0, 0.2, 0.08], [0, 1, 0.25]);
	return scene(S, root, options, { name: "crustabri", unit: 40, big: { span: 1.75, y: 0.58 } }, (step) => {
		feet[0].position.z = 0.02 + step * 0.09;
		feet[1].position.z = 0.02 - step * 0.09;
		shell.position.y = 0.54 + (step === 0 ? 0 : 0.05);
		shell.rotation.z = step * 0.1;
		head.position.x = step * 0.02;
	});
}
