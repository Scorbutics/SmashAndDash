// Sceaulin (Dragon) : a tall seal whose handle became a beast, crouched on it, horns and curls of mane ; it leaves red seals
// where it hops (seal.js : its line)
import { sheet } from "./parts.js";
import { buildSeal } from "./seal.js";

export function build(THREE, S, options = {}) {
	const b = buildSeal(THREE, S, { colors: { stone: "#cc7c4c", dark: "#8a4a2a", paste: "#c8241e", horn: "#f4e6c8", mark: "#e8c050" }, k: 1.25, beast: true });
	return { root: b.root, views: sheet(S, "sceaulin", 40, options, { span: 1.3, y: 0.32 }), pose: b.pose };
}
