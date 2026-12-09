// The line of Tambourin (2052 Tambourin, 2053 Timbalonnerre) : the drums of the storm. The first a little drum on two legs, red,
// its rims white, its cords in zigzags, each beat a spark of thunder over its skin ; the second a big kettledrum of copper on
// three legs, its arms two mallets, lightning over its skin. (Not a scene : the pipeline renders the numbered ones.)
//   spec : { colors: { shell, rim, skin, cord, feet, stick, felt }, kind: "drum" | "kettle" }
import { turn, step as stepOf, stroke, spark } from "./parts.js";

export function buildDrum(THREE, S, spec) {
	const C = spec.colors;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	const arms = [];
	const sparks = new THREE.Group();
	let face;
	if (spec.kind === "drum") {
		for (const side of [-1, 1]) {
			const f = S.box(0.06, 0.08, 0.07, C.feet, 0.4);
			f.position.set(side * 0.09, 0.04, 0.02);
			body.add(f);
			feet.push(f);
		}
		const r = 0.17, h = 0.22, y0 = 0.08;
		const shell = S.part(new THREE.CylinderGeometry(r, r, h, 20), C.shell);
		shell.position.y = y0 + h / 2;
		body.add(shell);
		for (const y of [y0 + 0.015, y0 + h - 0.015]) {
			const rim = S.part(new THREE.CylinderGeometry(r * 1.05, r * 1.05, 0.035, 20), C.rim);
			rim.position.y = y;
			body.add(rim);
		}
		const skin = S.part(new THREE.CylinderGeometry(r * 0.98, r * 0.98, 0.01, 20), C.skin, { flat: true });
		skin.position.y = y0 + h + 0.005;
		body.add(skin);
		// The cords : a zigzag round the shell
		for (let i = 0; i < 10; i++) {
			const a = i * Math.PI / 5, b = (i + 0.5) * Math.PI / 5;
			const up = i % 2 === 0;
			stroke(THREE, S, body, { points: [[Math.sin(a) * r * 1.01, y0 + (up ? 0.03 : h - 0.03), Math.cos(a) * r * 1.01], [Math.sin(b) * r * 1.01, y0 + (up ? h - 0.03 : 0.03), Math.cos(b) * r * 1.01]], width: 0.012, thick: 0.008, color: C.cord, taper: 1 });
		}
		for (const side of [-1, 1]) {
			const stick = new THREE.Group();
			stick.position.set(side * r * 1.05, y0 + h * 0.6, 0.03);
			body.add(stick);
			stroke(THREE, S, stick, { points: [[0, 0, 0], [side * 0.04, 0.08, 0.02], [side * 0.03, 0.16, 0.04]], width: 0.022, thick: 0.022, color: C.stick, taper: 0.8 });
			const tip = S.blob(0.025, 0.025, 0.025, C.felt);
			tip.position.set(side * 0.03, 0.17, 0.04);
			stick.add(tip);
			arms.push(stick);
		}
		for (const [x, z, d] of [[0.05, 0.03, [0.6, 1, 0.2]], [-0.07, -0.02, [-0.6, 1, -0.2]]]) spark(THREE, S, sparks, { at: [x, y0 + h + 0.02, z], direction: d, size: 0.12, width: 0.028 });
		face = { y: y0 + h * 0.5, z: r + 0.004, spread: 0.06, size: 0.8 };
	} else {
		const y0 = 0.16;
		for (let i = 0; i < 3; i++) {
			const a = i * Math.PI * 2 / 3 + Math.PI;
			const leg = new THREE.Group();
			leg.position.set(Math.sin(a) * 0.18, y0, Math.cos(a) * 0.18);
			body.add(leg);
			stroke(THREE, S, leg, { points: [[0, 0, 0], [Math.sin(a) * 0.04, -0.08, Math.cos(a) * 0.04], [Math.sin(a) * 0.06, -0.16, Math.cos(a) * 0.06]], width: 0.04, thick: 0.04, color: C.feet, taper: 0.8 });
			feet.push(leg);
		}
		const bowl = S.blob(0.3, 0.22, 0.3, C.shell);
		bowl.position.y = y0 + 0.2;
		body.add(bowl);
		const rim = S.part(new THREE.CylinderGeometry(0.31, 0.31, 0.04, 24), C.rim);
		rim.position.y = y0 + 0.38;
		body.add(rim);
		const skin = S.part(new THREE.CylinderGeometry(0.29, 0.29, 0.01, 24), C.skin, { flat: true });
		skin.position.y = y0 + 0.4;
		body.add(skin);
		// Its cap of cut-off bowl : the bowl's top under the skin is hidden ; screws round the rim
		for (let i = 0; i < 8; i++) {
			const a = i * Math.PI / 4;
			const screw = S.box(0.03, 0.06, 0.03, C.rim, 0.3);
			screw.position.set(Math.sin(a) * 0.3, y0 + 0.34, Math.cos(a) * 0.3);
			body.add(screw);
		}
		for (const side of [-1, 1]) {
			const mallet = new THREE.Group();
			mallet.position.set(side * 0.32, y0 + 0.22, 0.04);
			body.add(mallet);
			const hand = S.blob(0.05, 0.05, 0.05, C.shell);
			mallet.add(hand);
			stroke(THREE, S, mallet, { points: [[0, 0, 0], [side * 0.02, 0.12, 0.04], [side * 0.0, 0.24, 0.08]], width: 0.025, thick: 0.025, color: C.stick, taper: 0.9 });
			const felt = S.blob(0.045, 0.045, 0.045, C.felt);
			felt.position.set(0, 0.25, 0.08);
			mallet.add(felt);
			arms.push(mallet);
		}
		for (const [x, z, d] of [[0.08, 0.04, [0.5, 1, 0.3]], [-0.1, -0.03, [-0.5, 1, -0.2]], [0.0, -0.1, [0.1, 1, -0.5]]]) spark(THREE, S, sparks, { at: [x, y0 + 0.42, z], direction: d, size: 0.18, width: 0.035 });
		face = { y: y0 + 0.2, z: 0.3 * 0.98, spread: 0.08, size: 1.0 };
	}
	body.add(sparks);
	S.eyes(THREE, body, { y: face.y, spread: face.spread, face: face.z, size: face.size, blush: "#f0a0a0" });
	S.ink(root);
	return {
		root,
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			for (const [i, a] of arms.entries()) a.rotation.x = (i ? step : -step) * 0.6;
			body.position.y = Math.abs(step) * 0.015;
			body.rotation.z = step * 0.04;
			sparks.rotation.y = step * 0.4;
			if (spec.kind === "drum") {
				feet[0].position.z = 0.02 + step * 0.03;
				feet[1].position.z = 0.02 - step * 0.03;
			}
		},
	};
}
