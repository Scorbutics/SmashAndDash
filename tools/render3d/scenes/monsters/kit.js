// The small tools of the scenes of the humanoid and the machine Pokemon (mankey_line.js, abra_line.js...) : blocks put
// at a place, limbs from a point to another, spikes, fierce eyes, and the sheet with its pose
import { sheet, turn, step as stepOf } from "./common.js";

export function kit(THREE, S) {
	const place = (parent, mesh, [x, y, z], rotation = [0, 0, 0]) => {
		mesh.position.set(x, y, z);
		mesh.rotation.set(...rotation);
		parent.add(mesh);
		return mesh;
	};
	// A soft block (inked)
	const block = (parent, [w, h, d], color, at, rotation, round = 0.4, options = {}) => place(parent, S.box(w, h, d, color, round, options), at, rotation);
	// A flat accent (no ink)
	const mark = (parent, [w, h, d], color, at, rotation, round = 0.4) => {
		const mesh = block(parent, [w, h, d], color, at, rotation, round, { flat: true });
		mesh.userData.noInk = true;
		return mesh;
	};
	const ball = (parent, [rx, ry, rz], color, at, options = {}) => {
		const mesh = S.blob(rx, ry, rz, color, options);
		mesh.position.set(...at);
		parent.add(mesh);
		return mesh;
	};
	// A block from a point to another ("d" : its depth, else square)
	const limb = (parent, a, b, w, color, d = w, round = 0.45) => {
		const from = new THREE.Vector3(...a);
		const along = new THREE.Vector3(...b).sub(from);
		const mesh = S.box(w, along.length() + Math.min(w, d) * 0.6, d, color, round);
		mesh.position.copy(from).addScaledVector(along, 0.5);
		mesh.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), along.normalize());
		parent.add(mesh);
		return mesh;
	};
	// A faceted spike from a point to its tip ("flatten" : its depth relative to its width)
	const spike = (parent, a, b, r, color, flatten = 1, sides = 4) => {
		const from = new THREE.Vector3(...a);
		const along = new THREE.Vector3(...b).sub(from);
		const geometry = new THREE.ConeGeometry(r, along.length(), sides);
		if (sides === 4) geometry.rotateY(Math.PI / 4);
		geometry.scale(1, 1, flatten);
		const mesh = S.part(geometry, color, { facets: true, steps: 3 });
		mesh.position.copy(from).addScaledVector(along, 0.5);
		mesh.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), along.normalize());
		parent.add(mesh);
		return mesh;
	};
	// A group at a point (a part that moves)
	const group = (parent, at = [0, 0, 0]) => {
		const g = new THREE.Group();
		g.position.set(...at);
		parent.add(g);
		return g;
	};
	// Fierce eyes : white, a pupil towards the middle, a slanted brow
	const fierce = (parent, { y = 0, spread = 0.14, face = 0.3, w = 0.12, h = 0.1, pupil = S.PAL.black, brow = S.PAL.black, slant = 0.4 } = {}) => {
		for (const side of [-1, 1]) {
			mark(parent, [w, h, 0.03], S.PAL.white, [side * spread, y, face], [0, 0, side * slant * 0.5]);
			mark(parent, [w * 0.46, h * 0.68, 0.02], pupil, [side * (spread - w * 0.17), y - h * 0.06, face + 0.016]);
			if (brow) mark(parent, [w * 1.35, h * 0.36, 0.02], brow, [side * spread, y + h * 0.56, face + 0.024], [0, 0, side * slant]);
		}
	};
	return { place, block, mark, ball, limb, spike, group, fierce };
}

// The scene : its outlines, the views of its sheet, its pose (the direction of the row, then "move" with the step)
export function scene(S, root, name, unit, options, move, big = {}) {
	S.ink(root);
	return {
		root,
		views: sheet(S, name, unit, options, big),
		pose(view) {
			turn(S, root, view);
			move(stepOf(view), view);
		},
	};
}
