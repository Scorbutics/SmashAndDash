// Tortank (Blastoise), cute, in the manner of Cube World : a big blue turtle, broad and stocky, its two silver cannons
// out of the top of its shell over its shoulders, small pointed ears, a determined brow, the brown shell with its cream
// rim, the yellow plastron, white claws. Its character sheet and a big view
import { sheet, turn } from "./common.js";
import { turtle } from "./squirtle_line.js";

export function build(THREE, S, options = {}) {
	const skin = "#4f6ff0";
	const metal = "#98a2bc";
	const shell = "#9a5428";
	const t = turtle(THREE, S, {
		scale: 1.55, girth: 1.3, hips: 1.25, skin, skinDeep: "#2a3a94", belly: "#f6d27a", bellyLine: "#c39048",
		shell, shellDeep: "#6e3818", rim: "#f6ecc4", claws: true,
		headW: 0.52, headH: 0.44, headD: 0.46, spread: 0.12, eyeSize: 1.05, eyeColor: "#7a2430", brows: true,
	});
	const k = t.k;
	// Thicker arms
	for (const arm of t.arms) arm.scale.set(1.35, 1.2, 1.35);
	// The ears : small pointed blocks on the top corners of the head
	for (const side of [-1, 1]) {
		const ear = S.box(0.09 * k, 0.12 * k, 0.07 * k, skin, 0.35);
		ear.position.set(side * 0.2 * k, 0.24 * k, -0.06 * k);
		ear.rotation.z = -side * 0.4;
		t.head.add(ear);
	}
	// The cannons : out of the top of the shell, along the shoulders, pointing forward
	const cannons = [];
	for (const side of [-1, 1]) {
		const cannon = new THREE.Group();
		const barrel = S.part(new THREE.CylinderGeometry(0.075 * k, 0.085 * k, 0.4 * k, 14), metal);
		barrel.rotation.x = Math.PI / 2;
		cannon.add(barrel);
		const muzzle = S.part(new THREE.CylinderGeometry(0.1 * k, 0.1 * k, 0.07 * k, 14), metal);
		muzzle.rotation.x = Math.PI / 2;
		muzzle.position.z = 0.19 * k;
		cannon.add(muzzle);
		const hole = S.part(new THREE.CylinderGeometry(0.055 * k, 0.055 * k, 0.02, 12), "#3a3a44", { flat: true });
		hole.rotation.x = Math.PI / 2;
		hole.position.z = 0.228 * k;
		hole.userData.noInk = true;
		cannon.add(hole);
		const base = S.box(0.17 * k, 0.12 * k, 0.16 * k, shell, 0.4);
		base.position.set(0, -0.06 * k, -0.12 * k);
		cannon.add(base);
		cannon.position.set(side * 0.25 * k, t.shell.position.y + 0.22 * k, -0.1 * k);
		cannon.rotation.x = -0.12;
		t.body.add(cannon);
		cannons.push(cannon);
	}
	// The tail : short and stubby
	const tail = S.box(0.13 * k, 0.11 * k, 0.14 * k, skin, 0.45);
	tail.position.set(0, 0, -0.04 * k);
	t.tail.add(tail);
	S.ink(t.root);

	const views = sheet(S, "tortank", 36, options, { span: 2.1, y: 0.75 });
	return {
		root: t.root,
		views,
		pose(view) {
			turn(S, t.root, view);
			t.pose(view, { tailSway: 0.2 });
			// A heavy walk : the body sways side to side
			const step = view.column === 1 ? 0 : (view.column === 0 ? 1 : -1);
			t.body.rotation.z = step * 0.04;
		},
	};
}
