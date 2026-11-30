// Kabuto, in the manner of Cube World : a dome of a carapace, brown, ridged along its middle, the two eye-like hollows
// on its back ; under its front edge the dark face and its two red eyes ; little yellow brown legs. Its walk : it
// scuttles, the shell rocking
import { block, decal, spike, scene } from "./water_parts.js";

const SHELL = "#8c5020";
const DEEP = "#482814";
const PALE = "#cc8c44";
const LEG = "#eca83c";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const legs = [];
	for (const side of [-1, 1]) {
		for (const [i, z] of [[0, 0.17], [1, -0.02], [2, -0.2]]) {
			const leg = new THREE.Group();
			leg.position.set(side * 0.24, 0.15, z);
			const upper = block(S, leg, 0.15, 0.065, 0.08, LEG, side * 0.07, -0.025, 0, 0.45);
			upper.rotation.z = -side * 0.55;
			spike(THREE, S, leg, 0.045, 0.12, LEG, [side * 0.13, -0.04, 0], [side * 0.35, -1, 0.2]);
			leg.userData = { z, phase: (i % 2 === 0 ? 1 : -1) * side };
			body.add(leg);
			legs.push(leg);
		}
	}
	const shell = new THREE.Group();
	shell.position.y = 0.2;
	body.add(shell);
	// The face under the front edge : dark, the red eyes
	block(S, shell, 0.5, 0.24, 0.4, "#241c1c", 0, 0.0, 0.16, 0.45);
	for (const side of [-1, 1]) {
		decal(S, shell, 0.15, 0.13, 0.04, "#f42c28", side * 0.13, -0.015, 0.365, 0.5);
		decal(S, shell, 0.04, 0.04, 0.02, "#ffffff", side * 0.13 - 0.03, 0.012, 0.39);
	}
	// The carapace : a dome, its rim, the ridge
	const dome = S.part(new THREE.SphereGeometry(1, 20, 10, 0, Math.PI * 2, 0, Math.PI / 2), SHELL);
	dome.scale.set(0.4, 0.37, 0.43);
	dome.position.set(0, 0.13, -0.04);
	shell.add(dome);
	const rim = S.part(new THREE.TorusGeometry(1, 0.1, 8, 28), PALE);
	rim.rotation.x = Math.PI / 2;
	rim.scale.set(0.39, 0.42, 0.4);
	rim.position.set(0, 0.13, -0.04);
	shell.add(rim);
	// (a patch lying on the dome : "x", "z" on its ellipsoid, flat to its surface)
	const patch = (x, z, w, d, color, out = 0.004) => {
		const y = 0.37 * Math.sqrt(Math.max(0, 1 - (x / 0.4) ** 2 - (z / 0.43) ** 2));
		const normal = new THREE.Vector3(x / 0.16, y / 0.137, z / 0.185).normalize();
		const mark = S.blob(w / 2, 0.018, d / 2, color, { flat: true });
		mark.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), normal);
		mark.position.set(x, 0.13 + y, -0.04 + z).addScaledVector(normal, out);
		mark.userData.noInk = true;
		shell.add(mark);
	};
	for (let i = 0; i < 15; i++) patch(0, -0.38 + i * 0.052, 0.045, 0.085, PALE, 0.008);
	for (const side of [-1, 1]) {
		patch(side * 0.18, -0.15, 0.23, 0.29, DEEP);
		patch(side * 0.185, -0.14, 0.1, 0.13, "#1c1010", 0.016);
		// The two bumps of the front
		patch(side * 0.13, 0.3, 0.07, 0.07, DEEP);
	}
	return scene(S, root, options, { name: "kabuto", unit: 35, big: { span: 1.35, y: 0.3 } }, (step) => {
		for (const leg of legs) {
			const p = leg.userData.phase * step;
			leg.position.z = leg.userData.z + p * 0.065;
			leg.position.y = 0.15 + (p > 0 ? 0.05 : 0);
		}
		shell.position.y = 0.2 + (step === 0 ? 0 : 0.035);
		shell.rotation.z = step * 0.1;
	});
}
