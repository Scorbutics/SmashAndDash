// Paras : its character sheet for the map and a big view (paras_line.js)
import { paras } from "./paras_line.js";

export function build(THREE, S, options = {}) {
	return paras(THREE, S, options);
}
