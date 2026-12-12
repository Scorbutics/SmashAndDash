// The outside of the masterpiece of the Forges : the sunken forge, a squat tower of bricks ; the door of their small dungeons, an iron door in a rock
import { kit, BIG, SMALL } from "/scenes/landmark_kit.js";

export function build(THREE, S, options = {}) {
	const { group, put, hollow, scene } = kit(THREE, S);
	// The forge : a squat tower of bricks, its chimneys, its embers
	const forge = group("forge"); const brick = { pattern: "bricks", scale: 1.4 };
	put(forge, S.box(5.4, 3.6, 2.2, "#a3503a", 0.2, brick), 0, 1.8, -1.3); put(forge, S.box(4.4, 1.6, 2, "#8a3c2c", 0.2, brick), 0, 4.2, -1.5);
	put(forge, S.box(6, 0.5, 2.5, "#4a3a3c", 0.2), 0, 3.5, -1.2); put(forge, S.box(4.9, 0.45, 2.2, "#4a3a3c", 0.2), 0, 5.1, -1.4);
	for (const [x, h] of [[-1.5, 3.6], [1.4, 2.6]]) { put(forge, S.box(0.9, h, 0.9, "#7a3426", 0.2, brick), x, 5 + h / 2, -1.6); put(forge, S.box(1.15, 0.35, 1.15, "#33262a", 0.2), x, 5 + h, -1.6); put(forge, S.blob(0.36, 0.2, 0.3, "#f0a030", { flat: true }), x, 5.3 + h, -1.5); }
	for (const x of [-2, 2]) { put(forge, S.box(0.8, 0.9, 0.2, "#33262a", 0.2), x, 2.3, -0.15); put(forge, S.box(0.56, 0.66, 0.1, "#f0a030", 0.2, { flat: true }), x, 2.3, 0); }
	for (const [x, s] of [[-2.6, 0.6], [2.7, 0.7], [-1.7, 0.4]]) put(forge, S.blob(s, s * 0.6, s * 0.6, "#3c3436", { facets: true }), x, s * 0.4 + 0.1, -0.25);
	hollow(forge, "#4a3a3c", "#f08030");

	const rand = S.random(1063);
	// The iron door in a rock : boulders, a dark iron door, its rivets, a lamp
	const rock = group("petit"); const stone = ["#9a8c84", "#857870", "#6e625c"];
	for (let i = 0; i < 16; i++) { const a = rand() * Math.PI, d = 0.6 + rand() * 0.5; put(rock, S.blob(0.75 + rand() * 0.35, 0.65 + rand() * 0.3, 0.6, stone[i % 3], { facets: true }), Math.cos(a) * d * 1.8, Math.sin(a) * d * 2.2 + 0.3, -1 + rand() * 0.5); }
	put(rock, S.box(1.1, 1.8, 0.25, "#4a3c40", 0.2), 0, 0.9, 0.1);
	for (const [x, y] of [[-0.4, 1.6], [0.4, 1.6], [-0.4, 0.3], [0.4, 0.3], [-0.4, 0.95], [0.4, 0.95]]) put(rock, S.blob(0.05, 0.05, 0.04, "#c8a878"), x, y, 0.25);
	put(rock, S.box(1.2, 0.12, 0.3, "#33262a", 0.2), 0, 1.85, 0.1);
	put(rock, S.blob(0.16, 0.2, 0.12, "#f0a030", { flat: true }), 0.85, 1.6, 0.3);

	return scene([{ name: "landmark_forge", part: "forge", ...BIG }, { name: "petit_forge", part: "petit", ...SMALL }]);
}
