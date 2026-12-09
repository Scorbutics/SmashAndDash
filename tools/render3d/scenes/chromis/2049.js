// Givrelin (Givre) : a pane of window glass in its white frame, on which the frost has drawn ferns ; its face in the middle of
// the frost, two little feet under the frame. It lives on the peaks. It never evolves. It shuffles
import { sheet, turn, step as stepOf, stroke } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { glass: "#9ccbe2", frame: "#f4f2ee", frost: "#ffffff", feet: "#9cc4d8", shadow: "#a8c8da" };
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const f = S.blob(0.05, 0.035, 0.06, C.feet);
		f.position.set(side * 0.1, 0.035, 0.0);
		body.add(f);
		feet.push(f);
	}
	const pane = new THREE.Group();
	pane.position.y = 0.3;
	body.add(pane);
	const w = 0.36, h = 0.46;
	pane.add(S.box(w, h, 0.03, C.glass, 0.2));
	// The frame : four bars, and the cross bar
	for (const [x, y, fw, fh] of [[0, h / 2, w + 0.05, 0.05], [0, -h / 2, w + 0.05, 0.05], [w / 2, 0, 0.05, h], [-w / 2, 0, 0.05, h]]) {
		const bar = S.box(fw, fh, 0.06, C.frame, 0.3);
		bar.position.set(x, y, 0);
		pane.add(bar);
	}
	// The frost : ferns from the corners, white strokes with little leaves
	const fern = (start, dir, len, side) => {
		const pts = [];
		for (let i = 0; i <= 4; i++) {
			const t = i / 4;
			pts.push([start[0] + dir[0] * len * t + Math.sin(t * 3) * 0.02 * side, start[1] + dir[1] * len * t, 0.018]);
		}
		stroke(THREE, S, pane, { points: pts, width: 0.024, thick: 0.008, color: C.frost, taper: 0.4 });
		for (let i = 1; i < 4; i++) {
			const [px, py] = pts[i];
			for (const s of [-1, 1]) {
				const leaf = S.box(0.07 * (1 - i * 0.18), 0.016, 0.005, C.frost, 0.3, { flat: true });
				leaf.position.set(px + s * 0.018, py + 0.01, 0.019);
				leaf.rotation.z = s * 0.7 + Math.atan2(dir[1], dir[0]) - Math.PI / 2;
				leaf.userData.noInk = true;
				pane.add(leaf);
			}
		}
	};
	fern([-w / 2 + 0.02, -h / 2 + 0.02], [0.5, 1], 0.22, 1);
	fern([w / 2 - 0.02, -h / 2 + 0.02], [-0.45, 1], 0.2, -1);
	fern([w / 2 - 0.02, h / 2 - 0.02], [-0.6, -1], 0.16, 1);
	fern([-w / 2 + 0.02, h / 2 - 0.02], [0.5, -1], 0.14, -1);
	S.eyes(THREE, pane, { y: 0.03, spread: 0.06, face: 0.02, size: 0.8, blush: "#f4b8c8" });
	S.ink(root);
	return {
		root,
		views: sheet(S, "givrelin", 40, options, { span: 1.2, y: 0.34 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.z = step * 0.03;
			feet[1].position.z = -step * 0.03;
			pane.rotation.z = step * 0.06;
			pane.position.y = 0.3 + Math.abs(step) * 0.015;
		},
	};
}
