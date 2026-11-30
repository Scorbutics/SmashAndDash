// The people of the game (Sprites/Charsets/pnj1 to pnj7.png, tools/assets/charsets3d.sh pnj1 ...), in the manner of the
// hero (hero.js : the same proportions, soft blocks, a big head, floating hands, stubby feet) : each its hair, its clothes
// and its colours. Their character sheet for the map (8 directions, the walk) and a big view. Option "who" : 1 to 7
const PEOPLE = {
	// A boy : tousled brown hair, a green jacket
	1: { skin: "skin", hair: "#8a6228", style: "tousled", top: "#6cae2c", front: "#34601c", legs: "#2e4468", shoes: "#4a3426" },
	// A man : swept grey hair, a long grey coat, a purple tie
	2: { skin: "skin", hair: "#4c4a50", style: "swept", top: "#c9c6bc", front: "#7a3c72", legs: "#4a4a54", shoes: "#2c2a2e", coat: "#c9c6bc", tall: 1.05 },
	// A girl : blonde hair tied in a bun, a pink top, a blue skirt
	3: { skin: "skin", hair: "#eab440", style: "bun", top: "#e65c84", front: null, legs: "skin", shoes: "#c83c48", skirt: "#3c68b4" },
	// A boy : thick dark hair, a purple tunic
	4: { skin: "skin", hair: "#6a4220", style: "mop", top: "#7c52b4", front: "#a888d8", legs: "#d8c8a4", shoes: "#6a4a2c" },
	// A young man : fair hair parted, a teal waistcoat over a white shirt
	5: { skin: "skin", hair: "#c49440", style: "parted", top: "#1f7884", front: "#f2ecdc", legs: "#33493a", shoes: "#2c2a2e", sleeves: "#f2ecdc" },
	// A girl : a dark green bob, a red shirt, pale shorts
	6: { skin: "skin", hair: "#4a5426", style: "bob", top: "#dc5448", front: null, legs: "#8cbccc", shoes: "#d8d0bc" },
	// A scientist : long dark hair, glasses, a white coat, a red tie
	7: { skin: "skin", hair: "#34345a", style: "long", top: "#f4f2ea", front: "#c0343c", legs: "#4a4658", shoes: "#8a2c30", coat: "#f4f2ea", glasses: true },
};

export function build(THREE, S, options = {}) {
	const P = S.PAL;
	const o = PEOPLE[Number(options.who ?? 1)];
	const skin = P.skin, legColor = o.legs === "skin" ? skin : o.legs;
	const root = new THREE.Group();
	const body = new THREE.Group();
	root.add(body);

	// A block at a place of a group ; "flat" : a detail on a surface, no outline
	const add = (group, w, h, d, color, [x, y, z], { round = 0.4, flat = false, rz = 0, rx = 0 } = {}) => {
		const mesh = S.box(w, h, d, color, round, flat ? { flat: true } : {});
		mesh.position.set(x, y, z);
		mesh.rotation.set(rx, 0, rz);
		if (flat) mesh.userData.noInk = true;
		group.add(mesh);
		return mesh;
	};

	const feet = [-1, 1].map((side) => add(body, 0.15, 0.12, 0.21, o.shoes, [side * 0.11, 0.06, 0.02]));
	add(body, 0.28, 0.14, 0.21, legColor, [0, 0.18, 0]);
	add(body, 0.34, 0.3, 0.27, o.top, [0, 0.37, 0], { round: 0.35 });
	if (o.skirt) add(body, 0.44, 0.15, 0.35, o.skirt, [0, 0.23, 0], { round: 0.35 });
	// A long coat : down to the knees, open on the legs in front
	if (o.coat) {
		add(body, 0.4, 0.2, 0.3, o.coat, [0, 0.23, -0.01], { round: 0.25 });
		add(body, 0.07, 0.17, 0.02, o.legs, [0, 0.21, 0.145], { flat: true });
	}
	if (o.front) add(body, 0.08, 0.2, 0.02, o.front, [0, 0.39, 0.14], { flat: true });
	// The hands floating at its sides, the cuffs of the sleeves over them
	const hands = [-1, 1].map((side) => {
		const hand = new THREE.Group();
		add(hand, 0.14, 0.14, 0.14, skin, [0, 0, 0], { round: 0.5 });
		add(hand, 0.15, 0.08, 0.15, o.sleeves ?? o.top, [0, 0.09, 0]);
		hand.position.set(side * 0.26, 0.32, 0.02);
		body.add(hand);
		return hand;
	});

	const head = new THREE.Group();
	head.position.y = 0.82;
	body.add(head);
	add(head, 0.6, 0.54, 0.54, skin, [0, 0, 0], { round: 0.32 });
	S.eyes(THREE, head, { y: -0.04, spread: 0.13, face: 0.275, size: 1.15 });
	// The hair : the top and the back of the head for all, then the cut of each
	const hair = (w, h, d, at, more = {}) => add(head, w, h, d, o.hair, at, { round: 0.42, ...more });
	hair(0.66, 0.46, 0.36, [0, 0.05, -0.13], { round: 0.35 });
	hair(0.66, 0.2, 0.6, [0, 0.25, -0.01]);
	switch (o.style) {
		case "tousled":
			hair(0.52, 0.1, 0.12, [0, 0.17, 0.25]);
			for (const [x, y, z, rz] of [[-0.18, 0.37, 0.06, 0.5], [0.06, 0.4, -0.04, -0.2], [0.22, 0.36, 0.1, -0.6]]) hair(0.2, 0.14, 0.2, [x, y, z], { rz });
			for (const side of [-1, 1]) hair(0.12, 0.22, 0.2, [side * 0.31, 0.02, 0], { rz: side * -0.2 });
			break;
		case "swept":
			hair(0.4, 0.14, 0.18, [-0.1, 0.24, 0.24], { rz: 0.25 });
			hair(0.24, 0.12, 0.3, [0.14, 0.37, 0.02], { rz: -0.35 });
			for (const side of [-1, 1]) hair(0.07, 0.2, 0.18, [side * 0.31, 0.06, 0.04]);
			break;
		case "bun":
			hair(0.54, 0.12, 0.12, [0, 0.17, 0.25]);
			hair(0.26, 0.24, 0.26, [0, 0.4, -0.2], { round: 0.5 });
			add(head, 0.29, 0.05, 0.29, "#e65c84", [0, 0.31, -0.2]);
			for (const side of [-1, 1]) hair(0.1, 0.36, 0.14, [side * 0.31, -0.09, 0.1]);
			hair(0.3, 0.34, 0.16, [0, -0.2, -0.27]);
			break;
		case "mop":
			hair(0.62, 0.17, 0.14, [0, 0.16, 0.24]);
			hair(0.54, 0.14, 0.48, [0, 0.36, -0.02], { round: 0.5 });
			for (const side of [-1, 1]) hair(0.14, 0.32, 0.28, [side * 0.31, 0, -0.02]);
			break;
		case "parted":
			for (const side of [-1, 1]) {
				hair(0.28, 0.11, 0.14, [side * 0.16, 0.18, 0.24], { rz: side * -0.3 });
				hair(0.08, 0.26, 0.2, [side * 0.31, 0.03, 0.03]);
			}
			break;
		case "bob":
			hair(0.62, 0.15, 0.13, [0, 0.16, 0.25], { round: 0.25 });
			for (const side of [-1, 1]) hair(0.13, 0.42, 0.4, [side * 0.31, -0.05, -0.03], { round: 0.35 });
			hair(0.66, 0.4, 0.2, [0, -0.1, -0.23], { round: 0.35 });
			break;
		case "long":
			hair(0.56, 0.11, 0.12, [0, 0.19, 0.25]);
			for (const side of [-1, 1]) hair(0.12, 0.54, 0.24, [side * 0.31, -0.11, -0.03]);
			hair(0.54, 0.66, 0.18, [0, -0.24, -0.27], { round: 0.35 });
			break;
	}
	// The glasses : a frame around each eye, the bridge between them
	if (o.glasses) {
		const frame = "#8a5a30";
		for (const side of [-1, 1]) {
			for (const y of [0.05, -0.13]) add(head, 0.17, 0.022, 0.02, frame, [side * 0.135, y, 0.31], { flat: true });
			for (const x of [-0.075, 0.075]) add(head, 0.022, 0.18, 0.02, frame, [side * 0.135 + x, -0.04, 0.31], { flat: true });
		}
		add(head, 0.1, 0.022, 0.02, frame, [0, -0.02, 0.31], { flat: true });
	}
	root.scale.y = o.tall ?? 1;
	S.ink(root);

	const views = S.sheetViews(44, 3).map((v) => ({ ...v, ink: 1.25, brush: Number(options.brush ?? 1) }));
	views.push({ name: "people_big", size: [300, 360], span: 1.6, target: [0, 0.64, 0], elevation: 14, row: 6, column: 1, ink: 1.6, brush: Number(options.brush ?? 1) });
	return {
		root,
		views,
		pose(view) {
			root.rotation.y = (view.row !== undefined ? S.ROWS_YAW[view.row] : 0) * Math.PI / 180;
			// The walk (as the hero's) : a foot ahead, the hands the other way, a small bounce
			const step = view.column === 0 ? 1 : view.column === 2 ? -1 : 0;
			for (const [i, side] of [-1, 1].entries()) {
				const ahead = -side * step;
				feet[i].position.set(side * 0.11, 0.06 + (ahead > 0 ? 0.02 : 0), 0.02 + ahead * 0.1);
				hands[i].position.set(side * 0.25, 0.32, 0.02 - ahead * 0.1);
			}
			body.rotation.x = step ? 0.04 : 0;
			body.position.y = step ? 0.03 : 0;
			head.rotation.z = step * 0.04;
		},
	};
}
