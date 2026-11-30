// Nosferapti : its character sheet for the map and a big view (zubat_line.js)
import { zubat } from "./zubat_line.js";

export function build(THREE, S, options = {}) {
	return zubat(THREE, S, options);
}
