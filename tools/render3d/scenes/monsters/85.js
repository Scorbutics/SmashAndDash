// Dodrio : its character sheet for the map and a big view (doduo_line.js)
import { dodrio } from "./doduo_line.js";

export function build(THREE, S, options = {}) {
	return dodrio(THREE, S, options);
}
