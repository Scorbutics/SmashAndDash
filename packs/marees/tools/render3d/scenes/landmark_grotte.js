// The outside of the masterpiece of the Marees : the cave of the tides, an arch of wet rock ; the door of their small dungeons, the mouth of a sea cave
import { kit, BIG, SMALL } from "/scenes/landmark_kit.js";

export function build(THREE, S, options = {}) {
	const { group, put, hollow, scene } = kit(THREE, S);
	// The cave : an arch of wet rock, shells, the water at its foot
	const cave = group("grotte"); const tones = ["#8fb0b8", "#6a94a8", "#4a7a96", "#355d7c"];
	const rand = S.random(77);
	for (let i = 0; i < 46; i++) { const a = rand() * Math.PI, d = Math.sqrt(rand()); const x = Math.cos(a) * d * 3.4, y = Math.sin(a) * d * 5.6; const shade = Math.max(0, Math.min(3, Math.round((x + 3) / 2.4 + (4 - y) / 2.4))); put(cave, S.blob(0.8 + rand() * 0.5, 0.7 + rand() * 0.45, 0.6, tones[shade], { facets: true }), x, y + 0.5, -1.4 + rand() * 0.8); }
	for (const [x, y, c] of [[-1.5, 2.6, "#f2c8b8"], [1.6, 1.8, "#f6e6c4"], [0.6, 4.2, "#f2c8b8"], [-2.2, 1.1, "#f6e6c4"]]) put(cave, S.blob(0.24, 0.24, 0.14, c), x, y, 0.1);
	for (const x of [-2.3, 2.2]) put(cave, S.blob(1, 0.14, 0.5, "#4fa4e8"), x, 0.14, -0.2);
	hollow(cave, "#b8d2d8", "#4fa4e8");

	// The mouth of a sea cave : wet rocks in an arch, the water lapping in the dark, shells
	const rand2 = S.random(1064);
	const petit = group("petit"); const sea = ["#8fb0b8", "#6a94a8", "#4a7a96"];
	for (let i = 0; i < 22; i++) { const a = rand2() * Math.PI, d = 0.75 + rand2() * 0.35; put(petit, S.blob(0.6 + rand2() * 0.3, 0.55 + rand2() * 0.3, 0.5, sea[i % 3], { facets: true }), Math.cos(a) * d * 1.8, Math.sin(a) * d * 2.1 + 0.2, -1 + rand2() * 0.6); }
	put(petit, S.blob(0.85, 1.05, 0.15, "#1c2830", { flat: true }), 0, 0.85, 0.05);
	put(petit, S.blob(0.75, 0.12, 0.35, "#4fa4e8"), 0, 0.12, 0.2);
	for (const [x, y, c] of [[-1.2, 1.9, "#f2c8b8"], [1.1, 1.4, "#f6e6c4"], [0.5, 2.6, "#f2c8b8"]]) put(petit, S.blob(0.16, 0.16, 0.1, c), x, y, 0.2);

	return scene([{ name: "landmark_grotte", part: "grotte", ...BIG }, { name: "petit_grotte", part: "petit", ...SMALL }]);
}
