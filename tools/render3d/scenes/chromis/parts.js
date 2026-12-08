// What the chromis of the base share (tools/render3d/scenes/chromis/<id>.js : the character sheet of the species <id>,
// Sprites/Charsets/<id>.png, made by tools/assets/charsets3d.sh ; the conventions of monsters/common.js : Cube World
// proportions, the front to +z, the feet at y = 0). A chromis is a creature of paint : drawn in ink, it takes its colours as
// it grows ; its signs are brush strokes (a tail, a crest : a stroke that swells then tapers, sumi black at its tip).
export { sheet, turn, step } from "../monsters/common.js";

// A brush stroke through the points ([x, y, z]), "width" wide and "thick" deep at its start, tapering to "taper" of it at its
// end ; its colour from "color" to "tip" (the ink at the end of the stroke)
export function stroke(THREE, S, group, { points, width, thick = width * 0.5, color, tip = color, taper = 0.25 }) {
	const from = new THREE.Color(color), to = new THREE.Color(tip);
	const parts = [];
	for (let i = 0; i + 1 < points.length; i++) {
		const a = new THREE.Vector3(...points[i]), b = new THREE.Vector3(...points[i + 1]);
		const u = i / Math.max(1, points.length - 2);
		// (It swells a little after the brush touches, then thins)
		const k = (1 - u * (1 - taper)) * (i === 0 ? 0.85 : 1);
		const piece = S.box(width * k, thick * k, a.distanceTo(b) + thick * 0.6, "#" + from.clone().lerp(to, u).getHexString(), 0.45);
		piece.position.copy(a.clone().add(b).multiplyScalar(0.5));
		piece.quaternion.setFromUnitVectors(new THREE.Vector3(0, 0, 1), b.clone().sub(a).normalize());
		group.add(piece);
		parts.push(piece);
	}
	return parts;
}

// Points on a curve : from "start", "length" long, bending by "bend" (radians each step) in the plane of "up", "steps" of them
export function curve(start, direction, bend, length, steps = 5) {
	const points = [start.slice()];
	let [x, y, z] = start, [dx, dy, dz] = direction;
	const norm = Math.hypot(dx, dy, dz);
	dx /= norm; dy /= norm; dz /= norm;
	for (let i = 0; i < steps; i++) {
		// (Bends towards up : rotate the direction in its vertical plane)
		const horizontal = Math.hypot(dx, dz) || 1e-6;
		let pitch = Math.atan2(dy, horizontal) + bend;
		const yaw = Math.atan2(dx, dz);
		dx = Math.cos(pitch) * Math.sin(yaw); dy = Math.sin(pitch); dz = Math.cos(pitch) * Math.cos(yaw);
		x += dx * length / steps; y += dy * length / steps; z += dz * length / steps;
		points.push([x, y, z]);
	}
	return points;
}

// A spark : a zigzag of three strokes from the origin along "direction" (in the group), "size" long, yellow then ink at its tip
export function spark(THREE, S, group, { at = [0, 0, 0], direction = [0, 1, 0], size = 0.2, width = 0.05, color = "#ffd23c", tip = "#3a3020" }) {
	const d = new THREE.Vector3(...direction).normalize();
	// (A side across it, for the zag)
	const side = new THREE.Vector3(0, 0, 1).cross(d).lengthSq() > 0.01 ? new THREE.Vector3(0, 0, 1).cross(d).normalize() : new THREE.Vector3(1, 0, 0);
	const o = new THREE.Vector3(...at);
	const p1 = o.clone().addScaledVector(d, size * 0.4).addScaledVector(side, size * 0.22);
	const p2 = o.clone().addScaledVector(d, size * 0.62).addScaledVector(side, -size * 0.14);
	const p3 = o.clone().addScaledVector(d, size);
	return stroke(THREE, S, group, { points: [o, p1, p2, p3].map((v) => [v.x, v.y, v.z]), width, thick: width * 0.7, color, tip, taper: 0.4 });
}
