// Parasect : its character sheet for the map and a big view (paras_line.js)
import { parasect } from "./paras_line.js";

export function build(THREE, S, options = {}) {
	return parasect(THREE, S, options);
}
