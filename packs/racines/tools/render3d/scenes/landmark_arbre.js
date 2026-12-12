// The outside of the masterpiece of the Racines : the giant hollow tree, its hollow on its foot ; the door of their small dungeons, a hollow stump
import { kit, BIG, SMALL } from "/scenes/landmark_kit.js";

export function build(THREE, S, options = {}) {
	const { group, put, hollow, scene } = kit(THREE, S);
	const rand = S.random(41);
	const tree = group("arbre");
	const add = (m, x, y, z) => put(tree, m, x, y, z);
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

	// The hollow stump : a wide cut trunk, its roots, a door of planks in its foot
	const stump = group("petit"); 
	const cut = put(stump, S.part(new THREE.CylinderGeometry(1.25, 1.5, 2.4, 9), "#7a5a3c", { facets: true }), 0, 1.2, -1);
	put(stump, S.part(new THREE.CylinderGeometry(1.2, 1.2, 0.08, 9), "#c8a46c"), 0, 2.42, -1);
	for (const r of [0.45, 0.85]) put(stump, S.part(new THREE.TorusGeometry(r, 0.04, 4, 14), "#9a7444", { flat: true }), 0, 2.47, -1).rotation.x = Math.PI / 2;
	for (const [x, z, a] of [[-1.45, -0.5, 0.9], [1.45, -0.5, -0.9], [-1.1, 0.1, 0.4], [1.15, 0.1, -0.4]]) { const root = put(stump, S.blob(0.55, 0.22, 0.28, "#6a4c32", { facets: true }), x, 0.12, z); root.rotation.y = a; }
	put(stump, S.box(0.9, 1.25, 0.2, "#a8703f", 0.2, { pattern: "planks", scale: 2, steps: 3 }), 0, 0.62, 0.52);
	put(stump, S.blob(0.08, 0.08, 0.06, "#e8c050"), 0.28, 0.62, 0.65);
	put(stump, S.blob(0.45, 0.3, 0.3, "#5e8a34", { facets: true }), -0.9, 2.5, -0.6);

	return scene([{ name: "landmark_arbre", part: "arbre", ...BIG }, { name: "petit_arbre", part: "petit", ...SMALL }]);
}
