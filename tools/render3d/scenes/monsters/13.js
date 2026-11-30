// Aspicot : its character sheet for the map and a big view (weedle_line.js)
import { weedle } from "./weedle_line.js";

export function build(THREE, S, options = {}) {
	return weedle(THREE, S, options);
}
