// Briseglace (Eau / Givre) : a small icebreaker, alive, its hull red below and black above, its bow a wedge that cuts the ice,
// a white cabin, a funnel smoking ; floes of ice round it. Its face on its bow. It never evolves. It ploughs on
import { sheet, turn, step as stepOf } from "./parts.js";

export function build(THREE, S, options = {}) {
	const C = { red: "#c43a32", black: "#2a2a30", cabin: "#f2f0ea", funnel: "#e0a838", band: "#2a2a30", smoke: "#d8d4cc", ice: "#e8f4fa", window: "#5a7a9a" };
	const root = new THREE.Group();
	const ship = new THREE.Group();
	root.add(ship);
	// The hull : a box, its bow a wedge
	const lower = S.box(0.34, 0.12, 0.6, C.red, 0.3);
	lower.position.set(0, 0.08, -0.04);
	ship.add(lower);
	const upper = S.box(0.36, 0.1, 0.62, C.black, 0.3);
	upper.position.set(0, 0.19, -0.04);
	ship.add(upper);
	const bow = new THREE.Shape();
	bow.moveTo(-0.18, 0); bow.lineTo(0.18, 0); bow.lineTo(0, 0.22); bow.lineTo(-0.18, 0);
	const wedge = S.part(new THREE.ExtrudeGeometry(bow, { depth: 0.22, bevelEnabled: false }), C.black);
	wedge.rotation.x = -Math.PI / 2;
	wedge.position.set(0, 0.02, 0.27);
	ship.add(wedge);
	const redBow = S.part(new THREE.ExtrudeGeometry(bow, { depth: 0.12, bevelEnabled: false }), C.red);
	redBow.rotation.x = -Math.PI / 2;
	redBow.position.set(0, 0.02, 0.27);
	redBow.scale.set(0.96, 0.96, 1);
	ship.add(redBow);
	// The cabin, its windows, the funnel
	const cabin = S.box(0.26, 0.16, 0.2, C.cabin, 0.3);
	cabin.position.set(0, 0.32, -0.02);
	ship.add(cabin);
	for (const x of [-0.07, 0, 0.07]) {
		const w = S.box(0.04, 0.04, 0.01, C.window, 0.3, { flat: true });
		w.position.set(x, 0.35, 0.081);
		w.userData.noInk = true;
		ship.add(w);
	}
	const funnel = S.part(new THREE.CylinderGeometry(0.06, 0.065, 0.16, 16), C.funnel);
	funnel.position.set(0, 0.46, -0.16);
	ship.add(funnel);
	const band = S.part(new THREE.CylinderGeometry(0.062, 0.062, 0.03, 16), C.band);
	band.position.set(0, 0.52, -0.16);
	ship.add(band);
	for (const [y, z, r] of [[0.6, -0.2, 0.05], [0.66, -0.27, 0.04]]) {
		const puff = S.blob(r, r * 0.85, r, C.smoke);
		puff.position.set(0, y, z);
		ship.add(puff);
	}
	// Its face on the bow
	S.eyes(THREE, ship, { y: 0.19, spread: 0.07, face: 0.27 + 0.006, size: 0.85, blush: "#f0a0a0" });
	// Floes round it
	const rand = S.random(63);
	for (let i = 0; i < 6; i++) {
		const a = i * Math.PI / 3 + 0.3;
		const floe = S.box(0.08 + rand() * 0.05, 0.03, 0.07 + rand() * 0.05, C.ice, 0.3);
		floe.position.set(Math.sin(a) * 0.34, 0.015, Math.cos(a) * 0.4);
		floe.rotation.y = rand() * 3;
		root.add(floe);
	}
	S.ink(root);
	return {
		root,
		views: sheet(S, "briseglace", 40, options, { span: 1.6, y: 0.35 }),
		pose(view) {
			turn(S, root, view);
			const step = stepOf(view);
			ship.rotation.x = step * 0.04;
			ship.rotation.z = step * 0.05;
			ship.position.y = Math.abs(step) * 0.015;
		},
	};
}
