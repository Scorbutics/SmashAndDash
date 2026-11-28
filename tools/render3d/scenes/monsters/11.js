// Chrysacier (Metapod), cute, in the manner of Cube World : a green cocoon, a faceted shell (its plates) swelling at its
// middle, bent back to a point on its top (the crescent seen from its side), its narrow half closed eyes on the front of
// the shell. It does not walk : it wobbles. Its character sheet for the map and a big view
import { sheet, turn, step as stepOf } from "./common.js";

const GREEN = "#7cbc3e", DEEP = "#4a8426", PALE = "#b4dc68";
const HEIGHT = 0.98, WIDTH = 0.33, DEPTH = 0.27;

// The shell : a point of the unit sphere moved onto the cocoon (t : 0 at its foot, 1 at its point)
function shape(x, y, z) {
	const t = (y + 1) / 2;
	const narrow = t < 0.5 ? 1 - (0.5 - t) * 0.35 : 1 - (t - 0.5) * 1.2;
	const front = z > 0 ? 1.12 : 1;
	const bend = -0.42 * Math.max(0, t - 0.35) ** 2;
	return [x * WIDTH * narrow, t * HEIGHT, z * DEPTH * narrow * front + bend];
}

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const shell = new THREE.Group();
	root.add(shell);

	const geometry = new THREE.SphereGeometry(1, 10, 9);
	const position = geometry.attributes.position;
	for (let i = 0; i < position.count; i++) {
		const [x, y, z] = shape(position.getX(i), position.getY(i), position.getZ(i));
		position.setXYZ(i, x, y, z);
	}
	geometry.computeVertexNormals();
	shell.add(S.part(geometry, GREEN, { facets: true }));
	// The point of the top, a little curl back
	const tip = S.box(0.08, 0.12, 0.08, GREEN, 0.4);
	const [, ty, tz] = shape(0, 1, 0);
	tip.position.set(0, ty - 0.02, tz - 0.03);
	tip.rotation.x = -0.7;
	shell.add(tip);
	// The front at a height : z of the surface of the shell there
	const frontAt = (t) => shape(0, t * 2 - 1, Math.sqrt(Math.max(0, 1 - (t * 2 - 1) ** 2)))[2];
	// The seam of the plates under the eyes, a pale shine
	const seam = S.box(0.3, 0.025, 0.02, DEEP, 0.4, { flat: true });
	seam.position.set(0, 0.28, frontAt(0.28 / HEIGHT) + 0.005);
	seam.userData.noInk = true;
	shell.add(seam);
	const shine = S.box(0.06, 0.14, 0.02, PALE, 0.45, { flat: true });
	shine.position.set(-0.12, 0.66, frontAt(0.66 / HEIGHT) - 0.02);
	shine.rotation.x = -0.4;
	shine.userData.noInk = true;
	shell.add(shine);
	// The eyes : narrow, white, a black pupil, the lid of the shell over them
	const eyeY = 0.48, eyeZ = frontAt(eyeY / HEIGHT) - 0.03;
	for (const side of [-1, 1]) {
		const eye = new THREE.Group();
		eye.add(S.box(0.17, 0.105, 0.02, "#ffffff", 0.45, { flat: true }));
		const pupil = S.box(0.075, 0.1, 0.02, S.PAL.black, 0.45, { flat: true });
		pupil.position.set(-side * 0.02, -0.005, 0.008);
		eye.add(pupil);
		const glint = S.box(0.022, 0.028, 0.02, "#ffffff", 0.45, { flat: true });
		glint.position.set(-side * 0.032, 0.012, 0.016);
		eye.add(glint);
		const lid = S.box(0.21, 0.04, 0.02, DEEP, 0.4, { flat: true });
		lid.position.set(0, 0.058, 0.004);
		eye.add(lid);
		eye.traverse((m) => { m.userData.noInk = true; });
		eye.position.set(side * 0.115, eyeY, eyeZ - Math.abs(0.11) * 0.25);
		eye.rotation.set(-0.15, side * 0.25, side * 0.2);
		shell.add(eye);
	}
	S.ink(root);

	const views = sheet(S, "chrysacier", 42, options, { span: 1.4, y: 0.5 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// The wobble : the cocoon rocks from a side to the other
			const step = stepOf(view);
			shell.rotation.z = step * 0.13;
			shell.rotation.x = step === 0 ? 0 : 0.05;
		},
	};
}
