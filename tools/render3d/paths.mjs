// The channels of the floors of the tower (scenes/tower_floor.js), for the sparks that run along them (Graphic/TowerLight) : a line a channel,
// "<design> <1 : a large one> x y x y ...", in pixels of the picture of the floor, to the middle. node tools/render3d/paths.mjs > Menu/tower_paths.txt
import * as THREE from "three";
import { build, DESIGNS } from "./scenes/tower_floor.js";
const random = (seed) => () => { seed = (seed * 16807 + 11) % 2147483647; return seed / 2147483647; };
for (let design = 0; design < DESIGNS; design++) {
	const S = { random, part: (geometry) => new THREE.Mesh(geometry), ink() {} };
	for (const { points, main } of build(THREE, S, { design }).paths) {
		const far = ([x, z]) => Math.hypot(x, z);
		const way = far(points[0]) >= far(points[points.length - 1]) ? points : [...points].reverse();
		console.log([design, main ? 1 : 0, ...way.flatMap(([x, z]) => [Math.round(408 + x * 48), Math.round(312 + z * 48)])].join(" "));
	}
}
