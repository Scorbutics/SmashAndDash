// The master of the storm, large : what shows itself on the roof of the tower (Graphic/RoofIntro), in front ; from above, its shadow over the
// land. Its model is the one of its sheet. tools/assets/tower3d.sh
import { build as master } from "./monsters/145.js";
// (The Kanto pack's master of the storms ; the base's : tools/render3d/scenes/roof_master.js)
export function build(THREE, S, options = {}) {
	const scene = master(THREE, S, options);
	const base = scene.views.find((v) => v.frame) ?? scene.views[0];
	const views = [];
	for (let column = 0; column < 3; column++) {
		views.push({ ...base, name: `front_${column}`, row: 2, column, yaw: 0, size: [480, 480], supersample: 2, ink: 2.2 });
		views.push({ ...base, name: `above_${column}`, row: 0, column, yaw: 0, size: [480, 480], supersample: 1, elevation: 72, span: base.span * 1.15, target: [0, 0.5, 0], ink: 0 });
	}
	return { ...scene, views };
}
