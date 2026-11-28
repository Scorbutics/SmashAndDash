// Bulbizarre (Bulbasaur), cute, in the manner of Cube World : a stubby blue-green quadruped, its big wide head, red
// eyes, little ears, dark spots, and its signature : the green bulb on its back, ribbed, its tip up and back
import { sheet } from "./common.js";
import { quadruped, flat } from "./bulbasaur_line.js";

export function build(THREE, S, options = {}) {
	const m = quadruped(THREE, S, { k: 1, skin: "#70cca8", spot: "#2f8c78", earInside: "#5cb89e", pale: "#a6e4cc", headSize: 1.08 });
	const { root, plant } = m;
	// The bulb : a round green block, the ribs darker, its tip
	const green = "#62c040", deep = "#4a9e34";
	const bulb = S.box(0.42, 0.34, 0.42, green, 0.5);
	bulb.position.y = 0.15;
	plant.add(bulb);
	// Its lobes, a darker green between them
	for (const a of [0, 1, 2, 3]) {
		const lobe = S.box(0.2, 0.26, 0.12, a % 2 ? green : deep, 0.5);
		const g = new THREE.Group();
		g.rotation.y = a * Math.PI / 2 + Math.PI / 4;
		lobe.position.set(0, 0.15, 0.17);
		lobe.rotation.x = -0.15;
		g.add(lobe);
		plant.add(g);
	}
	const tip = S.box(0.22, 0.16, 0.22, green, 0.5);
	tip.position.set(0, 0.34, -0.04);
	tip.rotation.x = -0.35;
	plant.add(tip);
	const point = S.box(0.1, 0.1, 0.1, green, 0.45);
	point.position.set(0, 0.43, -0.09);
	point.rotation.x = -0.5;
	plant.add(point);
	S.ink(root);

	const views = sheet(S, "bulbizarre", 40, options, { span: 1.3, y: 0.38 });
	return { root, views, pose: m.pose };
}
