// Doduo : its character sheet for the map and a big view (doduo_line.js)
import { doduo } from "./doduo_line.js";

export function build(THREE, S, options = {}) {
	return doduo(THREE, S, options);
}
