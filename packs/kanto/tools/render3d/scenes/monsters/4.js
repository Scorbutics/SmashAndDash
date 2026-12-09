// Salamèche (Charmander), cute, in the manner of Cube World : a little orange lizard on two stubby feet, its cream belly,
// a big round head with big eyes and a smile, little arms, and its signature : the tail curving up, the flame at its tip
import { sheet } from "./common.js";
import { biped } from "./charmander_line.js";

export function build(THREE, S, options = {}) {
	const m = biped(THREE, S, { k: 1, skin: "#f6923a", belly: "#fbe08e", flame: 1.4, eyeSize: 1.35, eyeY: 0.04, tail: [[0.2, 0.14], [0.18, 0.12], [0.16, 0.1]], tailBend: 0.5 });
	S.ink(m.root);
	const views = sheet(S, "salameche", 36, options, { span: 1.4, y: 0.5 });
	return { root: m.root, views, pose: m.pose };
}
