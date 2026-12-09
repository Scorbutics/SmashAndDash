// The line of Oursinet (2024 Oursinet, 2025 Oursinard) : a sea urchin whose spines are brushes. A round shell, deep violet,
// its spines strokes of its colour that end in a tuft dipped in paint ; small eyes under them, little tube feet. The second a
// big one, its spines long brushes. It creeps. (Not a scene : the pipeline renders
// the numbered ones.)
//   spec : { colors: { shell, spine, feet, tips: [colours] }, r, spines: [count, length] }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildUrchin(THREE, S, spec) {
	const C = spec.colors;
	const r = spec.r;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (let i = 0; i < 6; i++) {
		const a = i * Math.PI / 3 + 0.5;
		const f = S.blob(0.035, 0.03, 0.035, C.feet);
		f.position.set(Math.sin(a) * r * 0.55, 0.025, Math.cos(a) * r * 0.55);
		body.add(f);
		feet.push(f);
	}
	const hull = new THREE.Group();
	hull.position.y = r * 0.85;
	body.add(hull);
	hull.add(S.blob(r, r * 0.82, r, C.shell));
	// The spines : on a sphere (golden spiral), not on the face nor under it
	const [n, length] = spec.spines;
	let tipIndex = 0;
	for (let i = 0; i < n; i++) {
		const y = 1 - (i + 0.5) / n * 1.45;
		const rr = Math.sqrt(Math.max(0, 1 - y * y));
		const a = i * 2.39996;
		const nx = Math.cos(a) * rr, nz = Math.sin(a) * rr;
		if (y < -0.35) continue;
		if (nz > 0.6 && y < 0.55 && Math.abs(nx) < 0.65) continue;
		const base = [nx * r * 0.9, y * r * 0.78, nz * r * 0.9];
		const l = length * (0.8 + ((i * 7) % 5) * 0.06);
		const end = [nx * (r + l), y * (r * 0.8 + l), nz * (r + l)];
		const color = C.tips[tipIndex++ % C.tips.length];
		stroke(THREE, S, hull, { points: [base, [(base[0] + end[0]) / 2, (base[1] + end[1]) / 2, (base[2] + end[2]) / 2], end], width: 0.03, thick: 0.03, color: C.spine, tip: color, taper: 1.6 });
	}
	S.eyes(THREE, hull, { y: -r * 0.12, spread: r * 0.36, face: r * 0.95, size: Math.min(1, r * 4.2), blush: "#e890a8" });
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			hull.position.y = r * 0.85 + Math.abs(step) * 0.015;
			hull.rotation.y = step * 0.08;
			feet.forEach((f, i) => { f.position.y = 0.025 + ((i % 2 ? step : -step) > 0 ? 0.015 : 0); });
		},
	};
}
