// The palette of the trainer (its endurance : Gameplay/Control/Endurance.h, drawn by Graphic/GUI/PaletteGauge ; tools/assets/palette3d.sh
// writes Menu/palette) : a round little board, its thumb hole at the top, a socket for each dab of paint on an arc from its upper left,
// down around its bottom, to its right (as a toy palette) ; a ball of paint in each, the colours of the seasons first. Seen from above,
// a little oblique as the world. The design units : the board 200 x 140, its middle (100, 70) at the middle of the picture, a unit a
// pixel (tile 100 a world unit) ; the sockets of n dabs : PaletteGauge::Socket, the same formula.
// (The seasons first, then the colours of the camps : Levels/camp.miniska, the pigments of the lands)
export const COLOURS = ["#4c9a2a", "#e6a01e", "#c8321e", "#2c6ad4", "#7d3fc4", "#1fa88f", "#e8701a", "#8cc63c", "#a8324e", "#5ab4e0", "#c8963c", "#e8d84a", "#4a3a8a", "#e898b8", "#3c8a5a"];
export const WIDTH = 232, HEIGHT = 180, OBLIQUE = 0.35, THICK = 0.08;

// The middle and the radius of the socket i of n (design units) : evenly along the arc of an ellipse around the thumb hole, from its upper
// left (150 degrees) down around its bottom to its right (5 degrees)
export function socket(n, i) {
	const from = 150, to = 365, steps = 720, ax = 70, ay = 42, cy = 65.8;
	const point = (d) => { const a = d * Math.PI / 180; return [100 + Math.cos(a) * ax, cy - Math.sin(a) * ay]; };
	const lengths = [0];
	for (let k = 1; k <= steps; k++) {
		const [x0, y0] = point(from + (to - from) * (k - 1) / steps), [x1, y1] = point(from + (to - from) * k / steps);
		lengths.push(lengths[k - 1] + Math.hypot(x1 - x0, y1 - y0));
	}
	const want = lengths[steps] * (n === 1 ? 0.5 : i / (n - 1));
	let k = 0;
	while (k < steps && lengths[k + 1] < want) k++;
	const [x, y] = point(from + (to - from) * k / steps);
	return [x, y, n > 13 ? 8 : n > 11 ? 9 : n > 9 ? 10 : n > 8 ? 11 : n > 7 ? 12 : n > 6 ? 13 : n > 5 ? 14 : n > 4 ? 16 : 18];
}

export function build(THREE, S, options = {}) {
	const root = new THREE.Group();
	const at = (px, py) => [(px - 100) / 100, (py - 70) / 100];
	// The board : its outline (design units), extruded, rounded at its edge, its thumb hole through it
	const board = new THREE.Shape();
	const P = (px, py) => { const [x, z] = at(px, py); return [x, -z]; };
	board.moveTo(...P(100, 4.2));
	board.bezierCurveTo(...P(160, 2.8), ...P(196, 28), ...P(196, 65.8));
	board.bezierCurveTo(...P(196, 109), ...P(156, 135.8), ...P(100, 135.8));
	board.bezierCurveTo(...P(40, 135.8), ...P(4, 109), ...P(4, 65.8));
	board.bezierCurveTo(...P(4, 28), ...P(40, 5.6), ...P(100, 4.2));
	const hole = new THREE.Path();
	const [hx, hz] = at(100, 42);
	hole.absarc(hx, -hz, 0.16, 0, Math.PI * 2, true);
	board.holes.push(hole);
	const geometry = new THREE.ExtrudeGeometry(board, { depth: THICK, bevelEnabled: true, bevelThickness: 0.025, bevelSize: 0.025, bevelSegments: 3, curveSegments: 48 });
	const wood = S.part(geometry, "#c98a4c", { pattern: options.pattern ?? "planks", scale: 0.6 });
	wood.rotation.x = -Math.PI / 2;
	root.add(wood);
	const top = THICK + 0.025;
	// The sockets of each count of dabs (only those of the view shown) ; the balls, one a view
	const sockets = {};
	for (let n = 3; n <= 15; n++) {
		const g = new THREE.Group();
		for (let i = 0; i < n; i++) {
			const [px, py, r] = socket(n, i);
			const [x, z] = at(px, py);
			const rim = S.part(new THREE.CylinderGeometry((r + 3) / 100, (r + 3) / 100, 0.012, 40), "#9c6a3c", { flat: true });
			rim.position.set(x, top + 0.004, z);
			const pit = S.part(new THREE.CylinderGeometry((r + 1) / 100, (r + 1) / 100, 0.012, 40), "#7e5230", { flat: true });
			pit.position.set(x, top + 0.006, z);
			g.add(rim, pit);
		}
		sockets[n] = g;
		root.add(g);
	}
	const balls = COLOURS.map((colour) => {
		const ball = new THREE.Group();
		const body = S.blob(0.18, 0.17, 0.18, colour, { steps: 2 });
		body.position.set(0, 0.17, 0);
		// (Its glint : a cream mark, flat, on its lit side)
		const glint = S.blob(0.05, 0.012, 0.028, "#fff6dc", { flat: true });
		glint.position.set(-0.075, 0.3, -0.07);
		glint.rotation.y = 0.6;
		glint.userData.noInk = true;
		ball.add(body, glint);
		root.add(ball);
		return ball;
	});
	S.ink(root);
	const views = [];
	for (let n = 3; n <= 15; n++) {
		views.push({ name: `board_${n}`, n, size: [WIDTH, HEIGHT], tile: 100, oblique: OBLIQUE, supersample: 4, target: [0, -0.04], ink: 1.6, brush: Number(options.brush ?? 1) });
	}
	COLOURS.forEach((c, k) => views.push({ name: `ball_${k}`, ball: k, size: [48, 48], tile: 100, oblique: OBLIQUE, supersample: 6, target: [0, -OBLIQUE * 0.17], ink: 1.4, wash: 0.5, brush: Number(options.brush ?? 1) }));
	return {
		root,
		views,
		pose(view) {
			wood.visible = view.ball === undefined;
			for (let n = 3; n <= 7; n++) sockets[n].visible = view.n === n;
			balls.forEach((b, k) => { b.visible = view.ball === k; });
		},
	};
}
