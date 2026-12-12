// The dungeon of the base outside (Graphic/GUI/Landmarks), 10 x 11 blocks, its hollow on its foot : the workshop without colours (the
// masterpieces of the packs : their scenes landmark_<kind>.js, landmark_kit.js)
import { kit, BIG } from "./landmark_kit.js";

export function build(THREE, S, options = {}) {
	const { group, put, hollow, scene } = kit(THREE, S);
	// The workshop : a tall house of parchment, an easel on its roof, a brush
	const shop = group("atelier"); const paper = "#f0e4c6", line = "#5a5348";
	put(shop, S.box(4.8, 4, 2, paper, 0.12), 0, 2, -1.3); for (const x of [-2.3, -0.95, 0.95, 2.3]) put(shop, S.box(0.24, 4, 0.2, line, 0.2), x, 2, -0.25); put(shop, S.box(4.8, 0.24, 0.2, line, 0.2), 0, 3.0, -0.25);
	for (const s of [-1, 1]) { const r = put(shop, S.box(3.6, 0.4, 2.4, "#a39880", 0.2), s * 1.45, 4.7, -1.2); r.rotation.z = -s * 0.5; }
	put(shop, S.box(2.3, 2.1, 0.2, "#faf4e2", 0.08), 0, 7.2, -1.2); for (const [x, y, w, h] of [[0, 8.3, 2.5, 0.2], [0, 6.1, 2.5, 0.2], [-1.2, 7.2, 0.2, 2.4], [1.2, 7.2, 0.2, 2.4]]) put(shop, S.box(w, h, 0.26, line, 0.2), x, y, -1.1);
	for (const s of [-1, 1]) put(shop, S.box(0.2, 2.2, 0.2, line, 0.2), s * 0.8, 5.4, -1.3).rotation.z = s * 0.22;
	put(shop, S.blob(0.5, 0.26, 0.08, "#2c261f", { flat: true }), -0.3, 7.4, -1); put(shop, S.blob(0.26, 0.4, 0.08, "#2c261f", { flat: true }), 0.4, 6.9, -1);
	const brush = put(shop, S.box(0.2, 3, 0.2, "#8a6a48", 0.3), 2.7, 2.2, 0); brush.position.y += 0.3; brush.rotation.z = -0.18; put(shop, S.blob(0.24, 0.5, 0.2, "#2c261f"), 2.96, 3.8, 0);
	for (const x of [-1.65, 1.65]) put(shop, S.box(0.7, 0.8, 0.1, "#c9bd9e", 0.15), x, 1.8, -0.2);
	hollow(shop, line, null);
	return scene([{ name: "landmark_atelier", part: "atelier", ...BIG }]);
}
