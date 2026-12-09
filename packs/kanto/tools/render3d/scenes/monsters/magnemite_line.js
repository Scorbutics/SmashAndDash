// Magnéti and Magnéton (scenes/monsters/81.js, 82.js) : a steel ball with one big eye, a screw on its top, two under it,
// a horseshoe magnet on each side (its poles red and blue). Magnéton : three of them joined. Their walk : they float,
// bobbing and tilting, the magnets turning
import { kit, scene } from "./kit.js";

const STEEL = "#84a8d8", METAL = "#b0bcd4", METAL_DEEP = "#626a84", RED = "#ec4038", BLUE = "#3c80ec";

function screw(k, parent, at, size, up) {
	const g = k.group(parent, at);
	k.block(g, [size * 0.5, size * 0.7, size * 0.5], METAL_DEEP, [0, up * size * 0.2, 0]);
	k.block(g, [size, size * 0.55, size], METAL, [0, up * size * 0.7, 0], [0, 0, 0], 0.4);
	k.mark(g, [size * 0.75, 0.025, size * 0.22], "#4c505c", [0, up * size * 0.99, 0], [0, 0.6, 0]);
	return g;
}

// A magnet : its bend against the ball, two arms outwards, their poles at the ends
function magnet(k, parent, side, r) {
	const g = k.group(parent, [side * (r * 0.95), -r * 0.12, 0.02]);
	k.limb(g, [side * 0.01, -r * 0.52, 0], [side * 0.01, r * 0.52, 0], r * 0.33, METAL);
	for (const [y, pole] of [[r * 0.52, side > 0 ? RED : BLUE], [-r * 0.52, side > 0 ? BLUE : RED]]) {
		k.block(g, [r * 0.56, r * 0.33, r * 0.36], METAL, [side * r * 0.24, y, 0], [0, 0, 0], 0.25);
		k.block(g, [r * 0.38, r * 0.37, r * 0.4], pole, [side * r * 0.64, y, 0], [0, 0, 0], 0.25);
	}
	return g;
}

function unit(k, parent, at, r, { top = true, under = true } = {}) {
	const g = k.group(parent, at);
	k.ball(g, [r, r, r], STEEL, [0, 0, 0]);
	// The eye : a white disc, its rim, the pupil
	k.ball(g, [r * 0.66, r * 0.66, r * 0.28], METAL_DEEP, [0, -r * 0.04, r * 0.8], { flat: true }).userData.noInk = true;
	k.ball(g, [r * 0.58, r * 0.58, r * 0.28], "#ffffff", [0, -r * 0.04, r * 0.86], { flat: true }).userData.noInk = true;
	k.ball(g, [r * 0.2, r * 0.22, r * 0.12], S_BLACK, [0, -r * 0.04, r * 1.11], { flat: true }).userData.noInk = true;
	k.mark(g, [r * 0.09, r * 0.09, 0.02], "#ffffff", [-r * 0.07, r * 0.05, r * 1.24]);
	if (top) screw(k, g, [0, r * 0.9, 0], r * 0.5, 1);
	if (under) for (const side of [-1, 1]) screw(k, g, [side * r * 0.5, -r * 0.82, 0.05], r * 0.34, -1).rotation.z = side * 0.35;
	const magnets = [-1, 1].map((side) => magnet(k, g, side, r));
	return { g, magnets, y: at[1], x: at[0] };
}
const S_BLACK = "#24222a";

export function magnemite(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const one = unit(k, root, [0, 0.42, 0], 0.27);
	return scene(S, root, "magnemite", 41, options, (step) => {
		one.g.position.y = one.y + (step === 0 ? 0 : 0.05);
		one.g.rotation.z = step * 0.14;
		one.magnets.forEach((m, i) => { m.rotation.x = (i === 0 ? 1 : -1) * step * 0.55; });
	}, { y: 0.45, span: 1.4 });
}

export function magneton(THREE, S, options) {
	const k = kit(THREE, S);
	const root = new THREE.Group();
	const all = k.group(root);
	const units = [
		unit(k, all, [0, 0.82, -0.02], 0.235, { under: false }),
		unit(k, all, [-0.32, 0.37, 0.04], 0.235, { top: false }),
		unit(k, all, [0.32, 0.37, 0.04], 0.235, { top: false }),
	];
	// Their joints
	for (const side of [-1, 1]) k.limb(all, [side * 0.07, 0.68, -0.03], [side * 0.26, 0.48, 0.0], 0.1, METAL_DEEP);
	k.limb(all, [-0.14, 0.36, 0], [0.14, 0.36, 0], 0.1, METAL_DEEP);
	return scene(S, root, "magneton", 40, options, (step) => {
		all.position.y = step === 0 ? 0 : 0.035;
		units.forEach((u, i) => {
			const s = (i === 0 ? 1 : i === 1 ? -1 : 0.4) * step;
			u.g.position.y = u.y + s * 0.025;
			u.g.rotation.z = s * 0.1;
			u.magnets.forEach((m, j) => { m.rotation.x = (j === 0 ? 1 : -1) * step * 0.55; });
		});
	}, { y: 0.6, span: 1.8 });
}
