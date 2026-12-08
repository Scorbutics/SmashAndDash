// The line of Tubeline (2008 Tubeline, 2009 Vernicoque, 2010 Nuancielle) : a tube of paint that becomes a butterfly. The first
// a caterpillar of soft segments, the tube's label round its middle, its end crimped flat, a curl of paint out of its head ; the
// second a cocoon of varnish standing up, glossy, its drips ; the third a butterfly whose wings are colour swatches (bands of
// the colours of a palette), its antennae two brush strokes. (Not a scene : the pipeline renders the numbered ones.)
import { turn, step as stepOf, stroke } from "./parts.js";

// spec : { colors: { body, band, crimp, paint, feet }, segments: [[r, z]], head: r }
export function buildCaterpillar(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const segments = [];
	spec.segments.forEach(([r, z], i) => {
		const g = new THREE.Group();
		g.position.set(0, r, z);
		g.add(S.blob(r * 1.05, r, r, i === spec.band ? C.band : C.body));
		// (Little feet under each)
		for (const side of [-1, 1]) {
			const foot = S.blob(0.035, 0.03, 0.04, C.feet);
			foot.position.set(side * r * 0.55, -r * 0.88, 0);
			g.add(foot);
		}
		body.add(g);
		segments.push(g);
	});
	// The end of the tube : crimped flat, ribbed
	const last = spec.segments[spec.segments.length - 1];
	const crimp = S.box(last[0] * 2.1, last[0] * 1.3, 0.06, C.crimp, 0.2);
	crimp.position.set(0, last[0] * 1.05, last[1] - last[0] * 0.95);
	body.add(crimp);
	for (const k of [-1, 0, 1]) {
		const rib = S.box(last[0] * 2.0, 0.015, 0.07, C.feet, 0.3, { flat: true });
		rib.position.set(0, last[0] * 1.05 + k * 0.03, last[1] - last[0] * 0.95);
		rib.userData.noInk = true;
		body.add(rib);
	}
	// The head : the cap of the tube, a curl of paint squeezed out of its top
	const r = spec.head;
	const head = new THREE.Group();
	head.position.set(0, r * 1.1, spec.segments[0][1] + r * 0.9);
	body.add(head);
	head.add(S.blob(r * 1.08, r, r * 0.95, C.body));
	const cap = S.box(r * 0.9, r * 0.35, r * 0.9, C.crimp, 0.4);
	cap.position.y = r * 0.92;
	head.add(cap);
	stroke(THREE, S, head, { points: [[0, r * 1.05, 0], [0, r * 1.35, 0.02], [0.03, r * 1.55, -0.04], [0.0, r * 1.62, -0.11], [-0.05, r * 1.52, -0.13]], width: 0.09, thick: 0.07, color: C.paint, tip: C.paint, taper: 0.45 });
	S.eyes(THREE, head, { y: -r * 0.12, spread: r * 0.42, face: r * 0.9, size: 0.75, blush: null });
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			// The crawl : a wave along the segments
			const step = stepOf(view);
			segments.forEach((g, i) => { g.position.y = spec.segments[i][0] + Math.max(0, Math.sin(step * 1.6 + i * 1.3)) * 0.035 * Math.abs(step); });
			head.position.y = r * 1.1 + Math.abs(step) * 0.02;
		},
	};
}

// spec : { colors: { shell, gloss, drip, band }, size: [w, h, d] }
export function buildCocoon(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const [w, h, d] = spec.size;
	const shell = new THREE.Group();
	shell.position.y = h * 0.5;
	body.add(shell);
	shell.add(S.blob(w / 2, h / 2, d / 2, C.shell));
	// Its tip bent back, a band where the tube's label was
	const tip = S.blob(w * 0.28, h * 0.2, d * 0.28, C.shell);
	tip.position.set(0, h * 0.5, -d * 0.12);
	tip.rotation.x = -0.4;
	shell.add(tip);
	const band = S.blob(w / 2 * 1.03, h * 0.08, d / 2 * 1.03, C.band);
	band.position.y = -h * 0.12;
	shell.add(band);
	// The gloss of the varnish : pale streaks on its front
	for (const [x, y, l] of [[-w * 0.2, h * 0.14, h * 0.26], [-w * 0.1, h * 0.2, h * 0.12]]) {
		const g = S.box(0.03, l, 0.02, C.gloss, 0.45, { flat: true });
		g.position.set(x, y, d / 2 * 0.93);
		g.rotation.z = 0.15;
		g.userData.noInk = true;
		shell.add(g);
	}
	// The drips running down
	for (const [x, z, l] of [[w * 0.3, d * 0.25, h * 0.3], [-w * 0.34, -d * 0.1, h * 0.22], [w * 0.05, -d * 0.4, h * 0.26]]) {
		stroke(THREE, S, shell, { points: [[x, h * 0.05, z], [x * 1.05, -h * 0.05 - l * 0.4, z * 1.05], [x * 1.08, -h * 0.05 - l, z * 1.08]], width: 0.05, thick: 0.03, color: C.drip, taper: 0.7 });
	}
	// The eyes half closed (a varnish hardening : it waits)
	for (const side of [-1, 1]) {
		const lid = S.box(0.08, 0.025, 0.03, "#2a2420", 0.45, { flat: true });
		lid.position.set(side * w * 0.17, h * 0.05, d / 2 * 0.97);
		lid.userData.noInk = true;
		shell.add(lid);
	}
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			// It barely moves : a hop in place
			const step = stepOf(view);
			shell.position.y = h * 0.5 + Math.abs(step) * 0.03;
			shell.rotation.z = step * 0.06;
		},
	};
}

// spec : { colors: { body, antenna, swatches: [[colours of a wing, from the body out]], rim }, wings: [w, h], body: [r, l] }
export function buildButterfly(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const flyer = new THREE.Group();
	flyer.position.y = 0.42;
	root.add(flyer);
	const [br, bl] = spec.body;
	const thorax = S.blob(br, br * 1.1, bl * 0.5, C.body);
	flyer.add(thorax);
	const abdomen = S.blob(br * 0.8, br * 0.85, bl * 0.55, C.body);
	abdomen.position.set(0, -0.03, -bl * 0.55);
	flyer.add(abdomen);
	const head = new THREE.Group();
	head.position.set(0, br * 0.55, bl * 0.42);
	flyer.add(head);
	head.add(S.blob(br * 1.35, br * 1.25, br * 1.15, C.body));
	S.eyes(THREE, head, { y: -0.01, spread: br * 0.55, face: br * 1.0, size: 0.7, blush: null });
	for (const side of [-1, 1]) {
		stroke(THREE, S, head, { points: [[side * 0.03, br * 0.9, 0], [side * 0.07, br * 1.6, 0.02], [side * 0.11, br * 2.1, -0.03], [side * 0.15, br * 2.3, -0.1]], width: 0.035, thick: 0.025, color: C.antenna, tip: "#1b1712", taper: 0.6 });
	}
	// The wings : spread to the sides, flat, each a fan of swatches (bands from the body out), raised in a V that beats
	const [ww, wh] = spec.wings;
	const wings = [];
	for (const side of [-1, 1]) {
		const wing = new THREE.Group();
		wing.position.set(side * br * 0.5, br * 0.4, -0.08);
		flyer.add(wing);
		wings.push({ wing, side });
		for (const [part, scale, z] of [["fore", 1, wh * 0.32], ["hind", 0.75, -wh * 0.3]]) {
			const bands = C.swatches[part === "fore" ? 0 : 1];
			const n = bands.length;
			const bw = ww * scale / n;
			bands.forEach((color, i) => {
				const depth = wh * scale * (part === "fore" ? 0.62 : 0.6) * (1 - i * 0.07);
				const piece = S.box(bw * 1.03, 0.03, depth, color, 0.3);
				piece.position.set(side * bw * (i + 0.5), 0, z * (1 + i * 0.1));
				wing.add(piece);
			});
		}
	}
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			// The flight : the wings beat, the body bobs
			const step = stepOf(view);
			const lift = [1.25, 0.95, 0.6][view.column ?? 1] ?? 0.95;
			for (const { wing, side } of wings) wing.rotation.z = side * lift;
			flyer.position.y = 0.42 + step * 0.03;
		},
	};
}
