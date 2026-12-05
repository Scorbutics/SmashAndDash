#include "Borders.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <tuple>
#include "../Generation/Noise.h"
#include "Base/IO/Assets.h"

namespace {
	using worldgen::Block;
	constexpr double Pi = 3.14159265358979323846;
	constexpr double Quarter = Pi / 2.;
	// How far the lines wave (blocks ; the rays : radians)
	constexpr double ValleyWave = 24.;
	constexpr double OuterWave = 40.;
	constexpr double RayWave = 0.12;
	// The shapes tried (blocks), the rotations tried
	constexpr std::array<int, 4> Valleys = { 170, 190, 210, 230 };
	constexpr std::array<int, 3> Outers = { 540, 600, 660 };
	constexpr int Rotations = 48;
	// The grid the shares of land are counted on (blocks)
	constexpr int Sample = 12;
	// What makes a world good : the land (percents) of the valley, of the three lands that are not the Marees, of the Marees
	constexpr int ValleyLand = 60;
	constexpr int LandShare = 30;
	constexpr int MareesShare = 10;
	// The stones of a crossing : this far from the line of its border ; the ground looked at on each bank
	constexpr int Bank = borders::Paper / 2 + 3;
	// The villages are kept this far from the paper (blocks, beyond their own size)
	constexpr int VillageMargin = 6;

	// -1 .. 1, smooth along a circle (an angle) : the same value at a and a + 2 pi
	double Circular(const double angle, const double turns, const std::int64_t salt) {
		return 2. * worldgen::ValueNoise(std::cos(angle) * turns, std::sin(angle) * turns, salt) - 1.;
	}

	double Wrap(double a) {
		a = std::fmod(a, 2. * Pi);
		return a < 0. ? a + 2. * Pi : a;
	}

	// -pi .. pi
	double Signed(const double a) {
		const auto w = Wrap(a);
		return w > Pi ? w - 2. * Pi : w;
	}

	bool Dry(worldgen::Infinite& world, const int x, const int y) {
		return world.ocean(x, y) == worldgen::Sea::None && world.height(x, y) >= 0.40;
	}
}

namespace {
	// 1 in the middle half, 0 out of -1 .. 1, smooth between
	double Flat(const double t) {
		const auto a = std::abs(t);
		if (a >= 1.) {
			return 0.;
		}
		if (a <= 0.5) {
			return 1.;
		}
		const auto s = (1. - a) / 0.5;
		return s * s * (3. - 2. * s);
	}
}

double borders::Borders::valleyAt(const double angle) const {
	auto r = m_plan.valley + ValleyWave * Circular(angle, 2.5, m_seed + 3100);
	for (const auto& b : m_plan.bends) {
		r += b.line == 0 ? b.amount * Flat(Signed(angle - b.at) / b.width) : 0.;
	}
	return r;
}

double borders::Borders::outerAt(const double angle) const {
	auto r = m_plan.outer + OuterWave * Circular(angle, 3.5, m_seed + 3101);
	for (const auto& b : m_plan.bends) {
		r += b.line == 1 ? b.amount * Flat(Signed(angle - b.at) / b.width) : 0.;
	}
	return r;
}

double borders::Borders::rayAt(const int k, const double radius) const {
	auto a = m_plan.rotation + k * Quarter + RayWave * (2. * worldgen::ValueNoise(radius / 110., k * 7.31, m_seed + 3110) - 1.);
	for (const auto& b : m_plan.bends) {
		a += b.line == 2 + k ? b.amount * Flat((radius - b.at) / b.width) : 0.;
	}
	return a;
}

int borders::Borders::bend() {
	m_plan.bends.clear();
	constexpr auto Half = Paper / 2.;
	constexpr auto Spread = 1.7;
	const auto touching = [this](const Near& v, const bool push) {
		const auto keep = v.size + Half + VillageMargin;
		auto touches = false;
		for (const auto line : { 0, 1 }) {
			const auto edge = line == 0 ? valleyAt(v.a) : outerAt(v.a);
			const auto d = v.r - edge;
			if (std::abs(d) < keep) {
				touches = true;
				if (push) {
					m_plan.bends.push_back({ line, v.a, keep * Spread / std::max(edge, 1.), (d > 0. ? -1. : 1.) * (keep - std::abs(d) + 1.) });
				}
			}
		}
		if (v.r > valleyAt(v.a) && v.r < outerAt(v.a)) {
			for (auto k = 0; k < Lands; k++) {
				const auto d = Signed(v.a - rayAt(k, v.r));
				const auto across = v.r * std::sin(d);
				if (std::abs(d) < Quarter && std::abs(across) < keep) {
					touches = true;
					if (push) {
						m_plan.bends.push_back({ 2 + k, v.r, keep * Spread, (d > 0. ? -1. : 1.) * (keep - std::abs(across) + 1.) / v.r });
					}
				}
			}
		}
		return touches;
	};
	for (auto pass = 0; pass < 6; pass++) {
		auto changed = false;
		for (const auto& v : m_villages) {
			// (The village of the start : the middle of the valley)
			if (v.r > 1. && touching(v, true)) {
				changed = true;
			}
		}
		if (!changed) {
			break;
		}
	}
	auto cut = 0;
	for (const auto& v : m_villages) {
		cut += v.r > 1. && touching(v, false) ? 1 : 0;
	}
	// (Bent too far : the valley too small, the lands too thin)
	for (auto n = 0; n < 64; n++) {
		const auto a = n * 2. * Pi / 64.;
		if (valleyAt(a) < 110. || outerAt(a) - valleyAt(a) < 220.) {
			cut += 100;
			break;
		}
	}
	return cut;
}

namespace {
	// The frame of an island : "u" along its way (across the radius), "t" across it (along the radius, < 0 : toward the valley)
	std::pair<double, double> IslandFrame(const borders::Crossing& c, const double x, const double y) {
		const auto dx = x - (c.at.first + 0.5), dy = y - (c.at.second + 0.5);
		return { -dx * std::sin(c.param) + dy * std::cos(c.param), dx * std::cos(c.param) + dy * std::sin(c.param) };
	}
}

bool borders::Borders::insideValley(const double x, const double y) const {
	const auto dx = x - m_plan.start.first, dy = y - m_plan.start.second;
	return std::hypot(dx, dy) < valleyAt(std::atan2(dy, dx));
}

borders::Land borders::Borders::landAt(const int x, const int y) const {
	// (An island of the second ring : its patch of paper)
	for (const auto& c : m_plan.crossings) {
		if (c.line == Island) {
			const auto [u, t] = IslandFrame(c, x, y);
			if (std::abs(t) < Paper / 2. && std::abs(u) < IslandWide) {
				return Land::Paper;
			}
		}
	}
	const auto dx = static_cast<double>(x - m_plan.start.first), dy = static_cast<double>(y - m_plan.start.second);
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	constexpr auto Half = Paper / 2.;
	const auto v = r - valleyAt(a);
	if (std::abs(v) < Half) {
		return Land::Paper;
	}
	if (v < 0.) {
		return Land::Valley;
	}
	const auto o = r - outerAt(a);
	if (std::abs(o) < Half) {
		return Land::Paper;
	}
	if (o > 0.) {
		return Land::Beyond;
	}
	auto sector = 0;
	auto least = 10.;
	for (auto k = 0; k < Lands; k++) {
		const auto d = Signed(a - rayAt(k, r));
		if (std::abs(d) < Quarter && r * std::abs(std::sin(d)) < Half) {
			return Land::Paper;
		}
		const auto after = Wrap(d);
		if (after < least) {
			least = after;
			sector = k;
		}
	}
	return Around[static_cast<std::size_t>(sector)];
}

double borders::Borders::paperAt(const double x, const double y, const bool crossings) const {
	// (The blocks are named by their corner : landAt(x, y) looks at the corner, so does this)
	const auto dx = x - m_plan.start.first, dy = y - m_plan.start.second;
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	constexpr auto Half = Paper / 2.;
	const auto v = r - valleyAt(a);
	auto in = Half - std::abs(v);
	if (v > 0.) {
		const auto o = r - outerAt(a);
		in = std::max(in, Half - std::abs(o));
		if (o < 0.) {
			for (auto k = 0; k < Lands; k++) {
				const auto d = Signed(a - rayAt(k, r));
				if (std::abs(d) < Quarter) {
					in = std::max(in, Half - r * std::abs(std::sin(d)));
				}
			}
		}
	}
	for (const auto& c : m_plan.crossings) {
		if (c.line == Island) {
			const auto [u, t] = IslandFrame(c, x, y);
			in = std::max(in, std::min(Half - std::abs(t), IslandWide - std::abs(u)));
		}
	}
	if (in > 0. && crossings) {
		const auto bx = static_cast<int>(std::floor(x)), by = static_cast<int>(std::floor(y));
		if (crossingAt(bx, by) >= 0) {
			return -1.;
		}
	}
	return in;
}

std::pair<double, double> borders::Borders::crossingFrame(const int k, const double x, const double y) const {
	const auto& c = m_plan.crossings[static_cast<std::size_t>(k)];
	if (c.line == Island) {
		return IslandFrame(c, x, y);
	}
	const auto dx = x - m_plan.start.first, dy = y - m_plan.start.second;
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	if (c.line < 2) {
		const auto edge = c.line == 0 ? valleyAt(c.param) : outerAt(c.param);
		return { edge * Signed(a - c.param), r - (c.line == 0 ? valleyAt(a) : outerAt(a)) };
	}
	// (Of the side of its ray only : across the start from it, the sine of the angle is near 0 too, and it was found there as well)
	const auto from = Signed(a - rayAt(c.line - 2, r));
	return { r - c.param, std::abs(from) < Quarter ? r * std::sin(from) : r * (from < 0. ? -2. : 2.) };
}

borders::EtudePart borders::Borders::etudePart(const int k, const int x, const int y) const {
	const auto wx = x + 0.5, wy = y + 0.5;
	const auto [u, t] = crossingFrame(k, wx, wy);
	constexpr auto Half = Paper / 2.;
	// (A bank lower than the way, the rim of its terrace : never climbed)
	if (std::abs(u) <= CrossingWidth / 2. && std::abs(t) >= Half && std::abs(t) < Half + EtudeLanding && landAt(x, y) != Land::Paper) {
		return EtudePart::Landing;
	}
	// (Its band all of it : a block of land inside it too, an island the edge of the paper left there)
	const auto inside = std::abs(u) <= CrossingWidth / 2. + 0.5 && std::abs(t) < Half;
	if (inside || (crossingAt(x, y) == k && paperAt(wx, wy, false) >= -0.5)) {
		return EtudePart::Band;
	}
	return EtudePart::Out;
}

namespace {
	// The way through the basin, the ravine of the Racines : a band about 3 blocks wide that wanders across
	bool Path(const double u, const double t) {
		return std::abs(u - 1.1 * std::sin(t * 0.6)) < 1.5;
	}

	// A block of the band of an Etude, out of its crest, on the side of the land "land"
	borders::EtudeCell EtudeSide(const borders::Etude etude, const borders::Land land, const double u, const double t, const borders::EtudeState& s) {
		const auto racines = land == borders::Land::Racines;
		switch (etude) {
		case borders::Etude::Dam:
			// The Racines : their lilies, the basin high and in spring ; the Marees : their bed, low (the one of the Racines high) and in summer
			if (racines) {
				return (s.done || (s.lever && s.season == 0)) && Path(u, t) ? borders::EtudeCell::Lily : s.lever || s.done ? borders::EtudeCell::Water : borders::EtudeCell::Rocks;
			}
			return s.done || (s.lever && s.season == 1) ? borders::EtudeCell::Bed : borders::EtudeCell::Water;
		case borders::Etude::Kiln:
			// The Racines : a ravine, the vines grown across it in spring (the kiln lit burns them) ; the Forges : a thicket, burnt by the kiln lit
			// (painted winter on the crest to light it)
			if (racines) {
				return (s.done || (s.season == 0 && !s.lever)) && Path(u, t) ? borders::EtudeCell::Vines : borders::EtudeCell::Ravine;
			}
			return s.done || s.lever ? borders::EtudeCell::Ashes : borders::EtudeCell::Thicket;
		case borders::Etude::Gallery:
			// The Pinceaux : the water of the gallery, the leaves of the autumn a raft along the way ; the Marees : drained in summer, its bed,
			// its canvases standing off the way
			if (land == borders::Land::Pinceaux) {
				return (s.done || s.season == 2) && Path(u, t) ? borders::EtudeCell::Raft : borders::EtudeCell::Water;
			}
			if (!(s.done || s.season == 1)) {
				return borders::EtudeCell::Water;
			}
			return Path(u, t) || (static_cast<int>(std::floor(u)) + static_cast<int>(std::floor(t))) % 2 != 0 ? borders::EtudeCell::Bed : borders::EtudeCell::Canvas;
		case borders::Etude::Herbarium:
			// The Racines : a ravine, its vines grown across in spring ; the Pinceaux : water, the raft of the leaves of the autumn
			if (land == borders::Land::Racines) {
				return (s.done || s.season == 0) && Path(u, t) ? borders::EtudeCell::Vines : borders::EtudeCell::Ravine;
			}
			return (s.done || s.season == 2) && Path(u, t) ? borders::EtudeCell::Raft : borders::EtudeCell::Water;
		case borders::Etude::Amphora:
			// The Forges : a chasm, its ice in winter along the way ; the Marees : water, drained in summer
			if (land == borders::Land::Forges) {
				return (s.done || s.season == 3) && Path(u, t) ? borders::EtudeCell::Ice : borders::EtudeCell::Chasm;
			}
			return s.done || s.season == 1 ? borders::EtudeCell::Bed : borders::EtudeCell::Water;
		case borders::Etude::Cave:
			// (Its rock all over the band, its mouths : etudeCell)
			return borders::EtudeCell::Rock;
		case borders::Etude::None:
			break;
		}
		return borders::EtudeCell::Out;
	}
}

borders::EtudeCell borders::Borders::etudeCell(const int k, const int x, const int y, const EtudeState& state) const {
	const auto part = etudePart(k, x, y);
	if (part == EtudePart::Out) {
		return EtudeCell::Out;
	}
	const auto& crossing = m_plan.crossings[static_cast<std::size_t>(k)];
	const auto [u, t] = crossingFrame(k, x + 0.5, y + 0.5);
	const auto land = t < 0. ? crossing.a : crossing.b;
	if (EtudeOf(crossing) == Etude::Cave) {
		// The haunted cave : a rock face across the way, a mouth in it on each side ; before the one of the Forges a chasm (its ice in winter),
		// over the one of the Pinceaux a curtain of dead leaves (fallen in autumn) ; crossed once : open for good
		constexpr auto Half = Paper / 2.;
		if (part == EtudePart::Landing) {
			return land != Land::Forges ? EtudeCell::CaveFloor : state.done || state.season == 3 ? EtudeCell::Ice : EtudeCell::Chasm;
		}
		if (std::abs(u) <= 1.5 && std::abs(t) >= Half - 1.5) {
			return land == Land::Forges || state.done || state.season == 2 ? EtudeCell::Mouth : EtudeCell::Curtain;
		}
		return EtudeCell::Rock;
	}
	if (part == EtudePart::Landing) {
		return EtudeCell::Deck;
	}
	// The crest across the middle ; each land its side
	// (Ways about 3 blocks wide : a way of 1 or 2 between two waters, the trainer brushes the water all along, the surf stops it)
	if (std::abs(t) < 1.25) {
		return EtudeCell::Deck;
	}
	// (The dam : its wall on the side of the Marees, below its crest, but for its sluice where the way goes through)
	if (EtudeOf(crossing) == Etude::Dam && land == Land::Marees && std::abs(t) < 2.25 && !Path(u, t)) {
		return EtudeCell::DamWall;
	}
	return EtudeSide(EtudeOf(crossing), land, u, t, state);
}

worldgen::Block borders::Borders::etudeSpot(const int k, const double u, const double t) const {
	const auto& at = m_plan.crossings[static_cast<std::size_t>(k)].at;
	auto best = at;
	auto far = 1e9;
	constexpr auto Reach = Paper / 2 + 6;
	for (auto y = at.second - Reach; y <= at.second + Reach; y++) {
		for (auto x = at.first - Reach; x <= at.first + Reach; x++) {
			const auto [bu, bt] = crossingFrame(k, x + 0.5, y + 0.5);
			const auto d = (bu - u) * (bu - u) + (bt - t) * (bt - t);
			if (d < far) {
				far = d;
				best = { x, y };
			}
		}
	}
	return best;
}

bool borders::Borders::addIslands(worldgen::Infinite& world) {
	for (const auto& c : m_plan.crossings) {
		if (c.line == Island) {
			return false;
		}
	}
	const auto [sx, sy] = m_plan.start;
	const auto pairs = std::array<std::pair<Land, Land>, 2>{ std::pair{ Land::Racines, Land::Pinceaux }, std::pair{ Land::Marees, Land::Forges } };
	auto added = false;
	for (const auto& [first, second] : pairs) {
		// Past the way out of the first land (its outer crossing ; none or no room there : of the second one), near its angle, the nearest place
		// whose banks are dry (what is walked on : its landings, its banks, its stones ; its band is drawn again all over, its paper a wall)
		auto found = std::optional<Crossing>{};
		for (const auto land : { first, second }) {
			const auto out = std::find_if(m_plan.crossings.begin(), m_plan.crossings.end(), [land = land](const Crossing& c) { return c.line == 1 && c.a == land; });
			if (out == m_plan.crossings.end() || found) {
				continue;
			}
			const auto a0 = out->param;
			for (auto r = outerAt(a0) + Paper + 24.; r < outerAt(a0) + 400. && !found; r += 8.) {
				for (const auto da : { 0., 0.06, -0.06, 0.12, -0.12, 0.2, -0.2, 0.3, -0.3 }) {
					const auto a = a0 + da;
					const auto cx = sx + static_cast<int>(std::lround(r * std::cos(a))), cy = sy + static_cast<int>(std::lround(r * std::sin(a)));
					const auto point = [&](const double u, const double t) {
						return Block{ cx + static_cast<int>(std::lround(t * std::cos(a) - u * std::sin(a))), cy + static_cast<int>(std::lround(t * std::sin(a) + u * std::cos(a))) };
					};
					// (Past the paper of the outer edge, all of it)
					if (r - outerAt(a) < Paper + 12.) {
						continue;
					}
					auto dry = true;
					for (const auto side : { -1., 1. }) {
						for (auto t = Paper / 2.; t <= Bank + 2. && dry; t += 2.) {
							for (auto u = -CrossingWidth / 2. - 2.; u <= CrossingWidth / 2. + 2. && dry; u += 2.) {
								const auto b = point(u, side * t);
								dry = Dry(world, b.first, b.second);
							}
						}
					}
					if (!dry) {
						continue;
					}
					const auto aside = CrossingWidth / 2. + 1.5;
					found = Crossing{ first, second, { cx, cy }, point(aside, -static_cast<double>(Bank)), point(aside, static_cast<double>(Bank)),
						(1 << TintOf[static_cast<std::size_t>(first)]) | (1 << TintOf[static_cast<std::size_t>(second)]), false, Island, a };
					break;
				}
			}
		}
		if (found) {
			m_plan.crossings.push_back(*found);
			added = true;
		}
	}
	return added;
}

std::optional<worldgen::Block> borders::Borders::blankIsland(const int sx, const int sy) const {
	constexpr auto RegionSide = 320;
	// (A region of the square, a place in it, from the seed ; only in the Beyond, its disc away from the outer edge and its paper)
	const auto n = static_cast<int>(worldgen::H01(sx, sy, m_seed + 4410) * BlankSquare * BlankSquare);
	const auto rx = sx * BlankSquare + n % BlankSquare, ry = sy * BlankSquare + n / BlankSquare;
	const auto x = rx * RegionSide + 64 + static_cast<int>(worldgen::H01(rx, ry, m_seed + 4411) * (RegionSide - 128));
	const auto y = ry * RegionSide + 64 + static_cast<int>(worldgen::H01(rx, ry, m_seed + 4412) * (RegionSide - 128));
	if (landAt(x, y) != Land::Beyond || paperAt(x + 0.5, y + 0.5, false) > -(BlankRadius + Paper)) {
		return std::nullopt;
	}
	return worldgen::Block{ x, y };
}

bool borders::Borders::blankAt(const int x, const int y) const {
	constexpr auto Side = 320 * BlankSquare;
	const auto sx = worldgen::FloorDiv(x, Side), sy = worldgen::FloorDiv(y, Side);
	for (auto j = sy - 1; j <= sy + 1; j++) {
		for (auto i = sx - 1; i <= sx + 1; i++) {
			if (const auto c = blankIsland(i, j); c && (c->first - x) * (c->first - x) + (c->second - y) * (c->second - y) <= BlankRadius * BlankRadius) {
				return true;
			}
		}
	}
	return false;
}

bool borders::Borders::inCrossing(const Crossing& c, const int x, const int y) const {
	// (Far from its middle : not in it, whatever the shape of its border. Asked for each block of the paper of a chunk as it
	// comes, many times : the angles and the waves below cost a phone)
	constexpr auto Reach = 64;
	if (std::abs(x - c.at.first) > Reach || std::abs(y - c.at.second) > Reach) {
		return false;
	}
	if (c.line == Island) {
		const auto [u, t] = IslandFrame(c, x, y);
		return std::abs(u) <= CrossingWidth / 2. + 0.5 && std::abs(t) <= Paper / 2.;
	}
	const auto dx = static_cast<double>(x - m_plan.start.first), dy = static_cast<double>(y - m_plan.start.second);
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	constexpr auto Half = Paper / 2.;
	constexpr auto Wide = CrossingWidth / 2. + 0.5;
	if (c.line < 2) {
		const auto edge = c.line == 0 ? valleyAt(c.param) : outerAt(c.param);
		const auto along = edge * Signed(a - c.param);
		const auto across = r - (c.line == 0 ? valleyAt(a) : outerAt(a));
		return std::abs(along) <= Wide && std::abs(across) <= Half;
	}
	const auto d = Signed(a - rayAt(c.line - 2, r));
	return std::abs(r - c.param) <= Wide && std::abs(d) < Quarter && r * std::abs(std::sin(d)) <= Half;
}

int borders::Borders::crossingAt(const int x, const int y) const {
	if (landAt(x, y) != Land::Paper) {
		return -1;
	}
	for (auto k = 0u; k < m_plan.crossings.size(); k++) {
		if (inCrossing(m_plan.crossings[k], x, y)) {
			return static_cast<int>(k);
		}
	}
	return -1;
}

bool borders::Borders::mayStand(const int x, const int y, const int tints) const {
	const auto c = crossingAt(x, y);
	if (c >= 0) {
		const auto need = m_plan.crossings[static_cast<std::size_t>(c)].tints;
		return (tints & need) == need;
	}
	return landAt(x, y) != Land::Paper;
}

void borders::Borders::choose(worldgen::Infinite& world) {
	struct Point {
		double r, a, valleyWave, outerWave;
		std::array<double, Lands> rays;
		bool dry;
	};
	const auto reach = Outers.back() + static_cast<int>(OuterWave) + Sample;
	auto points = std::vector<Point>{};
	for (auto y = -reach; y <= reach; y += Sample) {
		for (auto x = -reach; x <= reach; x += Sample) {
			const auto r = std::sqrt(static_cast<double>(x * x + y * y));
			if (r > reach) {
				continue;
			}
			auto p = Point{ r, std::atan2(static_cast<double>(y), static_cast<double>(x)), 0., 0., {}, Dry(world, m_plan.start.first + x, m_plan.start.second + y) };
			p.valleyWave = ValleyWave * Circular(p.a, 2.5, m_seed + 3100);
			p.outerWave = OuterWave * Circular(p.a, 3.5, m_seed + 3101);
			for (auto k = 0; k < Lands; k++) {
				p.rays[static_cast<std::size_t>(k)] = k * Quarter + RayWave * (2. * worldgen::ValueNoise(r / 110., k * 7.31, m_seed + 3110) - 1.);
			}
			points.push_back(p);
		}
	}
	// The villages around : their middle, their size (their farthest block)
	auto& villages = m_villages;
	villages.clear();
	const auto ci = worldgen::FloorDiv(m_plan.start.first, worldgen::VillageCell), cj = worldgen::FloorDiv(m_plan.start.second, worldgen::VillageCell);
	const auto cells = reach / worldgen::VillageCell + 2;
	for (auto j = cj - cells; j <= cj + cells; j++) {
		for (auto i = ci - cells; i <= ci + cells; i++) {
			const auto* v = world.village(i, j);
			if (v == nullptr) {
				continue;
			}
			const auto [vx, vy] = v->v.center;
			auto size = 0.;
			for (const auto* set : { &v->v.footprint, &v->v.cells }) {
				for (const auto& [x, y] : *set) {
					size = std::max(size, std::hypot(x - vx, y - vy));
				}
			}
			const auto dx = static_cast<double>(vx - m_plan.start.first), dy = static_cast<double>(vy - m_plan.start.second);
			villages.push_back({ std::hypot(dx, dy), std::atan2(dy, dx), size, v->v.center, { i, j } });
		}
	}

	struct Tried {
		double score;
		int valley, outer, turn;
		std::array<int, Lands> land;
		int valleyLand;
	};
	auto tried = std::vector<Tried>{};
	for (const auto valley : Valleys) {
		for (const auto outer : Outers) {
			for (auto turn = 0; turn < Rotations; turn++) {
				const auto rotation = turn * 2. * Pi / Rotations;
				auto dry = std::array<int, Lands + 1>{}, all = std::array<int, Lands + 1>{};
				for (const auto& p : points) {
					if (p.r < valley + p.valleyWave) {
						all[Lands]++;
						dry[Lands] += p.dry ? 1 : 0;
					} else if (p.r < outer + p.outerWave) {
						auto sector = 0;
						auto least = 10.;
						for (auto k = 0; k < Lands; k++) {
							const auto after = Wrap(p.a - rotation - p.rays[static_cast<std::size_t>(k)]);
							if (after < least) {
								least = after;
								sector = k;
							}
						}
						all[static_cast<std::size_t>(sector)]++;
						dry[static_cast<std::size_t>(sector)] += p.dry ? 1 : 0;
					}
				}
				const auto share = [&](const int s) { return all[static_cast<std::size_t>(s)] == 0 ? 0 : 100 * dry[static_cast<std::size_t>(s)] / all[static_cast<std::size_t>(s)]; };
				// (The Marees : the last of Around ; the others want land)
				auto least = 100;
				for (auto s = 0; s < Lands - 1; s++) {
					least = std::min(least, share(s));
				}
				auto t = Tried{ 3. * std::min(least, 60) + std::min(share(Lands - 1), 30) + 2. * std::min(share(Lands), 75), valley, outer, turn, {}, share(Lands) };
				for (auto s = 0; s < Lands; s++) {
					t.land[static_cast<std::size_t>(s)] = share(s);
				}
				tried.push_back(t);
			}
		}
	}
	std::sort(tried.begin(), tried.end(), [](const Tried& a, const Tried& b) { return a.score > b.score; });
	// The best shapes, bent around their villages : the first that cuts none and leaves a village to each land
	constexpr auto Bent = 16;
	auto best = std::optional<std::pair<double, Plan>>{};
	for (auto n = 0; n < Bent && n < static_cast<int>(tried.size()); n++) {
		const auto& t = tried[static_cast<std::size_t>(n)];
		m_plan.valley = t.valley;
		m_plan.outer = t.outer;
		m_plan.rotation = t.turn * 2. * Pi / Rotations;
		m_plan.cut = bend();
		for (auto k = 0; k < Lands; k++) {
			m_plan.land[static_cast<std::size_t>(Around[static_cast<std::size_t>(k)])] = t.land[static_cast<std::size_t>(k)];
		}
		m_plan.valleyLand = t.valleyLand;
		m_plan.villages = {};
		m_plan.valleyVillages = 0;
		for (const auto& v : villages) {
			const auto l = landAt(v.center.first, v.center.second);
			if (l == Land::Valley) {
				m_plan.valleyVillages++;
			} else if (static_cast<int>(l) < Lands) {
				m_plan.villages[static_cast<std::size_t>(l)]++;
			}
		}
		auto lonely = 0;
		for (const auto c : m_plan.villages) {
			lonely += c == 0 ? 1 : 0;
		}
		const auto score = t.score - 1000. * m_plan.cut - 300. * lonely;
		if (!best || score > best->first) {
			best = std::make_pair(score, m_plan);
		}
		if (m_plan.cut == 0 && lonely == 0) {
			break;
		}
	}
	m_plan = best->second;
}

void borders::Borders::place(worldgen::Infinite& world, const bool crossings) {
	const auto [sx, sy] = m_plan.start;
	const auto at = [sx = sx, sy = sy](const double r, const double a) {
		return Block{ sx + static_cast<int>(std::lround(r * std::cos(a))), sy + static_cast<int>(std::lround(r * std::sin(a))) };
	};
	// Both banks dry, along the width of the way ; a road through it
	struct Found {
		double score = -1.;
		Crossing c;
		std::vector<Block> middle;
	};
	// The roads that go from a side of a border to the other (their villages are not of the same land) : their way, an A* each
	auto roadBlocks = std::set<Block>{};
	for (const auto& v : m_villages) {
		for (const auto& other : world.links(v.cell.first, v.cell.second)) {
			const auto* o = world.village(other.first, other.second);
			if (other <= v.cell || o == nullptr || landAt(v.center.first, v.center.second) == landAt(o->v.center.first, o->v.center.second)) {
				continue;
			}
			if (const auto* path = world.roadPath(v.cell, other)) {
				roadBlocks.insert(path->begin(), path->end());
			}
		}
	}
	const auto onRoad = [&roadBlocks](const Block& b) {
		for (auto dy = -2; dy <= 2; dy++) {
			for (auto dx = -2; dx <= 2; dx++) {
				if (roadBlocks.count({ b.first + dx, b.second + dy }) > 0) {
					return true;
				}
			}
		}
		return false;
	};
	const auto judge = [&](Crossing c, const std::array<std::pair<double, double>, 2>& banks, const std::vector<Block>& middle) {
		auto score = 0.;
		// (The summer opens the way into the Marees : its bank on their side may be water, what the summer dries)
		const auto summer = 1 << TintOf[static_cast<std::size_t>(Land::Marees)];
		for (auto side = 0; side < 2; side++) {
			const auto [r, a] = banks[static_cast<std::size_t>(side)];
			const auto b = at(r, a);
			const auto wet = (side == 0 ? c.a : c.b) == Land::Marees && (c.tints & summer) != 0 && c.tints != 15;
			score += Dry(world, b.first, b.second) ? 10. : wet ? 5. : -100.;
		}
		for (const auto& b : middle) {
			c.road = c.road || onRoad(b);
		}
		// (On a road : its banks reached on foot from both sides, whatever the terraces : the roads have their stairs)
		score += c.road ? 60. : 0.;
		return Found{ score, c };
	};

	const auto sectorAngles = [&](const int k, const double r) {
		return std::make_pair(rayAt(k, r), rayAt((k + 1) % Lands, r) + (k + 1 == Lands ? 2. * Pi : 0.));
	};
	m_plan.crossings.clear();
	auto refuse = std::string{};
	for (auto k = 0; k < Lands && crossings; k++) {
		const auto land = Around[static_cast<std::size_t>(k)];
		const auto tint = 1 << TintOf[static_cast<std::size_t>(land)];
		// The valley to the land : along the edge of the valley, inside the sector, away from its rays
		for (const auto line : { 0, 1 }) {
			auto best = Found{};
			const auto radius = line == 0 ? m_plan.valley : m_plan.outer;
			const auto [from, to] = sectorAngles(k, radius);
			const auto margin = (Paper + 3. * CrossingWidth) / radius;
			constexpr auto Steps = 40;
			for (auto n = 0; n <= Steps; n++) {
				const auto a = from + margin + (to - from - 2. * margin) * n / Steps;
				const auto edge = line == 0 ? valleyAt(a) : outerAt(a);
				// (The stones beside the way, never in it : on the bank, just past the side of the way through)
				const auto aside = CrossingWidth / 2. + 1.5;
				auto c = Crossing{ line == 0 ? Land::Valley : land, line == 0 ? land : Land::Beyond, at(edge, a), at(edge - Bank, a + aside / (edge - Bank)),
					at(edge + Bank, a + aside / (edge + Bank)), line == 0 ? tint : 15, false, line, Wrap(a) };
				auto middle = std::vector<Block>{};
				for (auto d = -Paper / 2; d <= Paper / 2; d += 2) {
					middle.push_back(at(edge + d, a));
				}
				auto found = judge(c, { std::make_pair(edge - Bank, a), std::make_pair(edge + Bank, a) }, middle);
				found.middle = middle;
				// (On a straight stretch of the border : bent sharply around a village, its way through is a long slant)
				if (found.score >= 0.) {
					const auto step = 5. / radius;
					const auto slope = std::abs((line == 0 ? valleyAt(a + step) - valleyAt(a - step) : outerAt(a + step) - outerAt(a - step)) / (2. * step * edge));
					found.score += 100. * (1. - std::min(1., slope));
				}
				// (Between two as good : the nearest to the middle of the sector)
				if (found.score > best.score + (n <= Steps / 2 ? 0. : 1e-9)) {
					best = found;
				}
			}
			if (best.score < 0.) {
				refuse += refuse.empty() ? "" : ", ";
				refuse += std::string{ line == 0 ? "no dry crossing from the valley into land " : "no dry crossing out of land " } + std::to_string(static_cast<int>(land));
				continue;
			}
			m_plan.crossings.push_back(best.c);
		}
		// The ray k : between the land before it and this one, both tints (their Etude)
		{
			const auto before = Around[static_cast<std::size_t>((k + Lands - 1) % Lands)];
			auto best = Found{};
			const auto from = m_plan.valley + ValleyWave + Paper + CrossingWidth * 2.;
			const auto to = m_plan.outer - OuterWave - Paper - CrossingWidth * 2.;
			for (auto r = from; r <= to; r += 6.) {
				const auto a = rayAt(k, r);
				const auto side = (Bank + 1.) / r;
				const auto aside = CrossingWidth / 2. + 1.5;
				auto c = Crossing{ before, land, at(r, a), at(r + aside, rayAt(k, r + aside) - (Bank + 1.) / (r + aside)), at(r + aside, rayAt(k, r + aside) + (Bank + 1.) / (r + aside)),
					tint | (1 << TintOf[static_cast<std::size_t>(before)]), false, 2 + k, r };
				auto middle = std::vector<Block>{};
				for (auto d = -Paper / 2; d <= Paper / 2; d += 2) {
					middle.push_back(at(r, a + d / r));
				}
				// (The middle of the ray first)
				auto found = judge(c, { std::make_pair(r, a - side), std::make_pair(r, a + side) }, middle);
				found.middle = middle;
				found.score -= std::abs(r - (from + to) / 2.) / 1000.;
				if (found.score > best.score) {
					best = found;
				}
			}
			if (best.score < 0.) {
				refuse += refuse.empty() ? "" : ", ";
				refuse += "no dry crossing between lands " + std::to_string(static_cast<int>(before)) + " and " + std::to_string(static_cast<int>(land));
				continue;
			}
			m_plan.crossings.push_back(best.c);
		}
	}
	// The stones, each on its bank whatever the shape of the border there (it bends around the villages : a point a few blocks beside the way
	// can be on the paper) : the nearest block of its land beside the way, off the paper, dry first
	for (auto k = 0u; k < m_plan.crossings.size(); k++) {
		auto& c = m_plan.crossings[k];
		for (auto side = 0; side < 2; side++) {
			auto& stone = side == 0 ? c.stoneA : c.stoneB;
			const auto land = side == 0 ? c.a : c.b;
			const auto fits = [&](const Block& b) {
				const auto u = std::abs(crossingFrame(static_cast<int>(k), b.first + 0.5, b.second + 0.5).first);
				return landAt(b.first, b.second) == land && paperAt(b.first + 0.5, b.second + 0.5, false) < -1. && u >= CrossingWidth / 2. + 1. && u <= CrossingWidth / 2. + 8.;
			};
			if (fits(stone) && Dry(world, stone.first, stone.second)) {
				continue;
			}
			auto best = std::optional<std::pair<int, Block>>{};
			constexpr auto Reach = 24;
			for (auto dy = -Reach; dy <= Reach; dy++) {
				for (auto dx = -Reach; dx <= Reach; dx++) {
					const auto b = Block{ stone.first + dx, stone.second + dy };
					const auto far = dx * dx + dy * dy;
					if ((best && far >= best->first) || !fits(b)) {
						continue;
					}
					const auto score = far + (Dry(world, b.first, b.second) ? 0 : 4 * Reach * Reach);
					if (!best || score < best->first) {
						best = std::make_pair(score, b);
					}
				}
			}
			if (best) {
				stone = best->second;
			} else {
				refuse += refuse.empty() ? "" : ", ";
				refuse += "no place for the stone of a crossing";
			}
		}
	}
	if (crossings) {
		addIslands(world);
	}
	auto why = std::vector<std::string>{};
	if (m_plan.cut > 0) {
		why.push_back(std::to_string(m_plan.cut) + " village(s) on the paper");
	}
	if (m_plan.valleyLand < ValleyLand) {
		why.push_back("the valley is " + std::to_string(m_plan.valleyLand) + " % land");
	}
	for (const auto land : Around) {
		const auto share = m_plan.land[static_cast<std::size_t>(land)];
		if (share < (land == Land::Marees ? MareesShare : LandShare)) {
			why.push_back("land " + std::to_string(static_cast<int>(land)) + " is " + std::to_string(share) + " % land");
		}
		if (m_plan.villages[static_cast<std::size_t>(land)] == 0) {
			why.push_back("land " + std::to_string(static_cast<int>(land)) + " has no village");
		}
	}
	if (!refuse.empty()) {
		why.push_back(refuse);
	}
	for (const auto& w : why) {
		m_plan.refused += (m_plan.refused.empty() ? "" : " ; ") + w;
	}
}

borders::Borders::Borders(worldgen::Infinite& world, const std::optional<worldgen::Cell2> village) : m_seed(world.seed()) {
	m_plan.village = village ? *village : world.start();
	const auto* v = world.village(m_plan.village.first, m_plan.village.second);
	m_plan.start = v != nullptr ? v->v.center : Block{ worldgen::Center, worldgen::Center };
	const auto begin = std::chrono::steady_clock::now();
	choose(world);
	const auto chosen = std::chrono::steady_clock::now();
	// (Refused already : its crossings are not looked for)
	auto shaped = m_plan.cut == 0 && m_plan.valleyLand >= ValleyLand;
	for (const auto land : Around) {
		const auto l = static_cast<std::size_t>(land);
		shaped = shaped && m_plan.villages[l] > 0 && m_plan.land[l] >= (land == Land::Marees ? MareesShare : LandShare);
	}
	place(world, shaped);
	const auto ms = [](auto a, auto b) { return static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(b - a).count()); };
	m_plan.chooseMs = ms(begin, chosen);
	m_plan.placeMs = ms(chosen, std::chrono::steady_clock::now());
}

std::vector<worldgen::Cell2> borders::StartCandidates(worldgen::Infinite& world, const int count) {
	const auto first = world.start();
	auto found = std::vector<std::pair<long long, worldgen::Cell2>>{};
	constexpr auto Search = 6;
	for (auto j = first.second - Search; j <= first.second + Search; j++) {
		for (auto i = first.first - Search; i <= first.first + Search; i++) {
			const auto site = world.site(i, j);
			if (!site || worldgen::Cell2{ i, j } == first) {
				continue;
			}
			const auto dx = static_cast<long long>(site->first.first - worldgen::Center), dy = static_cast<long long>(site->first.second - worldgen::Center);
			found.emplace_back(dx * dx + dy * dy, worldgen::Cell2{ i, j });
		}
	}
	std::sort(found.begin(), found.end());
	auto result = std::vector<worldgen::Cell2>{ first };
	for (const auto& [d, cell] : found) {
		if (static_cast<int>(result.size()) >= count) {
			break;
		}
		result.push_back(cell);
	}
	return result;
}

std::optional<borders::Plan> borders::Fit(worldgen::Infinite& world) {
	const auto candidates = StartCandidates(world, Tries);
	for (auto n = 0u; n < candidates.size(); n++) {
		// (The first village is larger : the one tried is the first one)
		world.setStart(candidates[n]);
		auto plan = Borders{ world, candidates[n] }.plan();
		if (plan.refused.empty()) {
			plan.moved = static_cast<int>(n);
			return plan;
		}
	}
	world.setStart(candidates.front());
	return std::nullopt;
}

borders::Borders::Borders(Plan plan, const std::int64_t seed) : m_plan(std::move(plan)), m_seed(seed) {
}

void borders::Save(const Plan& plan, std::ostream& out) {
	out.precision(17);
	out << "borders 1\n";
	out << "start " << plan.start.first << " " << plan.start.second << " " << plan.village.first << " " << plan.village.second << " " << plan.moved << "\n";
	out << "shape " << plan.valley << " " << plan.outer << " " << plan.rotation << "\n";
	out << "bends " << plan.bends.size() << "\n";
	for (const auto& b : plan.bends) {
		out << b.line << " " << b.at << " " << b.width << " " << b.amount << "\n";
	}
	out << "crossings " << plan.crossings.size() << "\n";
	for (const auto& c : plan.crossings) {
		out << static_cast<int>(c.a) << " " << static_cast<int>(c.b) << " " << c.at.first << " " << c.at.second << " " << c.stoneA.first << " " << c.stoneA.second << " "
			<< c.stoneB.first << " " << c.stoneB.second << " " << c.tints << " " << (c.road ? 1 : 0) << " " << c.line << " " << c.param << "\n";
	}
}

std::optional<borders::Plan> borders::Load(std::istream& in) {
	auto plan = Plan{};
	auto word = std::string{};
	auto version = 0;
	auto count = std::size_t{ 0 };
	if (!(in >> word >> version) || word != "borders" || version != 1) {
		return std::nullopt;
	}
	if (!(in >> word >> plan.start.first >> plan.start.second >> plan.village.first >> plan.village.second >> plan.moved) || word != "start") {
		return std::nullopt;
	}
	if (!(in >> word >> plan.valley >> plan.outer >> plan.rotation) || word != "shape") {
		return std::nullopt;
	}
	if (!(in >> word >> count) || word != "bends") {
		return std::nullopt;
	}
	for (auto k = std::size_t{ 0 }; k < count; k++) {
		auto b = Plan::Bend{};
		if (!(in >> b.line >> b.at >> b.width >> b.amount)) {
			return std::nullopt;
		}
		plan.bends.push_back(b);
	}
	if (!(in >> word >> count) || word != "crossings") {
		return std::nullopt;
	}
	for (auto k = std::size_t{ 0 }; k < count; k++) {
		auto c = Crossing{};
		auto a = 0, b = 0, road = 0;
		if (!(in >> a >> b >> c.at.first >> c.at.second >> c.stoneA.first >> c.stoneA.second >> c.stoneB.first >> c.stoneB.second >> c.tints >> road >> c.line >> c.param)) {
			return std::nullopt;
		}
		c.a = static_cast<Land>(a);
		c.b = static_cast<Land>(b);
		c.road = road != 0;
		plan.crossings.push_back(c);
	}
	return plan;
}

std::optional<borders::Plan> borders::LoadOrFit(const std::string& folder, worldgen::Infinite& world) {
	const auto path = folder + "/" + File;
	{
		auto in = ska::Assets::stream(path);
		auto word = std::string{};
		if (in >> word && word == "none") {
			return std::nullopt;
		}
		in.clear();
		in.seekg(0);
		if (auto plan = Load(in)) {
			world.setStart(plan->village);
			// (A plan saved before the second ring : its islands added, saved again)
			auto with = Borders{ *plan, world.seed() };
			if (!with.addIslands(world)) {
				return plan;
			}
			{
				auto out = std::ofstream{ path + ".part" };
				Save(with.plan(), out);
			}
			std::rename((path + ".part").c_str(), path.c_str());
			return with.plan();
		}
	}
	const auto plan = Fit(world);
	// (Written aside, then put in its place : a reader never sees half of it)
	{
		auto out = std::ofstream{ path + ".part" };
		if (plan) {
			Save(*plan, out);
		} else {
			out << "none\n";
		}
	}
	std::rename((path + ".part").c_str(), path.c_str());
	return plan;
}
