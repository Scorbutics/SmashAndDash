// The haunted cave (the Etude of the Forges and the Pinceaux, the crossing between their lands : SCRIPTING.md "The Etudes"), in the
// projection of the map (page.html "oblique" ; 48 px a block), as the game draws them (Resources/Etude : chunks::Floor, each a whole cell) :
//   floor     a block of the floor of the cave : slabs of dark stone (walked on)
//   chasm     a block of the chasm of the Forges : the dark far below, drips glinting (a wall)
//   ice       a block of the chasm painted winter : a pillar of ice the drips froze into, its top (walked on)
//   rock      a block of its rock face across the crossing, outside (a wall)
//   mouth     a block of one of its mouths : the dark of the cave in the rock (walked into)
//   curtain   the mouth of the Pinceaux before the autumn : strands of dead leaves hanging over the dark (a wall)
//   awake     a restless colour of the Pinceaux (Sprites/Charsets : a frame of 72 px) : a ghost of a sheet floating, its grin, blooms of
//             watercolour, a haze around it, no ink
//   asleep    the same painted autumn : the leaves stuck to it draw its outline, it sleeps on the ground (still, its eyes shut)
export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const rand = S.random(11);
	const part = (group, mesh, x, y, z) => { mesh.position.set(x, y, z); group.add(mesh); return mesh; };
	const K = { slab: "#46506a", slabDark: "#38405a", grout: "#2e2a32", deep: "#141116", drip: "#9fd0e8", ice: "#cfeaf6", iceDark: "#8ec3dc" };

	// The floor : the rock of the cave, worn smooth, a pebble or two
	const floor = new THREE.Group();
	part(floor, S.box(1.02, 0.06, 1.02, "#4e5466", 0.02, { pattern: "dirt", flat: true }), 0, 0, 0);
	for (let k = 0; k < 3; k++) {
		const pebble = S.blob(0.05 + rand() * 0.04, 0.025, 0.04 + rand() * 0.03, K.slabDark);
		part(floor, pebble, -0.38 + rand() * 0.76, 0.04, -0.38 + rand() * 0.76);
	}
	// The chasm : the dark, a few drips glinting far below
	const bottom = (group) => {
		part(group, S.box(1.02, 0.02, 1.02, K.deep, 0.01, { flat: true }), 0, -0.01, 0);
		for (let k = 0; k < 4; k++) {
			const drip = S.blob(0.025, 0.01, 0.025, K.drip, { flat: true });
			drip.userData.noInk = true;
			part(group, drip, -0.4 + rand() * 0.8, 0.01, -0.4 + rand() * 0.8);
		}
	};
	const chasm = new THREE.Group();
	bottom(chasm);
	// The ice : the top of a pillar the drips froze into, its rim, a frost
	const ice = new THREE.Group();
	bottom(ice);
	part(ice, S.part(new THREE.CylinderGeometry(0.44, 0.4, 0.12, 7), "#a6d8f0", { facets: true, flat: true }), 0, 0.06, 0);
	part(ice, S.part(new THREE.CylinderGeometry(0.3, 0.32, 0.05, 7), "#d6eef9", { facets: true, flat: true }), 0.04, 0.14, -0.03);
	for (let k = 0; k < 3; k++) {
		const crack = S.box(0.22, 0.01, 0.015, K.iceDark, 0.2, { flat: true });
		crack.rotation.y = rand() * Math.PI;
		crack.userData.noInk = true;
		part(ice, crack, -0.15 + rand() * 0.3, 0.17, -0.15 + rand() * 0.3);
	}

	// The rock face : boulders of grey stone, packed, their cracks
	const rockFace = new THREE.Group();
	part(rockFace, S.box(1.02, 0.06, 1.02, "#5a5752", 0.02, { flat: true }), 0, -0.02, 0);
	for (let k = 0; k < 6; k++) {
		const boulder = S.blob(0.24 + rand() * 0.1, 0.16 + rand() * 0.1, 0.2 + rand() * 0.08, k % 2 ? "#8b8780" : "#77736c", { facets: true });
		part(rockFace, boulder, -0.3 + (k % 3) * 0.3 + rand() * 0.08, 0.1, -0.25 + Math.floor(k / 3) * 0.5);
	}
	// A mouth : the dark of the cave, its rim of rock around
	const mouth = new THREE.Group();
	part(mouth, S.box(1.02, 0.02, 1.02, "#0d0b0e", 0.01, { flat: true }), 0, -0.01, 0);
	for (const [x, z] of [[-0.45, -0.45], [0.45, -0.45], [-0.45, 0.42], [0.45, 0.42]]) {
		part(mouth, S.blob(0.12, 0.08, 0.1, "#6e6a64", { facets: true }), x, 0.04, z);
	}
	// The curtain : strands of dead leaves hanging over the dark
	const curtain = new THREE.Group();
	part(curtain, S.box(1.02, 0.02, 1.02, "#0d0b0e", 0.01, { flat: true }), 0, -0.01, 0);
	for (let k = 0; k < 9; k++) {
		const x = -0.44 + k * 0.11;
		for (let j = 0; j < 5; j++) {
			const leaf = S.blob(0.05, 0.02, 0.07, ["#c0612e", "#d9822b", "#b8452a", "#e0a93a"][(k + j) % 4]);
			leaf.rotation.y = rand() * Math.PI;
			part(curtain, leaf, x + (rand() - 0.5) * 0.04, 0.05 + j * 0.01, -0.42 + j * 0.2 + (rand() - 0.5) * 0.06);
		}
	}
	// The restless colour : a ghost of a sheet (a dome flaring into a wavy hem, floating), stubby arms, a big grin ; pale, blooms of
	// watercolour on it, a haze of colour around it (no outline : colour without line)
	const sheet = () => {
		const points = [];
		for (let k = 0; k <= 24; k++) {
			const a = (k / 24) * Math.PI * 0.5;
			points.push(new THREE.Vector2(Math.sin(a) * 0.34, 0.34 + Math.cos(a) * 0.34));
		}
		points.push(new THREE.Vector2(0.37, 0.16), new THREE.Vector2(0.4, 0.0));
		const geometry = new THREE.LatheGeometry(points.reverse(), 40);
		// (The hem : waves around its bottom)
		const position = geometry.attributes.position;
		for (let i = 0; i < position.count; i++) {
			const x = position.getX(i), y = position.getY(i), z = position.getZ(i);
			if (y < 0.12) {
				position.setY(i, y + 0.05 * Math.sin(Math.atan2(z, x) * 7) * (0.12 - y) / 0.12);
			}
		}
		geometry.computeVertexNormals();
		return geometry;
	};
	const ghost = (sleeping) => {
		const g = new THREE.Group();
		const body = new THREE.Group();
		g.add(body);
		body.position.y = sleeping ? 0.1 : 0.22;
		part(body, S.part(sheet(), "#b4b4ff"), 0, 0, 0);
		// Blooms of watercolour on it
		for (const [c, x, y, z, r] of [["#c9a4ff", -0.2, 0.5, 0.18, 0.13], ["#ff9cc6", 0.22, 0.3, 0.16, 0.11], ["#8ee6e0", -0.12, 0.14, 0.3, 0.1], ["#c9a4ff", 0.1, 0.62, -0.1, 0.12]]) {
			const bloom = S.blob(r, r * 0.8, r * 0.5, c);
			bloom.lookAt(x * 4, y, z * 4);
			part(body, bloom, x, y, z);
		}
		// Its arms : stubs raised (awake) or folded down (asleep)
		for (const side of [-1, 1]) {
			const arm = S.blob(0.09, 0.06, 0.07, "#b4b4ff");
			arm.rotation.z = side * (sleeping ? -0.6 : 0.7);
			part(body, arm, side * 0.36, sleeping ? 0.22 : 0.36, 0.05);
		}
		const face = new THREE.Group();
		for (const side of [-1, 1]) {
			if (sleeping) {
				const lid = S.box(0.09, 0.02, 0.02, "#2a2430", 0.4, { flat: true });
				lid.rotation.z = side * 0.3;
				part(face, lid, side * 0.1, 0.46, 0.33);
			} else {
				part(face, S.blob(0.045, 0.08, 0.02, "#2a2430", { flat: true }), side * 0.1, 0.47, 0.33);
				part(face, S.blob(0.014, 0.02, 0.01, "#ffffff", { flat: true }), side * 0.1 - 0.012, 0.5, 0.35);
			}
		}
		if (!sleeping) {
			// The grin : open wide, its tongue
			const mouth = S.blob(0.12, 0.07, 0.02, "#3a1f3a", { flat: true });
			part(face, mouth, 0, 0.32, 0.34);
			part(face, S.blob(0.05, 0.03, 0.015, "#ff6f9a", { flat: true }), 0.02, 0.29, 0.355);
			for (const side of [-1, 1]) part(face, S.box(0.025, 0.03, 0.01, "#ffffff", 0.2, { flat: true }), side * 0.05, 0.36, 0.355);
		} else {
			part(face, S.box(0.06, 0.015, 0.01, "#2a2430", 0.4, { flat: true }), 0, 0.33, 0.34);
		}
		face.traverse((m) => { m.userData.noInk = true; });
		body.add(face);
		if (sleeping) {
			// The leaves of the autumn stuck on it : its outline drawn ; it sits on the ground
			for (const [c, x, y, rz] of [["#d9822b", -0.27, 0.58, 0.6], ["#b8452a", 0.3, 0.42, -0.5], ["#e0a93a", 0.02, 0.7, 0.1], ["#c0612e", -0.3, 0.12, 1.2], ["#d9822b", 0.25, 0.08, -1.0]]) {
				const leaf = S.blob(0.08, 0.035, 0.015, c);
				leaf.rotation.z = rz;
				part(body, leaf, x, y, 0.3);
			}
			S.ink(g);
		} else {
			// The haze of colour around it, and its shadow on the ground (it floats)
			for (let k = 0; k < 7; k++) {
				const a = (k / 7) * Math.PI * 2;
				const puff = S.blob(0.09, 0.07, 0.06, k % 2 ? "#b58cff" : "#9a6cf0");
				part(g, puff, Math.cos(a) * 0.42, 0.25 + Math.sin(a * 2) * 0.12, Math.sin(a) * 0.2);
			}
			const shadow = S.blob(0.3, 0.01, 0.18, "#000000", { flat: true });
			part(g, shadow, 0, 0.01, 0);
			g.traverse((m) => { m.userData.noInk = true; });
		}
		return g;
	};
	const awake = ghost(false);
	const asleep = ghost(true);
	awake.scale.setScalar(1.0);
	asleep.scale.set(1.05, 0.97, 1.05);
	for (const g of [floor, chasm, ice, rockFace, mouth, curtain]) S.ink(g);
	const groups = { floor, chasm, ice, rock: rockFace, mouth, curtain, awake, asleep };
	for (const g of Object.values(groups)) root.add(g);
	const U = 48;
	const cell = (name) => ({ name, size: [U, U], oblique: 0.8, target: [0, 0], key: false, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1), part: name });
	const figure = (name) => ({ name, size: [72, 72], oblique: 0.8, target: [0, -0.45], key: true, ink: 1.2, wash: 0.4, supersample: 4, brush: Number(options.brush ?? 1), part: name });
	return {
		root,
		views: [cell("floor"), cell("chasm"), cell("ice"), cell("rock"), cell("mouth"), cell("curtain"), figure("awake"), figure("asleep")],
		pose(v) {
			for (const [name, g] of Object.entries(groups)) g.visible = v.part === name;
		},
	};
}
