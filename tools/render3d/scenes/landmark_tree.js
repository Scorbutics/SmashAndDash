// The giant hollow tree outside (Graphic/GUI/Landmarks) : 10 x 11 blocks, its hollow on its foot, in the projection of the map
import { MATERIALS as M } from "./tones.js";

export function build(THREE, S, options = {}) {
	const rand = S.random(41);
	const root = new THREE.Group();
	const add = (m, x, y, z) => { m.position.set(x, y, z); root.add(m); return m; };
	const BARK = "#7d563a", DEEP = "#5e4030";
	// The trunk : ribs of bark around a thick column, flared at its foot into roots
	const trunk = S.part(new THREE.CylinderGeometry(1.15, 1.75, 6.4, 11, 4), BARK, { facets: true });
	add(trunk, 0, 3.2, -1.5);
	for (let k = 0; k < 11; k++) {
		const a = Math.PI * (0.05 + 0.9 * k / 10);
		const rib = S.box(0.34, 5.6, 0.34, k % 2 ? BARK : DEEP, 0.4);
		add(rib, Math.cos(a) * 1.42, 2.8, -1.5 + Math.sin(a) * 1.25);
		rib.rotation.z = Math.cos(a) * 0.1;
	}
	for (const [x, s] of [[-2.0, -1], [-1.25, -0.6], [1.25, 0.6], [2.0, 1]]) {
		const r = S.blob(0.75, 0.42, 0.42, DEEP, { facets: true });
		add(r, x, 0.28, -0.55 + Math.abs(s) * -0.3);
		r.rotation.z = -s * 0.35;
	}
	// The hollow, its rim
	add(S.blob(0.82, 1.12, 0.2, "#d8a868"), 0, 0.92, -0.12);
	add(S.blob(0.6, 0.95, 0.16, "#1c1412", { flat: true }), 0, 0.8, 0.06);
	// The branches, the canopy : clumps, light on the top left
	for (const [x, y, rz] of [[-1.9, 5.8, 0.8], [1.9, 5.6, -0.8]]) add(S.box(0.5, 2.8, 0.5, BARK, 0.45), x, y, -1.6).rotation.z = rz;
	const tones = ["#c8e03c", "#86c22c", "#6aa824", "#4e8f1c"];
	for (let i = 0; i < 34; i++) {
		const a = rand() * Math.PI * 2, d = Math.sqrt(rand());
		const x = Math.cos(a) * d * 3.5, y = 7.2 + Math.sin(a) * d * 1.7;
		const shade = Math.max(0, Math.min(3, Math.round((x + 3) / 3 + (8.4 - y) / 1.2)));
		add(S.clump(0.85 + rand() * 0.45, tones[shade], rand, 1), x, y, -1.8 + rand() * 1.2);
	}
	// Mushrooms, vines, lights in the leaves
	for (const [x, y] of [[-1.2, 2.4], [1.3, 3.2], [-0.9, 4.3]]) add(S.blob(0.34, 0.14, 0.24, "#d8423a"), x, y, -0.2);
	S.ink(root);
	return { root, views: [{ name: "landmark_tree", size: [480, 528], tile: 48, oblique: 0.8, supersample: 3, target: [0, -5.3], ink: 1.6, brush: 1 }] };
}
