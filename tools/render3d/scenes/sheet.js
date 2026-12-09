// What the scenes of the chromis share (tools/render3d/scenes/chromis/<id>.js, a pack's scenes/monsters/<id>.js : the character sheet of the species <id>,
// Sprites/Charsets/<id>.png, made by tools/assets/charsets3d.sh). A scene : build(THREE, S, options) -> { root, views,
// pose(view) }, its views from sheet() ; its pose turns it to the direction of the row (turn) and moves its parts for the
// step of the column (step : 1 a step, 0 standing, -1 the other step).
//   Cube World proportions (style.js, scenes/hero.js) : soft blocks (S.box), a big head, big eyes low on the face
//   (S.eyes), short legs ; the colours of the species, bright ; S.ink(root) at the end of the model.
//   The size : "unit" the pixels of a world unit in the 72 px frame, the feet on its row 64 (charsets3d.sh aligns them) :
//   a small chromis (Blairot, Tubeline) about 30 px tall, a middle one 40 to 48, a big last evolution up to 62 (its
//   whole body in the frame in the 8 directions : a long tail or wings too).
//   The front of the model looks to +z, its feet at y = 0, x its right.

// The views of the sheet (6 columns, the 3 of the walk rendered ; 8 rows, the directions) and a big view to look at it
export function sheet(S, name, unit, options = {}, big = {}) {
	const views = S.sheetViews(unit, 3).map((v) => ({ ...v, ink: 1.25, brush: Number(options.brush ?? 1) }));
	views.push({ name: `${name}_big`, size: [320, 320], span: big.span ?? 1.6, target: [0, big.y ?? 0.5, 0], elevation: 16, row: 6, column: 1, ink: 1.6, brush: Number(options.brush ?? 1) });
	return views;
}

// Turns the model to the direction of the row of the view
export function turn(S, root, view) {
	const yaw = view.row !== undefined ? S.ROWS_YAW[view.row] : 0;
	root.rotation.y = yaw * Math.PI / 180;
}

// The step of the walk in the column of the view : 1, 0 (standing), -1
export function step(view) {
	return view.column === 1 || view.column === undefined ? 0 : (view.column === 0 ? 1 : -1);
}
