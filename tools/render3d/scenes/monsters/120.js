// Stari (Staryu), cute, in the manner of Cube World : a puffy five-pointed star standing on two of its points, golden
// brown, its gold ring and the red gem in its middle (its face : the gem shines, a glint), the gem on its back too. The
// walk : it spins a little on itself and bobs. Its character sheet for the map (8 directions) and a big view
import { sheet, turn, step as stepOf } from "./common.js";

const BODY = "#d9a050";
const BODY_PALE = "#f0c57a";
const RING = "#f6d24a";
const GEM = "#e8323c";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const outer = 0.49;
	// The star stands on its two lower points : its centre above them
	const centre = Math.cos(Math.PI / 5) * outer + 0.05;
	const star = new THREE.Group();
	star.position.y = centre;
	body.add(star);
	// The five arms : stepped soft blocks, thick at the middle, tapering to a paler tip (Cube World : no smooth cone)
	const core = S.box(0.36, 0.36, 0.24, BODY, 0.4);
	core.rotation.z = Math.PI / 4;
	star.add(core);
	for (let i = 0; i < 5; i++) {
		const angle = Math.PI / 2 + i * 2 * Math.PI / 5;
		const arm = new THREE.Group();
		arm.rotation.z = angle - Math.PI / 2;
		star.add(arm);
		for (const [y, w, h, d, color] of [[0.17, 0.24, 0.2, 0.2, BODY], [0.29, 0.17, 0.15, 0.15, BODY], [0.38, 0.11, 0.1, 0.11, BODY_PALE]]) {
			const piece = S.box(w, h, d, color, 0.4);
			piece.position.y = y * outer / 0.42;
			arm.add(piece);
		}
	}
	// The core : the gold ring and the red gem, on both faces
	for (const face of [1, -1]) {
		const ring = S.part(new THREE.CylinderGeometry(0.15, 0.16, 0.1, 24), RING);
		ring.rotation.x = Math.PI / 2;
		ring.position.z = face * 0.115;
		star.add(ring);
		const gem = S.blob(0.1, 0.1, 0.07, GEM);
		gem.position.z = face * 0.165;
		star.add(gem);
		const glint = S.box(0.04, 0.05, 0.02, "#ffffff", 0.45, { flat: true });
		glint.position.set(-0.035, 0.04, face * 0.23);
		glint.userData.noInk = true;
		star.add(glint);
		// The little studs around the ring
		for (let i = 0; i < 5; i++) {
			const angle = Math.PI / 2 + Math.PI / 5 + i * 2 * Math.PI / 5;
			const stud = S.box(0.05, 0.05, 0.03, RING, 0.45, { flat: true });
			stud.position.set(Math.cos(angle) * 0.19, Math.sin(angle) * 0.19, face * 0.125);
			stud.userData.noInk = true;
			star.add(stud);
		}
	}
	S.ink(root);

	const views = sheet(S, "stari", 40, options, { span: 1.3, y: 0.42 });
	return {
		root,
		views,
		pose(view) {
			turn(S, root, view);
			// The walk : the star spins a little on its middle and squashes as it bobs
			const step = stepOf(view);
			star.rotation.z = step * 0.2;
			star.scale.set(1 + Math.abs(step) * 0.04, 1 - Math.abs(step) * 0.05, 1);
			// Seen from the side the thin star turns its face a little to the camera
			star.rotation.y = 0;
		},
	};
}
