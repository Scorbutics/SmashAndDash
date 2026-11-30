// Mimitoss : its character sheet for the map and a big view (venonat_line.js)
import { venonat } from "./venonat_line.js";

export function build(THREE, S, options = {}) {
	return venonat(THREE, S, options);
}
