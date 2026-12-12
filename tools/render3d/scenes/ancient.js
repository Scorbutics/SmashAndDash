// The remains of an older water people (a look with "ancient" in its tones : the Marées) : the flagstones of their
// plazas, carved as the walls of their temples (grooves crossing in an ogee lattice, a raised teardrop in each cell,
// curling tendrils, a carved border ; the medallion : rings and a crest of three fins), and the leftovers of their
// buildings in pearl stone (a fin arch, a fallen shrine, a dry basin and its leaping fish, a column).
// A flagstone is drawn by its corners, as the grounds of the game blend : each corner of the grid is stone or grass, the
// stone kept where their blend passes a worn threshold that is 0.5 on the edges of the block (the cuts of two neighbours
// meet), dust in the grooves, sand along the cut, bare earth and a fragment where the stone is gone.
// Used by scenes/tiles_objects.js (the tiles of the look : ancient_<corners>, stamp_remain_<name>) and the proposals.
import { mergeGeometries } from "three/addons/utils/BufferGeometryUtils.js";
import { tuft } from "./grass.js";

const TIDES = { top: "#74c2bc", pale: "#86cdc4", deep: "#68b2b4", groove: "#2a6676", relief: "#b4ece2", moss: "#9cbc50",
	dust: "#b49c6c", dirt: "#8a6e48", earth: "#bfa070", sand: "#f0d89a",
	pearl: "#f7f2e8", pearlShade: "#dde3ee", aqua: "#7fd4e0", aquaDeep: "#4fb0c4", gold: "#e8bf5c", dome: "#c4eef0", rib: "#7cc6d8", water: "#3ccac4" };

// (the stone of the Marées ; a look gives its own : "ancient": { its colours } in its tones, the Racines)
export const STONE = TIDES;

// The pavings drawn by their corners (their tiles <paving>_<corners> : the cities of tools/worldgen, Generation/City.h floors=) : the
// ancient flagstones ; the mosaic of the temples (pearl, rings of waves) ; pearl slabs in a running bond ; sandy cobbles ; pearl cobbles (the
// plazas)
export const PAVINGS = ["ancient", "mosaic", "slab", "cobble", "pebble"];

// The corners of a flagstone, in the order of its key : -x-z, +x-z, +x+z, -x+z (the top left of the block first, clockwise)
export const CORNER_KEYS = Array.from({ length: 15 }, (_, i) => (i + 1).toString(2).padStart(4, "0"));

// "carve" : what is carved in the flagstones ("" the lattice of the Marées ; "basalt" : the tops of hexagonal columns of basalt, a look's
// "shapes.paving" : the Forges)
export function kit(THREE, S, { grass = "#b8cc5a", seed = 61, stone = {}, carve = "" } = {}) {
	const STONE = { ...TIDES, ...stone };
	const rand = S.random(seed);
	const mat = (color, o = {}) => S.toon(color, o);
	const mesh = (geometry, color, o = {}) => new THREE.Mesh(geometry, mat(color, o));
	const add = (parent, m, x = 0, y = 0, z = 0) => { m.position.set(x, y, z); parent.add(m); return m; };
	const plain = (m) => { m.userData.noInk = true; return m; };
	const toward = (a, b, t) => "#" + new THREE.Color(a).lerp(new THREE.Color(b), t).getHexString();
	const poly = (points) => new THREE.Shape(points.map(([x, z]) => new THREE.Vector2(x, z)));
	const ellipse = (cx, cz, rx, rz, wobble = 0.1, n = 24) => poly(Array.from({ length: n }, (_, i) => {
		const a = (i / n) * Math.PI * 2;
		const r = 1 + wobble * Math.sin(a * 3 + cx) + wobble * 0.5 * Math.cos(a * 5 + cz);
		return [cx + Math.cos(a) * rx * r, cz + Math.sin(a) * rz * r];
	}));
	const inside = (points, x, z) => {
		let c = false;
		for (let i = 0, j = points.length - 1; i < points.length; j = i++) {
			const [xi, zi] = points[i], [xj, zj] = points[j];
			if ((zi > z) !== (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) c = !c;
		}
		return c;
	};
	const flat = (parent, shape, material, y = 0.004) => {
		material.side = THREE.DoubleSide;
		const m = new THREE.Mesh(new THREE.ShapeGeometry(shape, 24), material);
		m.rotation.x = Math.PI / 2;
		m.position.y = y;
		m.userData.noInk = true;
		m.userData.noShadow = true;
		parent.add(m);
		return m;
	};
	// A slab of a shape (its top at h), its outline from its sides only
	const slab = (parent, shape, h, color, o = {}) => {
		const m = mesh(new THREE.ExtrudeGeometry(shape, { depth: h, bevelEnabled: false, curveSegments: 16 }), color, { steps: 3, ...o });
		m.rotation.x = Math.PI / 2;
		m.position.y = h;
		m.userData.noInk = true;
		const sides = m.geometry.groups.find((g) => g.materialIndex === 1);
		const position = m.geometry.attributes.position;
		const edge = new THREE.BufferGeometry();
		edge.setAttribute("position", new THREE.Float32BufferAttribute(Array.from(position.array.slice(sides.start * 3, (sides.start + sides.count) * 3)), 3));
		edge.computeVertexNormals();
		const outline = new THREE.Mesh(edge, new THREE.MeshBasicMaterial({ visible: false }));
		outline.userData.noShadow = true;
		m.add(outline);
		parent.add(m);
		return m;
	};
	const tufts = (parent, x, z, s = 1) => {
		const t = tuft(THREE, S, rand, 7);
		t.traverse((c) => { if (c.isMesh && !c.userData.hull) c.material = mat(rand() < 0.5 ? grass : toward(grass, "#6a8a30", 0.4), { facets: true, side: THREE.DoubleSide }); });
		t.scale.set(s, s * 1.2, s);
		return add(parent, t, x, 0, z);
	};

	// ---------------------------------------------------------------- the carving
	const ribbon = (points, w, clip = null) => {
		const positions = [];
		for (let i = 0; i + 1 < points.length; i++) {
			const [ax, az] = points[i], [bx, bz] = points[i + 1];
			if (clip && !clip((ax + bx) / 2, (az + bz) / 2)) continue;
			const len = Math.hypot(bx - ax, bz - az) || 1;
			const nx = (-(bz - az) / len) * w / 2, nz = ((bx - ax) / len) * w / 2;
			positions.push(ax + nx, 0, az + nz, bx + nx, 0, bz + nz, bx - nx, 0, bz - nz, ax + nx, 0, az + nz, bx - nx, 0, bz - nz, ax - nx, 0, az - nz);
		}
		const g = new THREE.BufferGeometry();
		g.setAttribute("position", new THREE.Float32BufferAttribute(positions, 3));
		g.computeVertexNormals();
		return g;
	};
	const arcPoints = (cx, cz, r, a0, a1, n = 10) => Array.from({ length: n + 1 }, (_, i) => { const a = a0 + (a1 - a0) * (i / n); return [cx + Math.cos(a) * r, cz + Math.sin(a) * r]; });
	// The carving of a flagstone of side s : grooves and reliefs ("ogee", "lattice" : the lattice, its tendrils turned
	// another way ; "medallion")
	const carving = (s, kind, clip = null) => {
		const grooves = [], reliefs = [];
		const R = (points, w) => ribbon(points, w, clip);
		const h = s / 2, w = s * 0.035;
		const frame = h * 0.86;
		grooves.push(R([[-frame, -frame], [frame, -frame], [frame, frame], [-frame, frame], [-frame, -frame]], w));
		if (kind === "medallion") {
			for (const r of [0.78, 0.6]) grooves.push(R(arcPoints(0, 0, h * r, 0, Math.PI * 2, 32), w));
			for (let k = -1; k <= 1; k++) {
				const fin = new THREE.CircleGeometry(1, 12);
				fin.scale(h * 0.11, h * 0.36, 1);
				fin.translate(0, h * 0.22, 0);
				fin.rotateZ(k * 0.62);
				fin.rotateX(-Math.PI / 2);
				reliefs.push(fin);
			}
			const gem = new THREE.CircleGeometry(h * 0.1, 14);
			gem.rotateX(-Math.PI / 2);
			reliefs.push(gem);
			for (let i = 0; i < 4; i++) {
				const a = i * Math.PI / 2 + Math.PI / 4;
				grooves.push(R(arcPoints(Math.cos(a) * frame * 0.92, Math.sin(a) * frame * 0.92, h * 0.16, a + Math.PI * 0.6, a + Math.PI * 1.4, 8), w));
			}
			return { grooves, reliefs };
		}
		const amp = frame * 0.38;
		for (const k of [-0.42, 0.42].map((v) => v * frame)) {
			for (const sign of [1, -1]) {
				const pts = [];
				for (let i = 0; i <= 20; i++) {
					const x = -frame + (2 * frame * i) / 20;
					pts.push([x, k + sign * amp * Math.sin((Math.PI * (x + frame)) / frame)]);
				}
				grooves.push(R(pts, w));
			}
			for (const cx of [-frame / 2, frame / 2]) {
				const drop = new THREE.CircleGeometry(1, 14);
				drop.scale(frame * 0.12, amp * 0.42, 1);
				drop.rotateX(-Math.PI / 2);
				drop.translate(cx, 0, k);
				reliefs.push(drop);
			}
			for (const cx of [-frame, 0, frame]) {
				const side = cx === 0 ? 1 : -Math.sign(cx);
				grooves.push(R(arcPoints(cx + side * frame * 0.12, k, frame * 0.1, Math.PI, Math.PI * (kind === "lattice" ? 2.6 : 2.2), 10), w * 0.8));
			}
		}
		return { grooves, reliefs };
	};

	// The tops of hexagonal columns of basalt in a flagstone of side s : the joints of a grid of hexagons within its frame ("lattice" : the
	// grid shifted by half a column ; "medallion" : two hexagons one in the other, a raised one in the middle)
	const basalt = (s, kind, clip = null) => {
		const grooves = [], reliefs = [];
		const h = s / 2, w = s * 0.035;
		const frame = h * 0.86;
		const R = (points, width = w) => ribbon(points, width, clip);
		const hexagon = (cx, cz, r) => Array.from({ length: 7 }, (_, i) => { const a = (i / 6) * Math.PI * 2; return [cx + Math.cos(a) * r, cz + Math.sin(a) * r]; });
		grooves.push(R([[-frame, -frame], [frame, -frame], [frame, frame], [-frame, frame], [-frame, -frame]]));
		if (kind === "medallion") {
			grooves.push(R(hexagon(0, 0, frame * 0.8)));
			grooves.push(R(hexagon(0, 0, frame * 0.55)));
			const top = new THREE.CircleGeometry(frame * 0.3, 6);
			top.rotateX(-Math.PI / 2);
			reliefs.push(top);
			return { grooves, reliefs };
		}
		const r = frame / 2.3, dx = r * 1.5, dz = r * Math.sqrt(3);
		const shift = kind === "lattice" ? dz / 2 : 0;
		const within = (x, z) => Math.abs(x) < frame - w && Math.abs(z) < frame - w;
		for (let i = -3; i <= 3; i++) {
			for (let j = -3; j <= 3; j++) {
				const cx = i * dx, cz = j * dz + (i % 2 ? dz / 2 : 0) + shift;
				const ring = hexagon(cx, cz, r);
				for (let k = 0; k < 6; k++) {
					const [ax, az] = ring[k], [bx, bz] = ring[k + 1];
					// (cut at the frame ; a joint of two columns drawn twice, the same)
					const n = 6, pts = [];
					for (let t = 0; t <= n; t++) pts.push([ax + ((bx - ax) * t) / n, az + ((bz - az) * t) / n]);
					const inside = pts.filter(([x, z]) => within(x, z));
					if (inside.length >= 2) grooves.push(R(inside));
				}
			}
		}
		return { grooves, reliefs };
	};

	// ---------------------------------------------------------------- a flagstone by its corners
	// corners : "1011" (-x-z, +x-z, +x+z, -x+z ; 1 stone, 0 grass) ; kind : ogee, lattice, medallion. Its own dice ("seed")
	// The surface of a paving : its stone (tones, the painted pattern) and what is carved in it (grooves and reliefs, their colours)
	const surface = (paving, s, kind, clip, dice) => {
		const h = s / 2, frame = h * 0.86, w = s * 0.035;
		const R = (points, width = w) => ribbon(points, width, clip);
		if (paving === "ancient" && carve === "basalt") {
			return { tones: [STONE.top, STONE.pale, STONE.deep], pattern: "plaster", scale: 2, ...basalt(s, kind, clip), groove: STONE.groove, relief: STONE.relief };
		}
		if (paving === "ancient") {
			return { tones: [STONE.top, STONE.pale, STONE.deep], pattern: "plaster", scale: 2, ...carving(s, kind, clip), groove: STONE.groove, relief: STONE.relief };
		}
		const grooves = [], reliefs = [];
		const medallion = () => {
			for (const r of [0.78, 0.6]) grooves.push(R(arcPoints(0, 0, h * r, 0, Math.PI * 2, 32)));
			for (let k = -1; k <= 1; k++) {
				const fin = new THREE.CircleGeometry(1, 12);
				fin.scale(h * 0.1, h * 0.32, 1);
				fin.translate(0, h * 0.2, 0);
				fin.rotateZ(k * 0.62);
				fin.rotateX(-Math.PI / 2);
				reliefs.push(fin);
			}
		};
		if (paving === "mosaic") {
			// Pearl, rings of waves (half rings, the lattice turned the other way)
			if (kind === "medallion") medallion();
			else {
				const turn = kind === "lattice" ? Math.PI : 0;
				for (const [cx, cz] of [[-frame / 2, -frame / 2], [frame / 2, frame / 2]]) {
					for (const r of [0.22, 0.4]) grooves.push(R(arcPoints(cx, cz, h * r, turn, turn + Math.PI, 12), w * 1.3));
				}
			}
			grooves.push(R([[-frame, -frame], [frame, -frame], [frame, frame], [-frame, frame], [-frame, -frame]], w * 0.7));
			return { tones: [STONE.pearl, STONE.pearlShade, STONE.pearl], pattern: "plaster", scale: 3, grooves, reliefs, groove: STONE.aquaDeep, relief: STONE.aqua };
		}
		if (paving === "slab") {
			// Pearl slabs, a running bond : a joint across, the joints of each half offset
			if (kind === "medallion") medallion();
			grooves.push(R([[-h, 0], [h, 0]]));
			const a = kind === "lattice" ? 0.18 : -0.22, b = kind === "lattice" ? -0.3 : 0.26;
			if (kind !== "medallion") {
				grooves.push(R([[a * s, -h], [a * s, 0]]));
				grooves.push(R([[b * s, 0], [b * s, h]]));
			}
			return { tones: [STONE.pearl, STONE.pearlShade, STONE.slabLight ?? "#ece6da"], pattern: "plaster", scale: 1.5, grooves, reliefs, groove: STONE.slabJoint ?? "#b8b4bc", relief: STONE.aqua };
		}
		// Cobbles : sandy (the streets by the sea), pearl (the plazas) ; a ring and a star in the medallion
		if (kind === "medallion") {
			grooves.push(R(arcPoints(0, 0, h * 0.62, 0, Math.PI * 2, 28), w * 1.2));
			for (let k = 0; k < 8; k++) {
				const a = (k * Math.PI) / 4;
				grooves.push(R([[0, 0], [Math.cos(a) * h * (k % 2 ? 0.34 : 0.55), Math.sin(a) * h * (k % 2 ? 0.34 : 0.55)]], w));
			}
		}
		const pebble = paving === "pebble";
		// (a look's own tones : "slabLight", "slabJoint", "pebbleLight", "cobbles" [3] in its "ancient" ; the Forges' basalt)
		return { tones: pebble ? [STONE.pearl, STONE.pearlShade, STONE.pebbleLight ?? "#efe9de"] : (STONE.cobbles ?? [STONE.sand, "#e8cc88", "#f2dca6"]), pattern: "cobble",
			scale: kind === "lattice" ? 2.2 : pebble ? 2.5 : 3, grooves, reliefs, groove: pebble ? STONE.aquaDeep : STONE.dirt, relief: STONE.aqua };
	};

	const flagstone = (parent, corners, kind = "ogee", { x = 0, z = 0, s = 1, seed: stoneSeed = 0, paving = "ancient" } = {}) => {
		const dice = S.random(1000 + stoneSeed * 31 + parseInt(corners.replace(/[^01]/g, "") || "0", 2) * 7 + kind.length);
		const c = [...corners].map(Number);
		const g = new THREE.Group();
		const h = s / 2 - 0.012;
		const blend = (lx, lz, cs = c) => {
			const u = (lx + h) / (2 * h), v = (lz + h) / (2 * h);
			return cs[0] * (1 - u) * (1 - v) + cs[1] * u * (1 - v) + cs[2] * u * v + cs[3] * (1 - u) * v;
		};
		// The worn threshold : 0.5 on the edges of the block, wavy inside it
		const p1 = dice() * 6, p2 = dice() * 6;
		const threshold = (lx, lz) => {
			const u = (lx + h) / (2 * h), v = (lz + h) / (2 * h);
			const inner = Math.sin(Math.PI * u) * Math.sin(Math.PI * v);
			return 0.5 + inner * (0.16 * Math.sin(lx * 9 + p1) * Math.cos(lz * 7 + p2) + 0.05 * Math.sin((lx - lz) * 23 + p1));
		};
		const kept = c.reduce((a, b) => a + b, 0);
		const wear = (4 - kept) / 4;
		const CORNER = [[-h, -h], [h, -h], [h, h], [-h, h]];
		const trace = (cs) => {
			const ks = cs.map((k, i) => (k ? CORNER[i] : null)).filter(Boolean);
			const ax = ks.reduce((a, p) => a + p[0], 0) / ks.length * 0.75, az = ks.reduce((a, p) => a + p[1], 0) / ks.length * 0.75;
			const out = [];
			for (let i = 0; i < 96; i++) {
				const a = (i / 96) * Math.PI * 2, dx = Math.cos(a), dz = Math.sin(a);
				let r = 0;
				for (let step = 0.006; r < 2 * s; r += step) {
					const px = ax + dx * (r + step), pz = az + dz * (r + step);
					if (Math.abs(px) > h || Math.abs(pz) > h || blend(px, pz, cs) < threshold(px, pz)) break;
				}
				out.push([ax + dx * r, az + dz * r]);
			}
			return out;
		};
		const pieces = [];
		if (kept === 4) pieces.push([[-h, -h], [h, -h], [h, h], [-h, h]]);
		else if (kept === 2 && c[0] === c[2]) { for (const i of [0, 1, 2, 3]) if (c[i]) pieces.push(trace(c.map((_, j) => (j === i ? 1 : 0)))); }
		else if (kept > 0) pieces.push(trace(c));
		const inStone = (px, pz) => pieces.some((o) => inside(o, px, pz));
		const clip = kept === 4 ? null : (px, pz) => inStone(px * 1.04, pz * 1.04);
		const face = surface(paving, s, kind, clip, dice);
		const stone = face.tones[Math.floor(dice() * face.tones.length)];
		const tone = toward(stone, STONE.dust, Math.min(0.5, 0.06 + wear * 0.55));
		for (const outline of pieces) if (outline.length > 2) slab(g, poly(outline), 0.06, tone, { pattern: face.pattern, scale: face.scale });
		const { grooves, reliefs } = face;
		if (wear > 0 && dice() < 0.6) {
			const a = dice() * Math.PI;
			grooves.push(ribbon([[-Math.cos(a) * h, -Math.sin(a) * h], [(dice() - 0.5) * 0.2, (dice() - 0.5) * 0.2], [Math.cos(a + 0.4) * h, Math.sin(a + 0.4) * h]], 0.022, clip ?? (() => true)));
		}
		const keptReliefs = reliefs.filter((r) => { r.computeBoundingBox(); const ctr = new THREE.Vector3(); r.boundingBox.getCenter(ctr); return !clip || clip(ctr.x, ctr.z); });
		if (pieces.length && grooves.length) {
			const carved = new THREE.Group();
			carved.add(plain(mesh(mergeGeometries(grooves), toward(face.groove, STONE.dirt, Math.min(0.7, 0.12 + wear * 0.7)), { flat: true })));
			if (keptReliefs.length) {
				const r = plain(mesh(mergeGeometries(keptReliefs), toward(face.relief, STONE.dust, Math.min(0.6, 0.08 + wear * 0.6)), { steps: 3 }));
				r.position.y = 0.004;
				carved.add(r);
			}
			carved.traverse((m) => { m.userData.noShadow = true; });
			add(g, carved, 0, 0.062, 0);
		}
		// Along the cut : sand half over the stone, a stain of dirt ; past it, a fragment or a tuft
		for (const outline of kept === 4 ? [] : pieces) {
			for (let i = 0; i < outline.length; i += 12) {
				const [px, pz] = outline[i];
				if (Math.abs(px) > h - 0.06 || Math.abs(pz) > h - 0.06) continue;
				flat(g, ellipse(px * 1.03, pz * 1.03, 0.04 + dice() * 0.05, 0.03 + dice() * 0.04, 0.35, 10), mat(dice() < 0.55 ? STONE.sand : STONE.earth, { pattern: "dirt", scale: 1.5 }), 0.07 + dice() * 0.002);
				if (dice() < 0.15) flat(g, ellipse(px * 0.8, pz * 0.8, 0.04 + dice() * 0.04, 0.03 + dice() * 0.03, 0.4, 10), mat(STONE.dirt, { flat: true }), 0.069);
			}
		}
		if (kept < 4 && dice() < 0.45) {
			for (let i = 0; i < 1; i++) {
				const px = (dice() - 0.5) * 2 * h * 0.7, pz = (dice() - 0.5) * 2 * h * 0.7;
				if (inStone(px, pz)) continue;
				if (dice() < 0.5) {
					const f = add(g, S.box(0.12 + dice() * 0.12, 0.05, 0.1 + dice() * 0.1, toward(STONE.top, STONE.dust, 0.5 + dice() * 0.2), 0.1, { steps: 3 }), px, 0.02, pz);
					f.rotation.y = dice() * 3;
				} else tufts(g, px, pz, 0.35 + dice() * 0.2);
			}
		}
		add(parent, g, x, 0, z);
		return g;
	};

	// ---------------------------------------------------------------- the leftovers of their buildings
	const fish = (parent, x, y, z, s = 1, color = STONE.gold, turn = 0) => {
		const g = new THREE.Group();
		const body = mesh(new THREE.TorusGeometry(0.32 * s, 0.085 * s, 8, 14, Math.PI * 0.72), color, { steps: 3 });
		body.rotation.z = Math.PI * 0.14;
		g.add(body);
		const at = (a) => [Math.cos(a) * 0.32 * s, Math.sin(a) * 0.32 * s];
		const [hx, hy] = at(Math.PI * 0.14);
		add(g, S.blob(0.11 * s, 0.1 * s, 0.09 * s, color), hx, hy, 0);
		const [tx, ty] = at(Math.PI * 0.86);
		for (const k of [-1, 1]) {
			const fin = mesh(new THREE.ConeGeometry(0.09 * s, 0.32 * s, 4), STONE.aqua, { facets: true });
			fin.scale.z = 0.3;
			fin.rotation.z = Math.PI * 0.62 + k * 0.5;
			add(g, fin, tx - 0.08 * s, ty - 0.06 * s, 0);
		}
		const dorsal = mesh(new THREE.ConeGeometry(0.06 * s, 0.22 * s, 4), STONE.aqua, { facets: true });
		dorsal.scale.z = 0.3;
		dorsal.rotation.z = 0.15;
		add(g, dorsal, 0.02 * s, 0.38 * s, 0);
		g.rotation.y = turn;
		return add(parent, g, x, y, z);
	};
	const rubble = (parent, x, z, r = 0.12, color = STONE.pearlShade) => {
		const c = S.clump(r, color, rand, 0);
		c.scale.set(1.2, 0.6, 1);
		c.rotation.y = rand() * 6;
		return add(parent, c, x, r * 0.3, z);
	};
	// A fin arch (3 blocks wide, its feet at x = -1 and 1 ; the way under it open) : one side snapped, its piece fallen
	const arch = (parent) => {
		const g = new THREE.Group();
		const span = 2.0, sy = 0.78;
		const full = mesh(new THREE.TorusGeometry(span / 2, 0.15, 8, 24, Math.PI * 0.62), STONE.pearl, { steps: 3 });
		full.scale.y = sy;
		full.rotation.z = Math.PI * 0.38;
		g.add(full);
		const band = mesh(new THREE.TorusGeometry(span / 2 - 0.1, 0.05, 6, 24, Math.PI * 0.62), STONE.aqua, { steps: 3 });
		band.scale.y = sy;
		band.rotation.z = Math.PI * 0.38;
		band.position.z = 0.1;
		g.add(band);
		const stump = mesh(new THREE.TorusGeometry(span / 2, 0.15, 8, 8, Math.PI * 0.2), STONE.pearl, { steps: 3 });
		stump.scale.y = sy;
		g.add(stump);
		for (let i = 4; i < 10; i++) {
			const a = (i / 10) * Math.PI;
			const nx = Math.cos(a), ny = Math.sin(a) * sy;
			const len = 0.36 - Math.abs(i - 6) * 0.04;
			const f = mesh(new THREE.ConeGeometry(0.07, len, 4), i % 2 ? STONE.aqua : STONE.pearlShade, { facets: true });
			f.scale.z = 0.35;
			f.rotation.z = Math.atan2(ny, nx) - Math.PI / 2 + 0.3;
			add(g, f, nx * (span / 2 + 0.16), ny * (span / 2 + 0.16) / sy * sy, -0.03);
		}
		for (const k of [-1, 1]) {
			add(g, mesh(new THREE.CylinderGeometry(0.22, 0.28, 0.3, 10), STONE.pearlShade, { steps: 3 }), k * span / 2, 0.15, 0);
			add(g, mesh(new THREE.TorusGeometry(0.23, 0.03, 4, 16), STONE.gold, { steps: 3 }), k * span / 2, 0.3, 0).rotation.x = Math.PI / 2;
		}
		// The fallen piece, its spines in the grass
		const piece = mesh(new THREE.TorusGeometry(span / 2, 0.14, 8, 10, Math.PI * 0.18), STONE.pearlShade, { steps: 3 });
		piece.rotation.set(-Math.PI / 2, 0, 0.4);
		add(g, piece, 0.2, 0.12, 0.22);
		rubble(g, 1.25, 0.2, 0.13);
		rubble(g, 0.85, 0.32, 0.09);
		return add(parent, g, 0, 0, 0);
	};
	// A fallen shrine (3 blocks wide, 1 deep) : a round platform of pearl, two broken aqua pillars and a whole one, the
	// shell of its dome cracked open on the ground
	const shrine = (parent) => {
		const g = new THREE.Group();
		add(g, mesh(new THREE.CylinderGeometry(1.25, 1.35, 0.18, 32), STONE.pearl, { steps: 3 }), 0, 0.09, -0.05).scale.z = 0.38;
		add(g, mesh(new THREE.TorusGeometry(1.28, 0.035, 4, 40), STONE.gold, { steps: 3 }), 0, 0.18, -0.05).rotation.x = Math.PI / 2;
		g.children[g.children.length - 1].scale.y = 0.38;
		for (const [px, h] of [[-0.95, 0.9], [-0.35, 0.35], [0.4, 1.25], [0.95, 0.5]]) {
			add(g, mesh(new THREE.CylinderGeometry(0.08, 0.1, h, 10), px > 0.3 && h > 1 ? STONE.aqua : STONE.pearl, { steps: 3 }), px, 0.18 + h / 2, -0.1);
			if (h > 1) add(g, mesh(new THREE.CylinderGeometry(0.13, 0.09, 0.08, 10), STONE.gold, { steps: 3 }), px, 0.22 + h, -0.1);
			else add(g, S.clump(0.1, STONE.pearlShade, rand, 0), px, 0.18 + h, -0.1).scale.y = 0.6;
		}
		// The dome, cracked open, its ribs of two tones, leaning on the platform
		const shell = new THREE.Group();
		for (let i = 0; i < 8; i++) {
			const seg = mesh(new THREE.SphereGeometry(0.55, 3, 8, (i / 14) * Math.PI * 2, (Math.PI * 2) / 14, 0, Math.PI / 2), i % 2 ? STONE.dome : STONE.rib, { steps: 3, side: THREE.DoubleSide });
			shell.add(seg);
		}
		shell.scale.y = 0.75;
		shell.rotation.set(0.9, 0.4, 0.5);
		add(g, shell, -0.25, 0.3, 0.1);
		fish(g, 0.0, 0.3, 0.25, 0.55, STONE.gold, -0.4).rotation.z = 1.3;
		rubble(g, 1.2, 0.3, 0.12);
		rubble(g, -1.25, 0.28, 0.1);
		return add(parent, g, 0, 0, 0);
	};
	// A dry basin (2 blocks wide, its middle at x = 0) and its leaping fish on a plinth
	const basin = (parent) => {
		const g = new THREE.Group();
		add(g, mesh(new THREE.CylinderGeometry(0.78, 0.84, 0.24, 28), STONE.pearl, { steps: 3 }), 0, 0.12, 0).scale.z = 0.6;
		add(g, mesh(new THREE.TorusGeometry(0.78, 0.04, 4, 32), STONE.gold, { steps: 3 }), 0, 0.24, 0).rotation.x = Math.PI / 2;
		g.children[g.children.length - 1].scale.y = 0.6;
		const bed = plain(mesh(new THREE.CircleGeometry(0.66, 28), toward(STONE.earth, STONE.water, 0.25), { pattern: "dirt", scale: 1.5 }));
		bed.rotation.x = -Math.PI / 2;
		bed.scale.y = 0.6;
		add(g, bed, 0, 0.245, 0);
		add(g, mesh(new THREE.CylinderGeometry(0.12, 0.16, 0.4, 10), STONE.pearlShade, { steps: 3 }), 0, 0.44, -0.05);
		fish(g, 0, 0.72, -0.05, 0.8, STONE.pearl, 0.3);
		rubble(g, 0.45, 0.1, 0.1, STONE.pearl);
		tufts(g, -0.4, 0.1, 0.4);
		return add(parent, g, 0, 0, 0);
	};
	// A column of pearl (1 block), an aqua band, a gold ring ; broken : snapped, its drum fallen at its foot
	const column = (parent, broken) => {
		const g = new THREE.Group();
		add(g, mesh(new THREE.CylinderGeometry(0.3, 0.34, 0.14, 12), STONE.pearlShade, { steps: 3 }), 0, 0.07, -0.05);
		const tall = broken ? 0.7 : 1.3;
		add(g, mesh(new THREE.CylinderGeometry(0.17, 0.2, tall, 12), STONE.pearl, { facets: true }), 0, 0.14 + tall / 2, -0.05);
		add(g, mesh(new THREE.CylinderGeometry(0.205, 0.205, 0.08, 12), STONE.aqua, { steps: 3 }), 0, 0.42, -0.05);
		if (!broken) {
			add(g, mesh(new THREE.CylinderGeometry(0.28, 0.2, 0.12, 12), STONE.gold, { steps: 3 }), 0, 0.14 + tall + 0.06, -0.05);
			add(g, mesh(new THREE.CylinderGeometry(0.3, 0.3, 0.08, 12), STONE.pearl, { steps: 3 }), 0, 0.14 + tall + 0.15, -0.05);
		} else {
			const top = S.clump(0.16, STONE.pearl, rand, 0);
			top.scale.set(1.1, 0.6, 1);
			add(g, top, 0, 0.14 + tall + 0.02, -0.05);
			const drum = mesh(new THREE.CylinderGeometry(0.17, 0.17, 0.42, 12), STONE.pearlShade, { facets: true });
			drum.rotation.set(0, 0, Math.PI / 2);
			add(g, drum, 0.18, 0.17, 0.3).rotation.y = 0.5;
		}
		return add(parent, g, 0, 0, 0);
	};

	return { flagstone, arch, shrine, basin, column, fish, rubble, tufts, carving, ribbon, toward };
}
