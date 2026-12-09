// The line of Repentin (2054 Repentin, 2055 Repentir) : the "repentir" of a painting, a figure the painter covered with paint,
// that shows through. The first a faint figure, grey violet, its outline sketched in loose lines, dabs of cream paint over
// its lower half that do not quite hide it ; it floats, trailing off below. The second rises out of its canvas : the stretcher of
// wood behind it, half its body still under the paint, longer arms. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { figure, sketch, over, canvas, wood, eye }, k, canvas }
import { turn, step as stepOf, stroke } from "./parts.js";

export function buildRepentir(THREE, S, spec) {
	const C = spec.colors;
	const k = spec.k;
	const root = new THREE.Group();
	const floater = new THREE.Group();
	floater.position.y = 0.08 * k;
	root.add(floater);
	if (spec.canvas) {
		// The stretcher behind : a square of canvas on its frame of wood
		const canvas = S.box(0.56 * k, 0.6 * k, 0.03, C.canvas, 0.2);
		canvas.position.set(0, 0.3 * k, -0.14 * k);
		floater.add(canvas);
		for (const [x, y, w, h] of [[0, 0.6, 0.6, 0.04], [0, 0.0, 0.6, 0.04], [0.29, 0.3, 0.04, 0.62], [-0.29, 0.3, 0.04, 0.62]]) {
			const bar = S.box(w * k, h * k, 0.05, C.wood, 0.3);
			bar.position.set(x * k, y * k, -0.16 * k);
			floater.add(bar);
		}
	}
	// The figure : a head, a body that tapers off below
	const figure = new THREE.Group();
	floater.add(figure);
	const head = S.blob(0.16 * k, 0.15 * k, 0.15 * k, C.figure);
	head.position.y = 0.42 * k;
	figure.add(head);
	stroke(THREE, S, figure, { points: [[0, 0.34 * k, 0], [0, 0.22 * k, 0.0], [0.02 * k, 0.1 * k, -0.02 * k], [0, 0.0, -0.06 * k]], width: 0.34 * k, thick: 0.24 * k, color: C.figure, tip: C.figure, taper: 0.2 });
	const arms = [];
	for (const side of [-1, 1]) {
		const arm = new THREE.Group();
		arm.position.set(side * 0.15 * k, 0.28 * k, 0.02 * k);
		figure.add(arm);
		stroke(THREE, S, arm, { points: [[0, 0, 0], [side * 0.08 * k, -0.06 * k, 0.04 * k], [side * 0.12 * k, -(spec.canvas ? 0.16 : 0.1) * k, 0.08 * k]], width: 0.06 * k, thick: 0.05 * k, color: C.figure, taper: 0.5 });
		arms.push(arm);
	}
	// Its eyes : two pale slits
	for (const side of [-1, 1]) {
		const eye = S.blob(0.022 * k, 0.03 * k, 0.01, C.eye, { flat: true });
		eye.position.set(side * 0.055 * k, 0.44 * k, 0.145 * k);
		eye.userData.noInk = true;
		figure.add(eye);
	}
	// The paint over it : dabs of cream laid on its lower half and one side, overlapping, the figure showing between them
	const rand = S.random(spec.canvas ? 55 : 54);
	const dabs = spec.canvas ? 11 : 8;
	for (let i = 0; i < dabs; i++) {
		const a = -0.4 + rand() * 1.9;
		const y = (0.04 + rand() * 0.26) * k;
		const r = (0.05 + rand() * 0.035) * k;
		const dab = S.blob(r, r * 0.8, r * 0.35, i % 3 ? C.over : C.over2 ?? C.over);
		const rr = (0.16 - (y / k) * 0.1) * k;
		dab.position.set(Math.sin(a) * rr, y, Math.cos(a) * rr * 0.75);
		dab.lookAt(dab.position.clone().multiply(new THREE.Vector3(2, 1, 2)).add(new THREE.Vector3(0, 0, 0)));
		figure.add(dab);
	}
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			floater.position.y = 0.08 * k + step * 0.025;
			figure.rotation.z = step * 0.05;
			for (const [i, a] of arms.entries()) a.rotation.x = (i ? step : -step) * 0.3;
		},
	};
}
