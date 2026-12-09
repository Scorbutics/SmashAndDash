// The parts of the line of Tentacool (72 Tentacool, 73 Tentacruel) : jellyfish swimming, a dome with red gems, tentacles
// of soft blocks hanging under it (a chain of joints : they sway and curl)

// A tentacle : "count" blocks from "from" to "to" in size (a joint each, nested), the first at the origin, hanging down.
// Returns { group, joints }
export function tentacle(THREE, S, { count = 5, length = 0.1, from = 0.08, to = 0.04, color, tip = null }) {
	const group = new THREE.Group();
	const joints = [];
	let parent = group;
	for (let i = 0; i < count; i++) {
		const joint = new THREE.Group();
		if (i > 0) joint.position.y = -length;
		parent.add(joint);
		const size = from + (to - from) * (i / Math.max(1, count - 1));
		const piece = S.box(size, length * 1.25, size, i === count - 1 && tip ? tip : color, 0.48);
		piece.position.y = -length / 2;
		joint.add(piece);
		joints.push(joint);
		parent = joint;
	}
	return { group, joints };
}

// Bends a tentacle : each joint turned by "bend" (x : forward/back, z : sideways), more towards the tip with "curl"
export function bend(joints, { x = 0, z = 0, curl = 0 }) {
	joints.forEach((joint, i) => {
		const t = i / Math.max(1, joints.length - 1);
		joint.rotation.x = x * (1 + curl * t);
		joint.rotation.z = z * (1 + curl * t);
	});
}

// A gem : a red rounded block, a darker rim and a white glint (the eyes of the jellyfish, as the cute drawings make them)
export function gem(THREE, S, { size = 0.1, color = "#f0304e", glint = true }) {
	const group = new THREE.Group();
	const stone = S.box(size, size * 1.05, size * 0.7, color, 0.5);
	group.add(stone);
	if (glint) {
		const light = S.box(size * 0.32, size * 0.36, 0.02, "#ffffff", 0.45, { flat: true });
		light.position.set(-size * 0.18, size * 0.2, size * 0.36);
		light.userData.noInk = true;
		group.add(light);
	}
	return group;
}
