// Noadkoko : a walking palm tree, a stout brown trunk on two big feet, three yellow heads under a crown of long palm
// leaves
import { sheet, turn, step as stepOf } from "./common.js";
import { ellipsoid, revolution, decal, oval, leaf, spike } from "./surface.js";

const BARK = "#b4783c";
const BARK_DEEP = "#8a5528";
const HEAD = "#f6cc36";
const INK = "#3a2010";

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);
	const feet = [];
	for (const side of [-1, 1]) {
		const foot = new THREE.Group();
		const block = S.box(0.24, 0.19, 0.3, BARK, 0.45);
		block.position.y = 0.095;
		foot.add(block);
		for (const t of [-1, 0, 1]) foot.add(spike(THREE, S, [t * 0.075, 0.055, 0.13], [t * 0.085, 0.035, 0.22], 0.035, "#f8f0dc"));
		foot.position.set(side * 0.19, 0, 0.03);
		root.add(foot);
		feet.push(foot);
	}
	const profile = [[0, 0.1], [0.2, 0.11], [0.29, 0.2], [0.28, 0.34], [0.22, 0.55], [0.2, 0.72], [0.14, 0.8], [0, 0.82]];
	const radius = (y) => {
		for (let i = 1; i < profile.length; i++) {
			const [r0, y0] = profile[i - 1], [r1, y1] = profile[i];
			if (y <= y1) return r0 + (r1 - r0) * Math.max(0, (y - y0) / (y1 - y0));
		}
		return 0;
	};
	body.add(S.part(new THREE.CylinderGeometry(0.09, 0.1, 0.45, 12).translate(0, 0.94, -0.03), BARK));
	body.add(S.part(new THREE.LatheGeometry(profile.map(([r, y]) => new THREE.Vector2(r, y)), 24), BARK));
	// The bark : scales around the trunk
	const surface = revolution(THREE, radius);
	for (const [row, y] of [0.2, 0.33, 0.46].entries()) {
		for (let i = 0; i < 8; i++) {
			const a = (i + row * 0.5) / 8 * Math.PI * 2;
			decal(THREE, S, body, surface, [[-0.075, 0.025], [0, -0.05], [0.075, 0.025], [0.07, 0.048], [0, -0.022], [-0.07, 0.048]], BARK_DEEP, [Math.sin(a) * radius(y), y, Math.cos(a) * radius(y)]);
		}
	}
	// The three heads
	const heads = [];
	for (const [x, y, z, yaw, r, face] of [[0, 0.79, 0.25, 0, 0.25, "grin"], [-0.34, 0.93, 0.04, -55, 0.22, "open"], [0.34, 0.96, 0.02, 55, 0.22, "frown"], [0, 0.95, -0.21, 180, 0.19, "shut"]]) {
		const head = new THREE.Group();
		head.position.set(x, y, z);
		head.rotation.y = yaw * Math.PI / 180;
		const radii = [r * 1.05, r, r];
		head.add(S.blob(...radii, HEAD));
		const s = ellipsoid(THREE, ...radii);
		const k = r / 0.2 * 1.12;
		const on = (points, color, u, v, l = 0.007, roll = 0) => decal(THREE, S, head, s, points, color, [u, v, r * Math.sqrt(Math.max(0.05, 1 - (u / radii[0]) ** 2 - (v / r) ** 2))], { lift: l, roll });
		for (const side of [-1, 1]) {
			const u = side * 0.078 * k;
			if (face === "shut") {
				on([[-0.042, 0], [0, 0.03], [0.042, 0], [0.034, -0.015], [0, 0.008], [-0.034, -0.015]], INK, u, 0.01);
			} else {
				on(oval(0.035 * k, 0.047 * k), INK, u, 0.012);
				on(oval(0.013 * k, 0.016 * k, -0.008, 0.019), "#ffffff", u, 0.012, 0.013);
				if (face === "frown") on([[-0.05, -0.008], [0.05, -0.008], [0.05, 0.015], [-0.05, 0.015]], INK, u, 0.08 * k, 0.012, side * 0.4);
			}
		}
		if (face === "grin") on([[-0.07, 0.015], [0.07, 0.015], [0.045, -0.035], [0, -0.048], [-0.045, -0.035]], "#a82c34", 0, -0.085 * k);
		else if (face === "open") on(oval(0.03, 0.035), "#a82c34", 0, -0.095 * k);
		else on([[-0.04, 0], [0.04, 0], [0.032, 0.016], [-0.032, 0.016]], INK, 0, -0.095 * k);
		body.add(head);
		heads.push({ head, y });
	}
	// The crown : long leaves out of the top, up then falling
	const crown = new THREE.Group();
	crown.position.set(0, 1.18, -0.05);
	body.add(crown);
	const knot = S.blob(0.17, 0.13, 0.17, "#3c8c20");
	crown.add(knot);
	const fronds = [];
	for (const [yaw, lean, length, color] of [[32, 0.9, 0.66, "#4cb028"], [-32, 0.9, 0.66, "#60c030"], [90, 0.95, 0.72, "#3e9c24"], [-90, 0.95, 0.72, "#3e9c24"], [145, 0.85, 0.7, "#56b82c"], [-145, 0.85, 0.7, "#56b82c"], [180, 0.5, 0.6, "#4cb028"], [0, 0.12, 0.5, "#3e9c24"]]) {
		const holder = new THREE.Group();
		holder.rotation.y = yaw * Math.PI / 180;
		const l = leaf(THREE, S, { length, width: 0.27, color, rib: "#b0e050", curl: 0.75, depth: 0.025, widest: 0.45 });
		l.rotation.x = lean;
		holder.add(l);
		crown.add(holder);
		fronds.push([l, lean]);
	}
	S.ink(root);

	return {
		root,
		views: sheet(S, "noadkoko", 35, options, { span: 2.3, y: 0.75 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			feet[0].position.set(-0.19, Math.max(0, step) * 0.09, 0.03 + step * 0.13);
			feet[1].position.set(0.19, Math.max(0, -step) * 0.09, 0.03 - step * 0.13);
			body.position.y = step === 0 ? 0 : 0.05;
			body.rotation.z = step * 0.07;
			heads.forEach(({ head, y }, i) => { head.position.y = y + (step === 0 ? 0 : (i % 2 ? 0.035 : -0.01) * 1); head.rotation.z = step * (i % 2 ? 0.12 : -0.1); });
			fronds.forEach(([l, lean]) => { l.rotation.x = lean + Math.abs(step) * 0.14; });
		},
	};
}
