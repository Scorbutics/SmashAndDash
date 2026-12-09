// What the scenes of the furry and round Pokemon share (35 .. 40, 52, 53, 58, 59, 77, 78, 108, 113, 128, 132 .. 136,
// 143, 151) : flat accents, tapered tubes (tails, manes, flames, tongues), pointed ears, coloured eyes, the walking body
// on four legs. (Not a scene : the pipeline renders the numbered ones.)
import { turn, step as stepOf } from "./common.js";

// A soft block placed (and turned) in a parent
export function block(S, parent, [w, h, d], color, [x, y, z], rotation = [0, 0, 0], round = 0.42, options = {}) {
	const mesh = S.box(w, h, d, color, round, options);
	mesh.position.set(x, y, z);
	mesh.rotation.set(...rotation);
	parent.add(mesh);
	return mesh;
}

// A flat accent (one tone, no ink)
export function flat(S, parent, size, color, at, rotation = [0, 0, 0], round = 0.45) {
	const mesh = block(S, parent, size, color, at, rotation, round, { flat: true });
	mesh.userData.noInk = true;
	return mesh;
}

// An ellipsoid placed in a parent
export function ball(S, parent, [rx, ry, rz], color, [x, y, z], rotation = [0, 0, 0], options = {}) {
	const mesh = S.blob(rx, ry, rz, color, options);
	mesh.position.set(x, y, z);
	mesh.rotation.set(...rotation);
	parent.add(mesh);
	return mesh;
}

// A tube along the points, its radius "radius(t)" (t 0 .. 1 along it), from t = range[0] to range[1] (the colours of a
// tail : one tube each), its ends closed ; "squash" : its width along x
export function taper(THREE, S, parent, points, radius, color, { range = [0, 1], options = {} } = {}) {
	const whole = new THREE.CatmullRomCurve3(points.map((p) => new THREE.Vector3(...p)), false, "centripetal");
	const at = (u) => range[0] + (range[1] - range[0]) * u;
	const curve = new THREE.Curve();
	curve.getPoint = (u, target = new THREE.Vector3()) => target.copy(whole.getPointAt(Math.min(1, at(u))));
	const along = 40, around = 12;
	const geometry = new THREE.TubeGeometry(curve, along, 1, around, false);
	const position = geometry.attributes.position;
	const v = new THREE.Vector3();
	for (let i = 0; i <= along; i++) {
		const center = curve.getPointAt(i / along);
		const r = Math.max(0.004, radius(at(i / along)));
		for (let j = 0; j <= around; j++) {
			const n = i * (around + 1) + j;
			v.fromBufferAttribute(position, n).sub(center).multiplyScalar(r).add(center);
			position.setXYZ(n, v.x, v.y, v.z);
		}
	}
	geometry.computeVertexNormals();
	const mesh = S.part(geometry, color, options);
	parent.add(mesh);
	for (const u of [0, 1]) {
		const r = radius(at(u));
		if (r > 0.012) {
			const cap = S.blob(r, r, r, color, options);
			cap.position.copy(curve.getPointAt(u));
			parent.add(cap);
		}
	}
	return mesh;
}

// A pointed ear (or a horn, a spike) : a cone from "at", its tip along +y turned by "rotation" ; "tip" : the colour of
// its last part (from "cut"), "inner" : the colour inside ; "flatten" : its depth
export function spike(THREE, S, parent, { r, h, color, at, rotation = [0, 0, 0], tip = null, cut = 0.6, inner = null, flatten = 0.6, sides = 10 }) {
	const g = new THREE.Group();
	g.position.set(...at);
	g.rotation.set(...rotation);
	const low = tip ? cut : 1;
	const base = S.part(new THREE.CylinderGeometry(tip ? r * (1 - low) : 0.006, r, h * low, sides), color);
	base.position.y = h * low / 2;
	base.scale.z = flatten;
	g.add(base);
	if (tip) {
		const top = S.part(new THREE.CylinderGeometry(0.006, r * (1 - low) * 1.04, h * (1 - low), sides), tip);
		top.position.y = h * low + h * (1 - low) / 2;
		top.scale.z = flatten;
		g.add(top);
	}
	if (inner) {
		const core = S.part(new THREE.CylinderGeometry(0.004, r * 0.55, h * 0.55, sides), inner, { flat: true });
		core.position.set(0, h * 0.3, r * flatten * 0.62);
		core.scale.z = 0.3;
		core.rotation.x = -Math.atan(r * flatten * 0.7 / h);
		core.userData.noInk = true;
		g.add(core);
	}
	parent.add(g);
	return g;
}

// Big eyes of a colour : the coloured block, the dark pupil, the white glint ; "white" : the white around them
export function irisEyes(THREE, S, head, { y = 0, spread = 0.13, face = 0.25, size = 1, iris = "#3a8fd0", pupil = "#241c20", white = null, tilt = 0 } = {}) {
	for (const side of [-1, 1]) {
		const x = side * spread;
		const g = new THREE.Group();
		g.position.set(x, y, face);
		g.rotation.z = side * tilt;
		head.add(g);
		if (white) flat(S, g, [0.13 * size, 0.16 * size, 0.03], white, [0, 0, -0.006]);
		flat(S, g, [0.095 * size, 0.13 * size, 0.035], iris, [0, 0, 0.002]);
		flat(S, g, [0.05 * size, 0.08 * size, 0.02], pupil, [side * 0.004, -0.008 * size, 0.018]);
		flat(S, g, [0.035 * size, 0.042 * size, 0.02], "#ffffff", [-0.018 * size, 0.03 * size, 0.028]);
	}
}

// The walking body on four legs, its head ahead : "o" : { k, leg : [w, h, d], legColor, paw : colour, pawSize, hips :
// [x, front z, back z], torso : { size, color, y, z, round }, head : { size, color, y, z, round }, center : the whole
// moved along z (so it turns around its middle) }. Returns the parts and pose(view, extra(step)) : the trot, the diagonal
// legs together, a small bounce
export function quadruped(THREE, S, o) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	body.position.z = o.center ?? 0;
	const [lw, lh, ld] = o.leg;
	const [hx, front, back] = o.hips;
	const legs = [];
	for (const [side, z] of [[-1, front], [1, front], [-1, back], [1, back]]) {
		const leg = new THREE.Group();
		block(S, leg, [lw, lh + 0.06, ld], o.legColor, [0, lh / 2 + 0.03, 0]);
		if (o.paw) block(S, leg, [lw * 1.14, o.pawSize ?? 0.07, ld * 1.2], o.paw, [0, (o.pawSize ?? 0.07) / 2, 0.015]);
		leg.userData.base = [side * hx, 0, z];
		leg.userData.front = z === front;
		leg.position.set(...leg.userData.base);
		body.add(leg);
		legs.push(leg);
	}
	const t = o.torso;
	const torso = new THREE.Group();
	torso.position.set(0, t.y, t.z ?? 0);
	body.add(torso);
	block(S, torso, t.size, t.color, [0, 0, 0], [0, 0, 0], t.round ?? 0.44);
	const h = o.head;
	const head = new THREE.Group();
	head.position.set(0, h.y, h.z);
	body.add(head);
	block(S, head, h.size, h.color, [0, 0, 0], [0, 0, 0], h.round ?? 0.4);

	function pose(view, extra) {
		turn(S, root, view);
		const step = stepOf(view);
		const stride = o.stride ?? 0.07;
		for (let i = 0; i < 4; i++) {
			const [x, y, z] = legs[i].userData.base;
			const phase = i === 0 || i === 3 ? 1 : -1;
			legs[i].position.set(x, y + (step * phase > 0 ? stride * 0.6 : 0), z + step * phase * stride);
		}
		body.position.y = step === 0 ? 0 : 0.025;
		head.rotation.z = -step * 0.05;
		extra?.(step);
	}
	return { root, body, torso, head, legs, pose };
}

// The walk of a biped : the feet in turn (groups with userData.base), the arms swinging, a bounce
export function waddle(S, { root, body, feet, arms = [], head = null }, view, { stride = 0.07, lift = 0.04, swing = 0.4, bounce = 0.035, roll = 0.06 } = {}) {
	turn(S, root, view);
	const step = stepOf(view);
	feet.forEach((foot, i) => {
		const s = (i === 0 ? 1 : -1) * step;
		const [x, y, z] = foot.userData.base;
		foot.position.set(x, y + Math.max(0, s) * lift, z + s * stride);
	});
	arms.forEach((arm, i) => {
		arm.userData.rest ??= arm.rotation.x;
		arm.rotation.x = arm.userData.rest - (i === 0 ? -1 : 1) * step * swing;
	});
	body.position.y = step === 0 ? 0 : bounce;
	body.rotation.z = step * roll;
	if (head) head.rotation.z = -step * 0.05;
	return step;
}

// The points of a curl in the plane (z, y) : from "from", turning "turns" times, its radius shrinking from "r" ;
// "dir" : the way it turns
export function curl([x, y, z], r, turns = 1.4, start = 0, dir = 1, count = 18) {
	const points = [];
	const cz = z - Math.cos(start) * r, cy = y - Math.sin(start) * r;
	for (let i = 0; i <= count; i++) {
		const t = i / count;
		const a = start + dir * t * turns * Math.PI * 2;
		const k = r * (1 - 0.72 * t);
		points.push([x, cy + Math.sin(a) * k, cz + Math.cos(a) * k]);
	}
	return points;
}

// Round eyes laid on an ellipsoid (radii "r" around the center of "parent") : "x", "y" where, "size" [w, h] ; the white,
// the iris, the pupil, the glint, each a thin disc turned along the surface
export function discEyes(THREE, S, parent, r, { x, y, size, white = "#fbf8ef", iris = "#2fa6c8", pupil = "#14587a" }) {
	const [w, h] = size;
	for (const side of [-1, 1]) {
		const px = side * x;
		const pz = r[2] * Math.sqrt(Math.max(0, 1 - (px / r[0]) ** 2 - (y / r[1]) ** 2));
		const normal = new THREE.Vector3(px / r[0] ** 2, y / r[1] ** 2, pz / r[2] ** 2).normalize();
		const g = new THREE.Group();
		g.position.set(px, y, pz);
		g.quaternion.setFromUnitVectors(new THREE.Vector3(0, 0, 1), normal);
		parent.add(g);
		const disc = (rx, ry, color, at, ink = false) => {
			const mesh = ball(S, g, [rx, ry, 0.022], color, at, [0, 0, 0], { flat: true });
			mesh.userData.noInk = !ink;
		};
		disc(w / 2, h / 2, white, [0, 0, -0.004], true);
		disc(w * 0.39, h * 0.4, iris, [-side * 0.004, -h * 0.02, 0.008]);
		disc(w * 0.2, h * 0.23, pupil, [-side * 0.006, -h * 0.05, 0.019]);
		disc(w * 0.13, h * 0.12, "#ffffff", [-w * 0.15, h * 0.17, 0.034]);
	}
}
