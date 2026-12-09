// The sludge of the line of Tadmorv (88 Tadmorv, 89 Grotadmorv) : a mound of purple mud, lumpy, spreading in a puddle,
// its arms of slime
import { turn, step as stepOf } from "./common.js";
import { decal, lit } from "./surface.js";

export const SLUDGE = "#8c64ac";
export const SLUDGE_LIT = "#ac86cc";
export const SLUDGE_DEEP = "#66488a";

// The mound. "profile" : [radius, height] from the bottom to the top ; "lean" : its top bent forward. Returns { root,
// body, mound, on (a flat accent on the front), pose }
export function sludge(THREE, S, { profile, lean = 0.08, seed = 88 }) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const mound = new THREE.Group();
	body.add(mound);
	const top = profile[profile.length - 1][1];
	const radius = (y) => {
		for (let i = 1; i < profile.length; i++) {
			const [r0, y0] = profile[i - 1], [r1, y1] = profile[i];
			if (y <= y1) return r0 + (r1 - r0) * Math.max(0, (y - y0) / (y1 - y0));
		}
		return 0;
	};
	const bend = (y) => lean * (y / top) ** 2;
	// (The lumps : the skirt wavy, soft folds up the mound ; the front smooth for the face)
	const rand = S.random(seed);
	const phase = rand() * 6;
	const wave = (a, y) => 1 + (0.09 * Math.sin(a * 5 + phase) + 0.05 * Math.sin(a * 9)) * Math.max(0, 1 - y / (top * 0.4)) + 0.04 * Math.sin(y * 24 + a * 2) * Math.min(1, Math.abs(Math.sin(a / 2)) * 1.6);
	const curve = new THREE.SplineCurve(profile.map(([r, y]) => new THREE.Vector2(r, y)));
	const geometry = new THREE.LatheGeometry(curve.getPoints(48), 48);
	const p = geometry.attributes.position;
	for (let i = 0; i < p.count; i++) {
		const x = p.getX(i), y = p.getY(i), z = p.getZ(i);
		const k = wave(Math.atan2(x, z), y);
		p.setXYZ(i, x * k, y, z * k + bend(y));
	}
	geometry.computeVertexNormals();
	mound.add(lit(S.part(geometry, SLUDGE), SLUDGE_LIT));
	const surface = (q, l) => {
		const z0 = q.z - bend(q.y);
		const a = Math.atan2(q.x, z0);
		const r = radius(q.y) * wave(a, q.y) + l + 0.006;
		return new THREE.Vector3(Math.sin(a) * r, q.y, Math.cos(a) * r + bend(q.y));
	};
	const on = (points, color, x, y, l = 0.008) => decal(THREE, S, mound, surface, points, color, [x, y, Math.sqrt(Math.max(0.01, radius(y) ** 2 - x * x)) + bend(y)], { lift: l, normal: [0, 0, 1] });
	const blob = (x, y, z, rx, ry, rz, color = SLUDGE, parent = body) => {
		const b = lit(S.blob(rx, ry, rz, color), color === SLUDGE ? SLUDGE_LIT : "#8e6cb0");
		b.position.set(x, y, z);
		parent.add(b);
		return b;
	};
	// An arm : a chain of drops from the side out and down, a hand with three fingers
	const arm = (side, x, y, z, k) => {
		const group = new THREE.Group();
		group.position.set(side * x, y, z);
		blob(side * 0.04 * k, 0, 0, 0.12 * k, 0.095 * k, 0.1 * k, SLUDGE, group);
		blob(side * 0.15 * k, -0.04 * k, 0.04 * k, 0.1 * k, 0.08 * k, 0.09 * k, SLUDGE, group);
		blob(side * 0.24 * k, -0.07 * k, 0.1 * k, 0.12 * k, 0.085 * k, 0.11 * k, SLUDGE, group);
		for (const t of [-1, 0, 1]) blob(side * (0.28 + 0.025 * (1 - Math.abs(t))) * k + t * 0.07 * k, -0.095 * k, 0.2 * k, 0.037 * k, 0.04 * k, 0.065 * k, SLUDGE, group);
		body.add(group);
		return group;
	};
	const arms = [];
	// The walk : it oozes, squashed then stretched, the arms in turn, drops of the puddle moving
	const puddle = [];
	function pose(view) {
		turn(S, root, view);
		const step = stepOf(view);
		mound.scale.set(step === 0 ? 1 : 0.93, step === 0 ? 1 : 1.09, 1);
		mound.rotation.z = step * 0.1;
		arms.forEach((a, i) => {
			const side = i === 0 ? -1 : 1;
			a.rotation.y = side * step * 0.45;
			a.rotation.z = side * Math.max(0, -side * step) * 0.45;
		});
		puddle.forEach(([drop, base], i) => { drop.position.x = base.x * (1 + (step === 0 ? 0 : 0.07)); drop.position.z = base.z + (i % 2 ? step : -step) * 0.05; });
		return step;
	}
	const drop = (x, z, r) => { const d = blob(x, r * 0.45, z, r, r * 0.55, r); puddle.push([d, d.position.clone()]); };
	return { root, body, mound, on, blob, arm, arms, drop, pose };
}
