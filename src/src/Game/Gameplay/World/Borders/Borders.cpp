#include "Borders.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <tuple>
#include <unordered_map>
#include "../Generation/Noise.h"
#include "Base/IO/Assets.h"

namespace {
	using worldgen::Block;
	constexpr double Pi = 3.14159265358979323846;
	// (Of the side of a ray : across the start from it, the sine of the angle is near 0 too)
	constexpr double Quarter = Pi / 2.;
	// The angle between two rays (the base's four : a quarter)
	double Sector() {
		return 2. * Pi / borders::RingCount();
	}
	// The shapes tried, how far their lines wave, what makes a world good : the layout (Data/World/layout.miniska, borders::Layout)
	// The grid the shares of land are counted on (blocks)
	constexpr int Sample = 12;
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

	// The least share of land of a land : lower for the sea land, and for the coast of the sea land when it is an island (its sea)
	int WantedShare(const int land) {
		const auto& layout = borders::Layout();
		if (land == borders::SeaLand()) {
			return layout.seaShare;
		}
		for (const auto& isle : layout.isles) {
			if (layout.coastShare >= 0 && isle.land == borders::SeaLand() && isle.coast == land) {
				return layout.coastShare;
			}
		}
		return layout.landShare;
	}

	bool Dry(worldgen::Infinite& world, const int x, const int y) {
		return world.ocean(x, y) == worldgen::Sea::None && world.height(x, y) >= 0.40;
	}

	// The share of dry land of a disc, sampled on a lattice of the world (Sample blocks) : the same samples for every disc, every shape and
	// every start tried, kept while borders::Fit tries them (FitScope). Dry without the villages, which level the ground around them and
	// change with the start : its answer the same whatever start asked first
	struct DryLattice {
		std::unordered_map<std::int64_t, bool> dry;
	};
	thread_local DryLattice* Lattice = nullptr;

	bool DryBare(worldgen::Infinite& world, const int x, const int y) {
		const auto land = world.continent(x, y);
		const auto h = world.landHeight(x, y);
		return land > 0.6 ? h >= 0.40 : h >= 0.415 || (h >= 0.40 && land >= 0.3);
	}

	bool DryOnLattice(worldgen::Infinite& world, const int gx, const int gy) {
		if (Lattice == nullptr) {
			return DryBare(world, gx * Sample, gy * Sample);
		}
		const auto key = (static_cast<std::int64_t>(gx) << 32) ^ static_cast<std::int64_t>(static_cast<std::uint32_t>(gy));
		if (const auto found = Lattice->dry.find(key); found != Lattice->dry.end()) {
			return found->second;
		}
		const auto dry = DryBare(world, gx * Sample, gy * Sample);
		Lattice->dry.emplace(key, dry);
		return dry;
	}

	struct FitScope {
		DryLattice lattice;
		DryLattice* before;
		FitScope() : before{ Lattice } { Lattice = &lattice; }
		~FitScope() { Lattice = before; }
		FitScope(const FitScope&) = delete;
		FitScope& operator=(const FitScope&) = delete;
	};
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
	auto r = m_plan.valley + Layout().valleyWave * Circular(angle, 2.5, m_seed + 3100);
	for (const auto& b : m_plan.bends) {
		r += b.line == 0 ? b.amount * Flat(Signed(angle - b.at) / b.width) : 0.;
	}
	return r;
}

double borders::Borders::outerAt(const double angle) const {
	auto r = m_plan.outer + Layout().outerWave * Circular(angle, 3.5, m_seed + 3101);
	for (const auto& b : m_plan.bends) {
		r += b.line == 1 ? b.amount * Flat(Signed(angle - b.at) / b.width) : 0.;
	}
	return r;
}

double borders::Borders::rayAt(const int k, const double radius) const {
auto a = m_plan.rotation + k * Sector() + Layout().rayWave * (2. * worldgen::ValueNoise(radius / 110., k * 7.31, m_seed + 3110) - 1.);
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
			for (auto k = 0; k < Rays(); k++) {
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
		if (valleyAt(a) < Layout().valleyLeast || outerAt(a) - valleyAt(a) < Layout().ringLeast) {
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
	// (No valley : the disc is the start land's, its seasons its regions')
	if (CenterLand() < 0) {
		return false;
	}
	const auto dx = x - m_plan.start.first, dy = y - m_plan.start.second;
	return std::hypot(dx, dy) < valleyAt(std::atan2(dy, dx));
}

borders::Land borders::Borders::landAt(const int x, const int y, const bool islands) const {
	// (An island of the second ring : its patch of paper)
	for (const auto& c : islands ? m_plan.crossings : std::vector<Crossing>{}) {
		if (c.line == IslandLine()) {
			const auto [u, t] = IslandFrame(c, x, y);
			if (std::abs(t) < Paper / 2. && std::abs(u) < IslandWide) {
				return PaperLand();
			}
		}
	}
	// (An island : its land, its moat ; the paper around it but on its coast)
	constexpr auto Edge = Paper / 2.;
	for (auto i = std::size_t{ 0 }; i < m_plan.isles.size(); i++) {
		const auto& isle = m_plan.isles[i];
		const auto dx = static_cast<double>(x - isle.middle.first), dy = static_cast<double>(y - isle.middle.second);
		const auto bound = isle.radius * 1.1 + Layout().moat + Edge + 1.;
		if (std::abs(dx) > bound || std::abs(dy) > bound) {
			continue;
		}
		const auto d = std::sqrt(dx * dx + dy * dy);
		const auto a = std::atan2(dy, dx);
		const auto edge = isleAt(i, a) + Layout().moat;
		if (d >= edge + Edge) {
			continue;
		}
		if (!coastAt(i, a)) {
			return d > edge - Edge ? PaperLand() : isle.land;
		}
		// (On its coast the moat ends where its water does : the middle of the block, as moatAt)
		if (std::hypot(dx + 0.5, dy + 0.5) <= isleAt(i, std::atan2(dy + 0.5, dx + 0.5)) + Layout().moat) {
			return isle.land;
		}
		// (The coast of a land of the ring : its outer edge reaches the moat, the Beyond past it behind the paper)
		const auto r = ringAt(x, y);
		return r == Beyond() && static_cast<int>(Beyond()) != Layout().isles[i].coast ? PaperLand() : r;
	}
	return ringAt(x, y);
}

borders::Land borders::Borders::ringAt(const int x, const int y) const {
	if (m_keepRing) {
		const auto key = worldgen::Key(x, y);
		if (const auto found = m_ringKept.find(key); found != m_ringKept.end()) {
			return found->second;
		}
		m_keepRing = false;
		const auto land = ringAt(x, y);
		m_keepRing = true;
		m_ringKept.emplace(key, land);
		return land;
	}
	// (The moat of a land of the ring : its water in place of the paper of its lines)
	if (m_ringMoats) {
		if (const auto m = ringMoat(x, y); m && m->depth >= 0. && m->depth < Layout().moat) {
			return Around(m->sector);
		}
	}
	const auto dx = static_cast<double>(x - m_plan.start.first), dy = static_cast<double>(y - m_plan.start.second);
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	constexpr auto Half = Paper / 2.;
	const auto v = r - valleyAt(a);
	// (No valley : the disc is the start land's ; its edge paper against the other lands only, open into the start land's own sector. The
	// valley alone, no land around it : its edge open into the Beyond, a sandbox)
	const auto center = CenterLand() >= 0;
	const auto alone = RingCount() == 0;
	const auto open = alone || (!center && Around(sectorAt(a, r)) == LandOf(StartLand()));
	if (std::abs(v) < Half && !open) {
		return PaperLand();
	}
	if (v < 0.) {
		return center ? Valley() : LandOf(StartLand());
	}
	if (alone) {
		return Beyond();
	}
	const auto o = r - outerAt(a);
	if (std::abs(o) < Half) {
		return PaperLand();
	}
	if (o > 0.) {
		// (Past the Beyond around the lands : the outer rings)
		for (auto i = 0; i < static_cast<int>(m_plan.rings.size()); i++) {
			if (const auto land = outerAt(i, r, a)) {
				return *land;
			}
		}
		return Beyond();
	}
	for (auto k = 0; k < Rays(); k++) {
		const auto d = Signed(a - rayAt(k, r));
		if (std::abs(d) < Quarter && r * std::abs(std::sin(d)) < Half) {
			return PaperLand();
		}
	}
	return Around(sectorAt(a, r));
}

int borders::Borders::sectorAt(const double a, const double r) const {
	auto sector = 0;
	auto least = 10.;
	for (auto k = 0; k < RingCount(); k++) {
		const auto after = Wrap(Signed(a - rayAt(k, r)));
		if (after < least) {
			least = after;
			sector = k;
		}
	}
	return sector;
}

std::optional<borders::Crossing> borders::Borders::entryOf(const Land land) const {
	// (The way from the valley into it ; no valley : the Etude between it and the start land, else its first)
	const auto& crossings = m_plan.crossings;
	for (const auto& c : crossings) {
		// (A land of an outer ring : the way in from the Beyond, the inner edge of its ring)
		if ((c.line == 0 || RingPart(c.line) == 0) && c.b == land) {
			return c;
		}
	}
	if (CenterLand() >= 0) {
		return std::nullopt;
	}
	const auto start = LandOf(StartLand());
	for (const auto& c : crossings) {
		if (c.line >= 2 && c.line < IslandLine() && ((c.a == land && c.b == start) || (c.b == land && c.a == start))) {
			return c;
		}
	}
	for (const auto& c : crossings) {
		if (c.line >= 2 && c.line < IslandLine() && (c.a == land || c.b == land)) {
			return c;
		}
	}
	return std::nullopt;
}

double borders::Borders::ringPaperAt(const double x, const double y) const {
	const auto dx = x - m_plan.start.first, dy = y - m_plan.start.second;
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	constexpr auto Half = Paper / 2.;
	const auto v = r - valleyAt(a);
	// (No valley : no paper on the edge of the disc into the start land's own sector)
	const auto open = RingCount() == 0 || (CenterLand() < 0 && Around(sectorAt(a, r)) == LandOf(StartLand()));
	auto in = open ? -1e9 : Half - std::abs(v);
	if (v > 0. && RingCount() > 0) {
		const auto o = r - outerAt(a);
		in = std::max(in, Half - std::abs(o));
		for (auto i = 0; o > 0. && i < static_cast<int>(m_plan.rings.size()); i++) {
			in = std::max(in, outerPaperAt(i, r, a));
		}
		if (o < 0.) {
			for (auto k = 0; k < Rays(); k++) {
				const auto d = Signed(a - rayAt(k, r));
				if (std::abs(d) < Quarter) {
					in = std::max(in, Half - r * std::abs(std::sin(d)));
				}
			}
		}
	}
	if (m_ringMoats) {
		if (const auto m = ringMoat(x, y); m && m->depth >= 0. && m->depth < Layout().moat) {
			in = std::min(in, -0.5 - std::min(m->depth, Layout().moat - m->depth));
		}
	}
	return in;
}

void borders::Borders::readMoats() {
	m_moatSector.assign(static_cast<std::size_t>(std::max(0, RingCount())), false);
	m_ringMoats = false;
	// (Without the valley : none, for now, Lands.cpp)
	if (CenterLand() < 0) {
		return;
	}
	for (auto k = 0; k < RingCount(); k++) {
		const auto land = Around(k);
		if (IsMoatLand(land) && !IsIsle(land)) {
			m_moatSector[static_cast<std::size_t>(k)] = true;
			m_ringMoats = true;
		}
	}
}

std::optional<borders::Borders::RingMoat> borders::Borders::ringMoat(const double x, const double y) const {
	constexpr auto Half = Paper / 2.;
	// (Its shore, as an island's)
	constexpr auto Shore = 6.;
	const auto dx = x - m_plan.start.first, dy = y - m_plan.start.second;
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	const auto v = r - valleyAt(a);
	// (Deep in the valley ; the outer paper and the Beyond past it : no moat)
	if (v < -Half - Shore || r - outerAt(a) >= -Half) {
		return std::nullopt;
	}
	const auto sector = sectorAt(a, r);
	for (auto k = 0; k < RingCount(); k++) {
		if (!m_moatSector[static_cast<std::size_t>(k)]) {
			continue;
		}
		// Its depth : from the nearest of its outer banks, the valley's (half the paper short of the line) and its rays' (on the side of the
		// neighbour, half the paper from the ray) ; near it : in its sector, or across one of its rays by less than half the paper and the shore
		auto near = sector == k;
		auto depth = v + Half;
		for (auto side = 0; side < (Rays() > 0 ? 2 : 0); side++) {
			const auto j = side == 0 ? k : (k + 1) % RingCount();
			const auto d = Signed(a - rayAt(j, r));
			if (std::abs(d) >= Quarter) {
				continue;
			}
			const auto q = (side == 0 ? 1. : -1.) * r * std::sin(d);
			near = near || q > -Half - Shore;
			depth = std::min(depth, q + Half);
		}
		if (near) {
			return RingMoat{ depth, k };
		}
	}
	return std::nullopt;
}

std::pair<double, double> borders::Borders::fordFrame(const Crossing& ford, const double x, const double y) const {
	constexpr auto Half = Paper / 2.;
	const auto dx = x - m_plan.start.first, dy = y - m_plan.start.second;
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	if (ford.line == 0) {
		return { valleyAt(ford.param) * Signed(a - ford.param), r - valleyAt(a) + Half };
	}
	const auto j = ford.line - 2;
	const auto d = Signed(a - rayAt(j, r));
	// (The land of the moat after the ray : the sector j)
	const auto into = Around(j) == ford.b ? 1. : -1.;
	return { r - ford.param, std::abs(d) < Quarter ? into * r * std::sin(d) + Half : -1e9 };
}

std::vector<worldgen::Block> borders::Borders::fordPoints(const Crossing& ford, const double half, const double moat) const {
	constexpr auto Half = Paper / 2.;
	auto out = std::vector<worldgen::Block>{};
	for (auto along = -half; along <= half; along += 2.) {
		for (auto depth = -2.; depth <= moat + 2.; depth += 2.) {
			auto r = 0., a = 0.;
			if (ford.line == 0) {
				a = ford.param + along / valleyAt(ford.param);
				r = depth + valleyAt(a) - Half;
			} else {
				const auto j = ford.line - 2;
				const auto into = Around(j) == ford.b ? 1. : -1.;
				r = ford.param + along;
				a = rayAt(j, r) + std::asin(std::clamp((depth - Half) / (into * r), -1., 1.));
			}
			out.push_back({ m_plan.start.first + static_cast<int>(std::floor(r * std::cos(a))), m_plan.start.second + static_cast<int>(std::floor(r * std::sin(a))) });
		}
	}
	return out;
}

double borders::Borders::isleAt(const std::size_t i, const double angle) const {
	const auto radius = static_cast<double>(m_plan.isles[i].radius);
	return radius + 0.08 * radius * Circular(angle, 2., m_seed + 3200 + static_cast<std::int64_t>(i));
}

bool borders::Borders::coastAt(const std::size_t i, const double angle) const {
	const auto& isle = m_plan.isles[i];
	const auto past = isleAt(i, angle) + Layout().moat + Paper / 2. + 2.;
	const auto x = isle.middle.first + static_cast<int>(std::lround(past * std::cos(angle)));
	const auto y = isle.middle.second + static_cast<int>(std::lround(past * std::sin(angle)));
	return i < Layout().isles.size() && static_cast<int>(ringAt(x, y)) == Layout().isles[i].coast;
}

std::vector<worldgen::Block> borders::Borders::fordEnds() const {
	auto out = std::vector<worldgen::Block>{};
	for (auto i = std::size_t{ 0 }; i < m_plan.isles.size(); i++) {
		const auto& isle = m_plan.isles[i];
		const auto land = isleAt(i, isle.ford);
		for (const auto r : { land - 12., land + Layout().moat + 12. }) {
			out.push_back({ isle.middle.first + static_cast<int>(std::lround(r * std::cos(isle.ford))), isle.middle.second + static_cast<int>(std::lround(r * std::sin(isle.ford))) });
		}
	}
	// (A ring moat : its depth -12 and 12 past its water, across the middle of its ford)
	constexpr auto Half = Paper / 2.;
	const auto [sx, sy] = m_plan.start;
	for (const auto& f : m_plan.fords) {
		for (const auto depth : { -12., Layout().moat + 12. }) {
			auto r = 0., a = 0.;
			if (f.line == 0) {
				a = f.param;
				r = valleyAt(a) - Half + depth;
			} else {
				const auto j = f.line - 2;
				r = f.param;
				a = rayAt(j, r) + (Around(j) == f.b ? 1. : -1.) * (depth - Half) / r;
			}
			out.push_back({ sx + static_cast<int>(std::lround(r * std::cos(a))), sy + static_cast<int>(std::lround(r * std::sin(a))) });
		}
	}
	return out;
}

std::vector<borders::Borders::RingFord> borders::Borders::ringFords() const {
	// (The ends of the ring's fords : the last of fordEnds, two each)
	const auto ends = fordEnds();
	const auto first = ends.size() - 2 * m_plan.fords.size();
	auto out = std::vector<RingFord>{};
	for (auto k = std::size_t{ 0 }; k < m_plan.fords.size(); k++) {
		const auto& f = m_plan.fords[k];
		out.push_back({ f.a, f.b, ends[first + 2 * k], ends[first + 2 * k + 1], fordIndex(f) });
	}
	return out;
}

bool borders::Borders::fordWay(const int x, const int y) const {
	constexpr auto Approach = 24., Wide = 4.;
	for (auto i = std::size_t{ 0 }; i < m_plan.isles.size(); i++) {
		const auto& isle = m_plan.isles[i];
		const auto dx = x + 0.5 - isle.middle.first, dy = y + 0.5 - isle.middle.second;
		const auto bound = isle.radius * 1.1 + Layout().moat + Approach + 1.;
		if (std::abs(dx) > bound || std::abs(dy) > bound) {
			continue;
		}
		const auto d = std::sqrt(dx * dx + dy * dy);
		const auto a = std::atan2(dy, dx);
		const auto land = isleAt(i, isle.ford), edge = land + Layout().moat;
		// (A kind of moat : across its band too, its ground not lowered)
		const auto kind = MoatOf(isle.land);
		if (std::abs(Signed(a - isle.ford)) * d <= kind.way / 2. + Wide && ((d >= land - Approach && d < land) || (d > edge && d <= edge + Approach) || (!kind.water() && d >= land && d <= edge))) {
			return true;
		}
	}
	const auto moat = static_cast<double>(Layout().moat);
	for (const auto& f : m_plan.fords) {
		const auto far = moat + Approach + Paper + 8.;
		if (std::abs(x - f.at.first) > far || std::abs(y - f.at.second) > far) {
			continue;
		}
		const auto [along, depth] = fordFrame(f, x, y);
		const auto kind = MoatOf(f.b);
		if (std::abs(along) <= kind.way / 2. + Wide && ((depth >= -Approach && depth < 0.) || (depth >= moat && depth <= moat + Approach) || (!kind.water() && depth >= 0. && depth < moat))) {
			return true;
		}
	}
	return false;
}

double borders::Borders::waterAt(const int x, const int y, bool& ford) const {
	auto land = PaperLand();
	const auto water = moatAt(x, y, ford, &land);
	if (water > 0. && !MoatOf(land).water()) {
		ford = false;
		return 0.;
	}
	return water;
}

double borders::Borders::moatAt(const int x, const int y, bool& ford, Land* const whose, int* const which) const {
	// (Its shore : the land goes down to the water over a few blocks, on both sides)
	constexpr auto Shore = 6.;
	ford = false;
	if (which != nullptr) {
		*which = -1;
	}
	for (auto i = std::size_t{ 0 }; i < m_plan.isles.size(); i++) {
		const auto& isle = m_plan.isles[i];
		const auto dx = x + 0.5 - isle.middle.first, dy = y + 0.5 - isle.middle.second;
		const auto bound = isle.radius * 1.1 + Layout().moat + Shore + 1.;
		if (std::abs(dx) > bound || std::abs(dy) > bound) {
			continue;
		}
		const auto d = std::sqrt(dx * dx + dy * dy);
		const auto a = std::atan2(dy, dx);
		const auto land = isleAt(i, a);
		const auto edge = land + Layout().moat;
		const auto water = d < land ? 1. - (land - d) / Shore : d > edge ? 1. - (d - edge) / Shore : 1.;
		if (water <= 0.) {
			continue;
		}
		// (The ford : across the moat, where its banks are dry ; a kind of moat : its way through)
		ford = std::abs(Signed(a - isle.ford)) * d <= MoatOf(isle.land).way / 2.;
		if (whose != nullptr) {
			*whose = isle.land;
		}
		if (which != nullptr && ford) {
			*which = 0;
		}
		return water;
	}
	// (A moat of the ring : as ringAt, the corner of the block)
	if (m_ringMoats) {
		if (const auto m = ringMoat(x, y)) {
			const auto moat = static_cast<double>(Layout().moat);
			const auto water = m->depth < 0. ? 1. + m->depth / Shore : m->depth >= moat ? 1. - (m->depth - moat) / Shore : 1.;
			if (water <= 0.) {
				return 0.;
			}
			for (const auto& f : m_plan.fords) {
				if (f.b != Around(m->sector)) {
					continue;
				}
				const auto [along, depth] = fordFrame(f, x, y);
				if (std::abs(along) <= MoatOf(f.b).way / 2. && depth > -Shore && depth < moat + Shore) {
					ford = true;
					if (which != nullptr) {
						*which = fordIndex(f);
					}
					break;
				}
			}
			if (whose != nullptr) {
				*whose = Around(m->sector);
			}
			return water;
		}
	}
	return 0.;
}

int borders::Borders::fordIndex(const Crossing& ford) const {
	// (The valley's first ; then the rays, in the order of the ring)
	if (ford.line == 0) {
		return 0;
	}
	auto n = 1;
	for (const auto& f : m_plan.fords) {
		n += f.b == ford.b && f.line != 0 && f.line < ford.line ? 1 : 0;
	}
	return n;
}

std::optional<borders::Borders::MoatBand> borders::Borders::moatBand(const double x, const double y) const {
	const auto moat = static_cast<double>(Layout().moat);
	for (auto i = std::size_t{ 0 }; i < m_plan.isles.size(); i++) {
		const auto& isle = m_plan.isles[i];
		const auto dx = x - isle.middle.first, dy = y - isle.middle.second;
		const auto bound = isle.radius * 1.1 + moat + 2.;
		if (std::abs(dx) > bound || std::abs(dy) > bound) {
			continue;
		}
		const auto d = std::sqrt(dx * dx + dy * dy);
		const auto a = std::atan2(dy, dx);
		const auto land = isleAt(i, a);
		const auto inside = std::min(d - land, land + moat - d);
		if (inside < -2.) {
			continue;
		}
		return MoatBand{ isle.land, inside, std::abs(Signed(a - isle.ford)) * d - MoatOf(isle.land).way / 2., 0 };
	}
	if (m_ringMoats) {
		if (const auto m = ringMoat(x, y)) {
			const auto land = Around(m->sector);
			auto band = MoatBand{ land, std::min(m->depth, moat - m->depth), 1e9, -1 };
			if (band.inside < -2.) {
				return std::nullopt;
			}
			for (const auto& f : m_plan.fords) {
				if (f.b != land) {
					continue;
				}
				const auto [along, depth] = fordFrame(f, x, y);
				const auto way = std::abs(along) - MoatOf(land).way / 2.;
				if (depth > -8. && depth < moat + 8. && way < band.way) {
					band.way = way;
					band.ford = fordIndex(f);
				}
			}
			return band;
		}
	}
	return std::nullopt;
}

int borders::Borders::moatSeasons(const int rx, const int ry) const {
	// (The water : the summer dries its ford, the winter freezes it ; a kind of moat : its season opens its way)
	const auto barred = [](const Land land) {
		const auto kind = MoatOf(land);
		return kind.water() ? (1 << static_cast<int>(1)) | (1 << static_cast<int>(3)) : 1 << kind.season;
	};
	auto seasons = 0;
	for (const auto& isle : m_plan.isles) {
		const auto x0 = static_cast<double>(rx * worldgen::Region), y0 = static_cast<double>(ry * worldgen::Region);
		const auto x1 = x0 + worldgen::Region, y1 = y0 + worldgen::Region;
		const auto mx = static_cast<double>(isle.middle.first), my = static_cast<double>(isle.middle.second);
		const auto near = std::hypot(std::clamp(mx, x0, x1) - mx, std::clamp(my, y0, y1) - my);
		const auto far = std::hypot(std::max(std::abs(mx - x0), std::abs(mx - x1)), std::max(std::abs(my - y0), std::abs(my - y1)));
		if (near <= isle.radius * 1.08 + Layout().moat + 8. && far >= isle.radius * 0.92 - 8.) {
			seasons |= barred(isle.land);
		}
	}
	// (A moat of the ring : its blocks looked at, every 12 (narrower than its band))
	if (m_ringMoats) {
		const auto x0 = rx * worldgen::Region, y0 = ry * worldgen::Region;
		const auto mx = static_cast<double>(m_plan.start.first), my = static_cast<double>(m_plan.start.second);
		const auto near = std::hypot(std::clamp(mx, 1. * x0, 1. * x0 + worldgen::Region) - mx, std::clamp(my, 1. * y0, 1. * y0 + worldgen::Region) - my);
		if (near > m_plan.outer + Layout().outerWave) {
			return seasons;
		}
		auto ford = false;
		for (auto y = y0; y <= y0 + worldgen::Region; y += 12) {
			for (auto x = x0; x <= x0 + worldgen::Region; x += 12) {
				auto land = PaperLand();
				if (moatAt(x, y, ford, &land) > 0. && MoatOf(land).seasons.size() <= 1) {
					seasons |= barred(land);
				}
			}
		}
		// (A season each ford : the season of each ford whose way is in the region, its blocks looked at across the band, every 2)
		for (const auto& f : m_plan.fords) {
			const auto kind = MoatOf(f.b);
			const auto which = fordIndex(f);
			if (kind.seasons.size() <= 1) {
				continue;
			}
			const auto moat = static_cast<double>(Layout().moat);
			for (const auto& point : fordPoints(f, kind.way / 2. + 1., moat)) {
				if (worldgen::FloorDiv(point.first, worldgen::Region) == rx && worldgen::FloorDiv(point.second, worldgen::Region) == ry) {
					seasons |= 1 << kind.seasonOf(which);
					break;
				}
			}
		}
	}
	return seasons;
}

std::optional<worldgen::Block> borders::Borders::middleOf(const Land land) const {
	std::call_once(m_middles->once, [this] {
		// The land of each point of a grid around the start, how far each is from a point of another (4 neighbours) : the farthest of each land
		const auto r = reach() + MiddleStep;
		const auto n = 2 * (r / MiddleStep) + 1;
		const auto x0 = m_plan.start.first - (n / 2) * MiddleStep, y0 = m_plan.start.second - (n / 2) * MiddleStep;
		const auto size = static_cast<std::size_t>(n) * static_cast<std::size_t>(n);
		auto lands = std::vector<int>(size);
		for (auto j = 0; j < n; j++) {
			for (auto i = 0; i < n; i++) {
				// (An island of an Etude inside a land is no edge of it : the land under it ; those of the Beyond as they always were)
				auto land = landAt(x0 + i * MiddleStep, y0 + j * MiddleStep);
				if (land == PaperLand()) {
					if (const auto under = landAt(x0 + i * MiddleStep, y0 + j * MiddleStep, false); IsLand(under)) {
						land = under;
					}
				}
				lands[static_cast<std::size_t>(j * n + i)] = static_cast<int>(land);
			}
		}
		auto depth = std::vector<int>(size, -1);
		auto front = std::vector<int>{};
		for (auto j = 0; j < n; j++) {
			for (auto i = 0; i < n; i++) {
				const auto k = j * n + i;
				auto edge = i == 0 || j == 0 || i == n - 1 || j == n - 1;
				for (const auto& [di, dj] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) {
					const auto a = i + di, b = j + dj;
					edge = edge || (a >= 0 && b >= 0 && a < n && b < n && lands[static_cast<std::size_t>(b * n + a)] != lands[static_cast<std::size_t>(k)]);
				}
				if (edge) {
					depth[static_cast<std::size_t>(k)] = 0;
					front.push_back(k);
				}
			}
		}
		for (auto f = std::size_t{ 0 }; f < front.size(); f++) {
			const auto k = front[f];
			const auto i = k % n, j = k / n;
			for (const auto& [di, dj] : { std::pair<int, int>{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) {
				const auto a = i + di, b = j + dj;
				const auto o = b * n + a;
				if (a >= 0 && b >= 0 && a < n && b < n && depth[static_cast<std::size_t>(o)] < 0) {
					depth[static_cast<std::size_t>(o)] = depth[static_cast<std::size_t>(k)] + 1;
					front.push_back(o);
				}
			}
		}
		auto best = std::map<int, int>{};
		for (auto k = 0; k < n * n; k++) {
			const auto l = lands[static_cast<std::size_t>(k)];
			const auto found = best.find(l);
			if (found == best.end() || depth[static_cast<std::size_t>(k)] > depth[static_cast<std::size_t>(found->second)]) {
				best[l] = k;
			}
		}
		for (const auto& [l, k] : best) {
			m_middles->blocks[l] = { x0 + (k % n) * MiddleStep, y0 + (k / n) * MiddleStep };
		}
	});
	const auto found = m_middles->blocks.find(static_cast<int>(land));
	return found == m_middles->blocks.end() ? std::nullopt : std::optional<worldgen::Block>{ found->second };
}

int borders::Borders::reach() const {
	return std::max(innerReach(), ringsReach());
}

int borders::Borders::innerReach() const {
	auto most = static_cast<double>(m_plan.outer) + Layout().outerWave;
	for (const auto& isle : m_plan.isles) {
		most = std::max(most, std::hypot(isle.middle.first - m_plan.start.first, isle.middle.second - m_plan.start.second) + isle.radius * 1.08 + Layout().moat);
	}
	return static_cast<int>(std::ceil(most));
}

double borders::Borders::paperAt(const double x, const double y, const bool crossings) const {
	// (The blocks are named by their corner : landAt(x, y) looks at the corner, so does this)
	constexpr auto Half = Paper / 2.;
	auto in = ringPaperAt(x, y);
	// (An island : its moat out of the paper of the ring, the paper around it but on its coast)
	for (auto i = std::size_t{ 0 }; i < m_plan.isles.size(); i++) {
		const auto& isle = m_plan.isles[i];
		const auto dx = x - isle.middle.first, dy = y - isle.middle.second;
		const auto bound = isle.radius * 1.1 + Layout().moat + Paper + 2.;
		if (std::abs(dx) > bound || std::abs(dy) > bound) {
			continue;
		}
		const auto d = std::sqrt(dx * dx + dy * dy);
		const auto a = std::atan2(dy, dx);
		const auto edge = isleAt(i, a) + Layout().moat;
		const auto coast = coastAt(i, a);
		if (d < edge) {
			in = coast ? d - edge - 1. : Half - (edge - d);
		} else if (coast) {
			const auto bx = static_cast<int>(std::floor(x)), by = static_cast<int>(std::floor(y));
			in = d < edge + Half && ringAt(bx, by) == Beyond() && static_cast<int>(Beyond()) != Layout().isles[i].coast ? std::max(in, 0.5) : in;
		} else {
			in = std::max(in, Half - (d - edge));
		}
	}
	for (const auto& c : m_plan.crossings) {
		if (c.line == IslandLine()) {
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
	if (c.line == IslandLine()) {
		return IslandFrame(c, x, y);
	}
	const auto dx = x - m_plan.start.first, dy = y - m_plan.start.second;
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	// (An outer ring : its edges as the valley's, its rays as the ring's)
	if (const auto ring = RingOfLine(c.line); ring >= 0) {
		const auto part = RingPart(c.line);
		if (part < 2) {
			const auto edgeAt = [&](const double angle) { return part == 0 ? ringInnerAt(ring, angle) : ringOuterAt(ring, angle); };
			return { edgeAt(c.param) * Signed(a - c.param), r - edgeAt(a) };
		}
		const auto from = Signed(a - ringRayAt(ring, part - 2, r));
		return { r - c.param, std::abs(from) < Quarter ? r * std::sin(from) : r * (from < 0. ? -2. : 2.) };
	}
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
	if (std::abs(u) <= CrossingWidth / 2. && std::abs(t) >= Half && std::abs(t) < Half + EtudeLanding && landAt(x, y) != PaperLand()) {
		return EtudePart::Landing;
	}
	// (Its band all of it : a block of land inside it too, an island the edge of the paper left there ; a block of paper of the crossing too,
	// whatever its middle : the land of a block is that of its corner, which may be in the paper when its middle is not, out of the band it
	// was a wall between the way and the bank)
	const auto inside = std::abs(u) <= CrossingWidth / 2. + 0.5 && std::abs(t) < Half;
	if (inside || crossingAt(x, y) == k) {
		return EtudePart::Band;
	}
	return EtudePart::Out;
}

borders::EtudeCell borders::Borders::etudeCell(const int k, const int x, const int y, const EtudeState& state) const {
	const auto part = etudePart(k, x, y);
	if (part == EtudePart::Out) {
		return Cells::Out;
	}
	const auto& crossing = m_plan.crossings[static_cast<std::size_t>(k)];
	const auto [u, t] = crossingFrame(k, x + 0.5, y + 0.5);
	const auto land = t < 0. ? crossing.a : crossing.b;
	const auto& etude = EtudeOf(crossing);
	if (IsCave(etude)) {
		// The haunted cave : a rock face across the way, a mouth in it on each side ; before the one of the higher land a
		// chasm (its ice in its season : winter), over the one of the lower land a curtain of dead leaves (fallen in its season : autumn) ;
		// crossed once : open for good
		constexpr auto Half = Paper / 2.;
		const auto high = static_cast<int>(std::max(crossing.a, crossing.b)), low = static_cast<int>(std::min(crossing.a, crossing.b));
		const auto chasm = static_cast<int>(land) == high;
		if (part == EtudePart::Landing) {
			return !chasm ? Cells::CaveFloor : state.done || state.season == SeasonOf(LandOf(high)) ? Cells::Ice : Cells::Chasm;
		}
		if (std::abs(u) <= 1.5 && std::abs(t) >= Half - 1.5) {
			return chasm || state.done || state.season == SeasonOf(LandOf(low)) ? Cells::Mouth : Cells::Curtain;
		}
		return Cells::Rock;
	}
	if (part == EtudePart::Landing) {
		return Cells::Deck;
	}
	// The crest across the middle ; each land its side, its script's (Data/World/etudes/<name>.miniska cell)
	// (Ways about 3 blocks wide : a way of 1 or 2 between two waters, the trainer brushes the water all along, the surf stops it)
	if (std::abs(t) < 1.25) {
		return Cells::Deck;
	}
	auto* rules = Rules();
	if (rules == nullptr) {
		return Cells::Out;
	}
	KindOf(etude);
	const auto cell = CellNamed(rules->cell(etude, EtudeSide(etude, static_cast<int>(land)), u, t, state));
	return cell < 0 ? Cells::Out : cell;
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

worldgen::Block borders::Borders::etudeAside(const int k, const int n) const {
	// (The way of the frame along the crest : the axis it changes most with, so that a crossing straight along x or y keeps its block at + n)
	const auto& at = m_plan.crossings[static_cast<std::size_t>(k)].at;
	const auto frame = [&](const int dx, const int dy) { return crossingFrame(k, at.first + dx + 0.5, at.second + dy + 0.5); };
	// (On the middle line of the crest, t 0 : its stone is not always on it, and its deck is only 2.5 blocks wide)
	const auto u0 = frame(0, 0).first;
	const auto ux = frame(1, 0).first - u0, uy = frame(0, 1).first - u0;
	const auto du = std::abs(ux) >= std::abs(uy) ? ux : uy;
	return etudeSpot(k, u0 + (du < 0. ? -n : n), 0.);
}

bool borders::Borders::addIslands(worldgen::Infinite& world, const std::function<bool(int, int)>& written) {
	const auto ring = addRingIslands(world);
	return addInsides(world, written) || ring;
}

bool borders::Borders::addInsides(worldgen::Infinite& world, const std::function<bool(int, int)>& written) {
	if (m_plan.insides) {
		return false;
	}
	m_plan.insides = true;
	for (const auto& etude : EtudesInside()) {
		const auto a = LandOfKey(etude.a), b = LandOfKey(etude.b), in = LandOfKey(etude.land);
		if (a < 0 || b < 0 || in < 0 || !IsLand(LandOf(a)) || !IsLand(LandOf(b))) {
			continue;
		}
		// (A crossing of it already : between its lands, an island of the second ring, placed inside before)
		const auto placed = std::any_of(m_plan.crossings.begin(), m_plan.crossings.end(), [&](const Crossing& c) { return EtudeOf(c) == etude.name; });
		if (placed) {
			continue;
		}
		if (const auto found = islandInside(world, LandOf(a), LandOf(b), LandOf(in), written)) {
			m_plan.crossings.push_back(*found);
		}
	}
	// (Its mark at least : saved again)
	return true;
}

std::optional<borders::Crossing> borders::Borders::islandInside(worldgen::Infinite& world, const Land first, const Land second, const Land land,
		const std::function<bool(int, int)>& written) const {
	// Between the two edges of the land, around the angle of its way out : all of the patch and its banks the land's, dry, away from the sites
	// of the villages (a road through it : walked around) ; the flattest of them (its banks on as few terraces as can be), the nearest to the
	// middle between its edges at the same
	const auto [sx, sy] = m_plan.start;
	const auto out = std::find_if(m_plan.crossings.begin(), m_plan.crossings.end(), [land](const Crossing& c) { return c.line == 1 && c.a == land; });
	if (out == m_plan.crossings.end()) {
		return std::nullopt;
	}
	constexpr auto Away = 72.;
	const auto nearVillage = [&](const int x, const int y) {
		// (Those the borders were bent around, as they were fitted ; a plan read back : the sites of the generator)
		if (!m_villages.empty()) {
			return std::any_of(m_villages.begin(), m_villages.end(), [&](const Near& v) { return std::hypot(v.center.first - x, v.center.second - y) < Away + v.size; });
		}
		const auto i = worldgen::FloorDiv(x, worldgen::VillageCell), j = worldgen::FloorDiv(y, worldgen::VillageCell);
		for (auto di = -1; di <= 1; di++) {
			for (auto dj = -1; dj <= 1; dj++) {
				if (const auto site = world.site(i + di, j + dj, false); site && std::hypot(site->first.first - x, site->first.second - y) < Away) {
					return true;
				}
			}
		}
		return false;
	};
	auto best = std::optional<Crossing>{};
	auto bestScore = 0.;
	// (All of its span : the angles whose middle is the land's, from its way out on each side)
	for (auto n = 0; n <= 80; n++) {
		const auto a = out->param + (n % 2 == 0 ? 1. : -1.) * ((n + 1) / 2) * 0.04;
		const auto inner = valleyAt(a) + Paper + 30., outer = outerAt(a) - Paper - 30.;
		const auto mid = (inner + outer) / 2.;
		if (landAt(sx + static_cast<int>(std::lround(mid * std::cos(a))), sy + static_cast<int>(std::lround(mid * std::sin(a)))) != land) {
			continue;
		}
		for (auto r = inner; r <= outer; r += 8.) {
			const auto cx = sx + static_cast<int>(std::lround(r * std::cos(a))), cy = sy + static_cast<int>(std::lround(r * std::sin(a)));
			const auto point = [&](const double u, const double t) {
				return Block{ cx + static_cast<int>(std::lround(t * std::cos(a) - u * std::sin(a))), cy + static_cast<int>(std::lround(t * std::sin(a) + u * std::cos(a))) };
			};
			auto good = true;
			auto low = 2., high = -1.;
			for (auto t = -(Bank + 2.); t <= Bank + 2. && good; t += 2.) {
				for (auto u = -IslandWide - 2.; u <= IslandWide + 2. && good; u += 2.) {
					const auto [x, y] = point(u, t);
					good = landAt(x, y) == land && Dry(world, x, y)
						&& !(written && written(worldgen::FloorDiv(x, worldgen::Chunk), worldgen::FloorDiv(y, worldgen::Chunk)));
					const auto h = world.height(x, y);
					low = std::min(low, h);
					high = std::max(high, h);
				}
			}
			// (A terrace is about 1 / 14 of the height, Terrain)
			const auto score = (high - low) * 14. + std::abs(r - mid) / 200. + ((n + 1) / 2) * 0.01;
			if (!good || (best && score >= bestScore) || nearVillage(cx, cy)) {
				continue;
			}
			const auto aside = CrossingWidth / 2. + 1.5;
			best = Crossing{ first, second, { cx, cy }, point(aside, -static_cast<double>(Bank)), point(aside, static_cast<double>(Bank)),
					TintOf(first) | TintOf(second), false, IslandLine(), a };
			bestScore = score;
		}
	}
	return best;
}

bool borders::Borders::addRingIslands(worldgen::Infinite& world) {
	// (Four lands only : the two pairs that do not touch ; more lands, their Etudes are between neighbours only ; three all touch)
	if (RingCount() != 4) {
		return false;
	}
	for (const auto& c : m_plan.crossings) {
		if (c.line == IslandLine()) {
			return false;
		}
	}
	const auto [sx, sy] = m_plan.start;
	const auto pairs = std::array<std::pair<Land, Land>, 2>{ std::pair{ Around(0), Around(2) }, std::pair{ Around(3), Around(1) } };
	auto added = false;
	for (const auto& [first, second] : pairs) {
		// (A land with a moat : no Etude, the second ring's neither)
		if (IsMoatLand(first) || IsMoatLand(second)) {
			continue;
		}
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
							TintOf(first) | TintOf(second), false, IslandLine(), a };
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
	if (landAt(x, y) != Beyond() || paperAt(x + 0.5, y + 0.5, false) > -(BlankRadius + Paper)) {
		return std::nullopt;
	}
	return worldgen::Block{ x, y };
}

bool borders::Borders::blankAt(const int x, const int y) const {
	// (A land of the save whose pack is gone : all of it, as a Blank island)
	if (!Lands().blank.empty() && IsBlank(landAt(x, y))) {
		return true;
	}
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
	if (c.line == IslandLine()) {
		const auto [u, t] = IslandFrame(c, x, y);
		return std::abs(u) <= CrossingWidth / 2. + 0.5 && std::abs(t) <= Paper / 2.;
	}
	const auto dx = static_cast<double>(x - m_plan.start.first), dy = static_cast<double>(y - m_plan.start.second);
	const auto r = std::sqrt(dx * dx + dy * dy);
	const auto a = std::atan2(dy, dx);
	constexpr auto Half = Paper / 2.;
	constexpr auto Wide = CrossingWidth / 2. + 0.5;
	if (const auto ring = RingOfLine(c.line); ring >= 0) {
		const auto part = RingPart(c.line);
		if (part < 2) {
			const auto edgeAt = [&](const double angle) { return part == 0 ? ringInnerAt(ring, angle) : ringOuterAt(ring, angle); };
			return std::abs(edgeAt(c.param) * Signed(a - c.param)) <= Wide && std::abs(r - edgeAt(a)) <= Half;
		}
		const auto d = Signed(a - ringRayAt(ring, part - 2, r));
		return std::abs(r - c.param) <= Wide && std::abs(d) < Quarter && r * std::abs(std::sin(d)) <= Half;
	}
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
	if (landAt(x, y) != PaperLand()) {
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
	return landAt(x, y) != PaperLand();
}

int borders::Borders::placeIsles(worldgen::Infinite& world) {
	// (Its shape the same throughout : the land of the ring of a block kept, its roads ask them again and again)
	struct Keep {
		const Borders& b;
		explicit Keep(const Borders& borders) : b(borders) { b.m_ringKept.clear(); b.m_keepRing = true; }
		~Keep() { b.m_keepRing = false; b.m_ringKept.clear(); }
	} keep{ *this };
	const auto& layout = Layout();
	m_plan.isles.clear();
	constexpr auto Half = Paper / 2.;
	const auto [sx, sy] = m_plan.start;
	for (auto i = std::size_t{ 0 }; i < layout.isles.size(); i++) {
		const auto& want = layout.isles[i];
		const auto beyond = want.coast == static_cast<int>(Beyond());
		auto k = -1;
		for (auto kk = 0; kk < RingCount(); kk++) {
			k = static_cast<int>(Around(kk)) == want.coast ? kk : k;
		}
		// (Its coast not in the ring : the lands of the setup refused, read as they could be : no room for it)
		if (!beyond && k < 0) {
			continue;
		}
		// The angles tried : across the sector of its coast, all around for the Beyond
		const auto from = beyond ? 0. : rayAt(k, m_plan.outer);
		const auto to = beyond ? 2. * Pi : rayAt((k + 1) % RingCount(), m_plan.outer) + (k + 1 == RingCount() ? 2. * Pi : 0.);
		struct Best {
			double score;
			Plan::Isle isle;
			int share;
		};
		auto best = std::optional<Best>{};
		struct Candidate {
			double score;
			Plan::Isle isle;
			int share;
			std::vector<double> fords;
		};
		auto candidates = std::vector<Candidate>{};
		constexpr auto Steps = 24;
		for (const auto radius : layout.isleRadii) {
			const auto zone = radius * 1.08 + layout.moat;
			// (Off the coast, or cut deeper into it : the moat makes it an island wherever it stands)
			for (auto n = 0; n < Steps * 3; n++) {
				const auto a = from + (to - from) * (n % Steps + 0.5) / Steps;
				const auto rc = beyond ? outerAt(a) + Paper + layout.distance + zone + (n / Steps) * 80. : outerAt(a) + zone - layout.dip - (n / Steps) * 70.;
				const auto middle = Block{ sx + static_cast<int>(std::lround(rc * std::cos(a))), sy + static_cast<int>(std::lround(rc * std::sin(a))) };
				// Around it : the sector of its coast (away from its rays and from the valley), or the Beyond ; away from the islands placed
				auto fits = true;
				for (auto m = 0; m < 48 && fits; m++) {
					const auto b = m * 2. * Pi / 48.;
					const auto rr = zone + Half + 2.;
					const auto px = middle.first + rr * std::cos(b), py = middle.second + rr * std::sin(b);
					const auto r = std::hypot(px - sx, py - sy), ap = std::atan2(py - sy, px - sx);
					if (r < outerAt(ap) + Half + 2.) {
						if (beyond || r < valleyAt(ap) + Paper + 20.) {
							fits = false;
							break;
						}
						auto sector = 0;
						auto least = 10.;
						for (auto kk = 0; kk < RingCount(); kk++) {
							const auto d = Signed(ap - rayAt(kk, r));
							if (std::abs(d) < Quarter && r * std::abs(std::sin(d)) < Half + CrossingWidth * 2.) {
								fits = false;
							}
							const auto after = Wrap(d);
							if (after < least) {
								least = after;
								sector = kk;
							}
						}
						fits = fits && sector == k;
					}
					for (const auto& placed : m_plan.isles) {
						fits = fits && std::hypot(px - placed.middle.first, py - placed.middle.second) > placed.radius * 1.08 + layout.moat + Paper * 2.;
					}
				}
				if (!fits) {
					continue;
				}
				// A village well inside it (a village near the moat does not grow : worldgen::Infinite::nearMoat ; one well inside it stays)
				const auto inner = radius * 0.92;
				auto inside = 0;
				for (const auto& v : m_villages) {
					const auto d = std::hypot(v.center.first - middle.first, v.center.second - middle.second);
					if (d + v.size < inner - 8. && d < inner - 64.) {
						inside++;
					}
				}
				if (inside == 0) {
					continue;
				}
				// Its land dry : the samples of the lattice inside it
				auto dry = 0, all = 0;
				for (auto gy = worldgen::FloorDiv(middle.second - radius, Sample) + 1; gy * Sample <= middle.second + radius; gy++) {
					for (auto gx = worldgen::FloorDiv(middle.first - radius, Sample) + 1; gx * Sample <= middle.first + radius; gx++) {
						const auto x = static_cast<double>(gx * Sample - middle.first), y = static_cast<double>(gy * Sample - middle.second);
						if (x * x + y * y < inner * inner) {
							all++;
							dry += DryOnLattice(world, gx, gy) ? 1 : 0;
						}
					}
				}
				const auto share = all == 0 ? 0 : 100 * dry / all;
				if (share < layout.isleLand) {
					continue;
				}
				// Its ford : on its coast, both its banks dry (the island's, the coast's), the nearest to the side of the start
				m_plan.isles.push_back(Plan::Isle{ LandOf(want.land), middle, radius, 0. });
				const auto toward = std::atan2(static_cast<double>(sy - middle.second), static_cast<double>(sx - middle.first));
				// (Those whose banks are dry, the nearest to the start first : a few)
				auto fords = std::vector<double>{};
				for (auto m = 0; m <= 64 && fords.size() < 3; m++) {
					const auto f = toward + (m % 2 == 0 ? 1. : -1.) * ((m + 1) / 2) * 2. * Pi / 64.;
					const auto land = isleAt(i, f), edge = land + layout.moat;
					// (The coast on both of its sides, not beside the paper)
					const auto side = (layout.ford / 2. + 8.) / edge;
					if (!coastAt(i, f) || !coastAt(i, f - side) || !coastAt(i, f + side)) {
						continue;
					}
					// (Its mouth on the land of its coast : from its water to where the road of its coast starts, not over the paper of the ring's edge)
					auto mouth = true;
					for (auto r = edge - 2.; r <= edge + 13. && mouth; r += 1.) {
						const auto x = middle.first + static_cast<int>(std::lround(r * std::cos(f))), y = middle.second + static_cast<int>(std::lround(r * std::sin(f)));
						auto ford = false;
						mouth = moatAt(x, y, ford) >= 1. || static_cast<int>(landAt(x, y)) == want.coast;
					}
					if (!mouth) {
						continue;
					}
					// (All of it in one region : a seed of summer dries all of it)
					const auto point = [&](const double r, const double b) {
						return Block{ middle.first + static_cast<int>(std::lround(r * std::cos(b))), middle.second + static_cast<int>(std::lround(r * std::sin(b))) };
					};
					auto one = true;
					const auto regionOf = [](const Block& b) { return std::make_pair(worldgen::FloorDiv(b.first, worldgen::Region), worldgen::FloorDiv(b.second, worldgen::Region)); };
					const auto region = regionOf(point(land, f));
					for (const auto r : { land - 2., edge + 2. }) {
						for (const auto side : { -1., 1. }) {
							const auto b = point(r, f + side * (layout.ford / 2. + 1.) / r);
							one = one && regionOf(b) == region;
						}
					}
					if (!one) {
						continue;
					}
					auto banks = true;
					// (Dry well into both of its banks, not a strip of land between the moat and the sea : walked to in summer too)
					for (const auto r : { land - 30., land - 20., land - 12., land - 6., edge + 6., edge + 12., edge + 20., edge + 30., edge + 40. }) {
						for (const auto side : { -1., 0., 1. }) {
							const auto b = f + side * layout.ford / 2. / r;
							banks = banks && Dry(world, middle.first + static_cast<int>(std::lround(r * std::cos(b))), middle.second + static_cast<int>(std::lround(r * std::sin(b))));
						}
					}
					if (!banks) {
						continue;
					}
					fords.push_back(f);
				}
				m_plan.isles.pop_back();
				if (fords.empty()) {
					continue;
				}
				const auto score = 3. * std::min(share, 60) - std::abs(n % Steps - Steps / 2) * 0.5 - (n / Steps) * 20.;
				candidates.push_back(Candidate{ score, Plan::Isle{ LandOf(want.land), middle, radius, 0. }, share, std::move(fords) });
			}
		}
		// The best first : each of the ends of its ford reaches a village of its side over the land (a road from it, Infinite::setFordWay ; not a
		// strip between the moat and the sea, not a pocket among the terraces ; the villages near the moat do not grow : Infinite::nearMoat)
		std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) { return a.score > b.score; });
		const auto wet = [this](const int x, const int y) {
			auto f = false;
			return moatAt(x, y, f) > 0.;
		};
		const auto villageOk = [&](const Block& c) {
			for (const auto r : { 0, 20, 40, 60 }) {
				for (auto m = 0; m < (r == 0 ? 1 : 12); m++) {
					const auto b = m * 2. * Pi / 12.;
					if (wet(c.first + static_cast<int>(std::lround(r * std::cos(b))), c.second + static_cast<int>(std::lround(r * std::sin(b))))) {
						return false;
					}
				}
			}
			return true;
		};
		constexpr auto Roads = 12;
		auto tried = 0;
		for (auto c = 0u; c < candidates.size() && !best && tried < Roads; c++) {
			const auto& candidate = candidates[c];
			const auto middle = candidate.isle.middle;
			m_plan.isles.push_back(candidate.isle);
			const auto distance = [&](const int x, const int y) { return std::hypot(x + 0.5 - middle.first, y + 0.5 - middle.second); };
			const auto angle = [&](const int x, const int y) { return std::atan2(y + 0.5 - middle.second, x + 0.5 - middle.first); };
			for (const auto f : candidate.fords) {
				if (tried++ >= Roads) {
					break;
				}
				const auto land = isleAt(i, f), edge = land + layout.moat;
				const auto point = [&](const double r) {
					return Block{ middle.first + static_cast<int>(std::lround(r * std::cos(f))), middle.second + static_cast<int>(std::lround(r * std::sin(f))) };
				};
				// (Each in its land : the island's, the coast's ; never across the paper)
				const auto coast = LandOf(layout.isles[i].coast);
				const auto inner = world.roadToVillage(point(land - 12.), [&](const int x, const int y) { return wet(x, y) || distance(x, y) > isleAt(i, angle(x, y)) || landAt(x, y) != candidate.isle.land; }, villageOk);
				if (inner && world.roadToVillage(point(edge + 12.), [&](const int x, const int y) { return wet(x, y) || distance(x, y) < edge || landAt(x, y) != coast; }, villageOk)) {
					best = Best{ candidate.score, Plan::Isle{ candidate.isle.land, middle, candidate.isle.radius, Wrap(f) }, candidate.share };
					break;
				}
			}
			m_plan.isles.pop_back();
		}
		if (!best) {
			// (No room : refused, the next islands not placed)
			return 100;
		}
		m_plan.isles.push_back(best->isle);
		m_plan.land[static_cast<std::size_t>(want.land)] = best->share;
	}
	return 0;
}

void borders::Borders::choose(worldgen::Infinite& world) {
	struct Point {
		double r, a, valleyWave, outerWave;
		std::array<double, MaxLands> rays;
		bool dry;
	};
	const auto& layout = Layout();
	const auto reach = *std::max_element(layout.outers.begin(), layout.outers.end()) + static_cast<int>(layout.outerWave) + Sample;
	auto points = std::vector<Point>{};
	for (auto y = -reach; y <= reach; y += Sample) {
		for (auto x = -reach; x <= reach; x += Sample) {
			const auto r = std::sqrt(static_cast<double>(x * x + y * y));
			if (r > reach) {
				continue;
			}
			auto p = Point{ r, std::atan2(static_cast<double>(y), static_cast<double>(x)), 0., 0., {}, Dry(world, m_plan.start.first + x, m_plan.start.second + y) };
			p.valleyWave = layout.valleyWave * Circular(p.a, 2.5, m_seed + 3100);
			p.outerWave = layout.outerWave * Circular(p.a, 3.5, m_seed + 3101);
			for (auto k = 0; k < RingCount(); k++) {
				p.rays[static_cast<std::size_t>(k)] = k * Sector() + layout.rayWave * (2. * worldgen::ValueNoise(r / 110., k * 7.31, m_seed + 3110) - 1.);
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
		std::array<int, MaxLands> land;
		int valleyLand;
	};
	auto tried = std::vector<Tried>{};
	const auto lands = RingCount();
	// (No valley : the disc is the start land's, its sector)
	auto startSector = lands;
	for (auto k = 0; k < lands && CenterLand() < 0; k++) {
		startSector = Around(k) == LandOf(StartLand()) ? k : startSector;
	}
	// (The sector of the sea land : its share of land wanted lower ; -1 none)
	auto seaSector = -1;
	for (auto k = 0; k < lands; k++) {
		seaSector = WantedShare(static_cast<int>(Around(k))) < Layout().landShare ? k : seaSector;
	}
	for (const auto valley : layout.valleys) {
		for (const auto outer : layout.outers) {
			for (auto turn = 0; turn < layout.rotations; turn++) {
				const auto rotation = turn * 2. * Pi / layout.rotations;
				auto dry = std::array<int, MaxLands + 1>{}, all = std::array<int, MaxLands + 1>{};
				for (const auto& p : points) {
					if (p.r < valley + p.valleyWave) {
						all[static_cast<std::size_t>(startSector)]++;
						dry[static_cast<std::size_t>(startSector)] += p.dry ? 1 : 0;
					} else if (lands > 0 && p.r < outer + p.outerWave) {
						auto sector = 0;
						auto least = 10.;
						for (auto k = 0; k < lands; k++) {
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
				// (The sea land : may be water ; the others want land)
				auto least = 100;
				for (auto s = 0; s < lands; s++) {
					least = s != seaSector ? std::min(least, share(s)) : least;
				}
				const auto valleyShare = CenterLand() >= 0 ? share(lands) : 100;
				auto t = Tried{ 3. * std::min(least, 60) + (seaSector >= 0 ? std::min(share(seaSector), 30) : 0) + 2. * std::min(valleyShare, 75), valley, outer, turn, {},
					valleyShare };
				for (auto s = 0; s < lands; s++) {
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
		m_plan.rotation = t.turn * 2. * Pi / layout.rotations;
		m_plan.cut = bend();
		// (Its islands placed when it cuts no village : else refused whatever they are, counted as not placed)
		if (!Layout().isles.empty() && m_plan.cut > 0) {
			m_plan.isles.clear();
			m_plan.cut += 100;
		} else if (!Layout().isles.empty()) {
			m_plan.cut += placeIsles(world);
		}
		for (auto k = 0; k < RingCount(); k++) {
			m_plan.land[static_cast<std::size_t>(Around(k))] = t.land[static_cast<std::size_t>(k)];
		}
		m_plan.valleyLand = t.valleyLand;
		m_plan.villages = {};
		m_plan.valleyVillages = 0;
		for (const auto& v : villages) {
			const auto l = landAt(v.center.first, v.center.second);
			if (l == Valley()) {
				m_plan.valleyVillages++;
			} else if (IsLand(l)) {
				m_plan.villages[static_cast<std::size_t>(l)]++;
			}
		}
		auto lonely = 0;
		for (auto k = 0; k < LandCount(); k++) {
			lonely += m_plan.villages[static_cast<std::size_t>(k)] == 0 ? 1 : 0;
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

std::string borders::Borders::settleStones(worldgen::Infinite& world, const std::size_t first) {
	auto refuse = std::string{};
	for (auto k = first; k < m_plan.crossings.size(); k++) {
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
				refuse = "no place for the stone of a crossing";
			}
		}
	}
	return refuse;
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
	// The roads that go from a side of a border to the other (their villages are not of the same land) : their way, an A* each (for the
	// crossings only : none looked for, none needed)
	auto roadBlocks = std::set<Block>{};
	for (const auto& v : crossings ? m_villages : std::vector<Near>{}) {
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
		// (The season of the sea land opens the way into it, its bank on their side may be water, what the
		// summer dries)
		const auto sea = SeaLand();
		const auto summer = sea >= 0 ? TintOf(LandOf(sea)) : 0;
		for (auto side = 0; side < 2; side++) {
			const auto [r, a] = banks[static_cast<std::size_t>(side)];
			const auto b = at(r, a);
			const auto wet = sea >= 0 && static_cast<int>(side == 0 ? c.a : c.b) == sea && (c.tints & summer) != 0 && c.tints != AllTints();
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
		return std::make_pair(rayAt(k, r), rayAt((k + 1) % RingCount(), r) + (k + 1 == RingCount() ? 2. * Pi : 0.));
	};
	const auto nearIsle = [this](const Block& b) {
		for (const auto& isle : m_plan.isles) {
			if (std::hypot(b.first - isle.middle.first, b.second - isle.middle.second) < isle.radius * 1.08 + Layout().moat + Paper + CrossingWidth * 2.) {
				return true;
			}
		}
		return false;
	};
	m_plan.crossings.clear();
	m_plan.fords.clear();
	auto refuse = std::string{};
	// (Into a land with a moat : its ford, not a crossing ; its bank on the side of the moat past its water)
	const auto moatOf = [this](const int k) { return m_moatSector[static_cast<std::size_t>(k)]; };
	const auto past = static_cast<double>(Layout().moat) - Paper / 2. + 3.;
	for (auto k = 0; k < RingCount() && crossings; k++) {
		const auto land = Around(k);
		const auto tint = TintOf(land);
		// The valley to the land : along the edge of the valley, inside the sector, away from its rays
		for (const auto line : { 0, 1 }) {
			// (No valley : no way out of it)
			if (line == 0 && CenterLand() < 0) {
				continue;
			}
			auto best = Found{};
			const auto radius = line == 0 ? m_plan.valley : m_plan.outer;
			const auto [from, to] = sectorAngles(k, radius);
			const auto margin = (Paper + 3. * CrossingWidth) / radius;
			constexpr auto Steps = 40;
			for (auto n = 0; n <= Steps; n++) {
				const auto a = from + margin + (to - from - 2. * margin) * n / Steps;
				const auto edge = line == 0 ? valleyAt(a) : outerAt(a);
				// (Never across the moat of an island)
				if (line == 1 && nearIsle(at(edge, a))) {
					continue;
				}
				// (The stones beside the way, never in it : on the bank, just past the side of the way through)
				const auto aside = CrossingWidth / 2. + 1.5;
				auto c = Crossing{ line == 0 ? Valley() : land, line == 0 ? land : Beyond(), at(edge, a), at(edge - Bank, a + aside / (edge - Bank)),
					at(edge + Bank, a + aside / (edge + Bank)), line == 0 ? tint : AllTints(), false, line, Wrap(a) };
				auto middle = std::vector<Block>{};
				for (auto d = -Paper / 2; d <= Paper / 2; d += 2) {
					middle.push_back(at(edge + d, a));
				}
				const auto ford = line == 0 && moatOf(k);
				auto found = judge(c, { std::make_pair(edge - Bank, a), std::make_pair(ford ? edge + past : edge + Bank, a) }, middle);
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
				refuse += std::string{ line == 0 ? (moatOf(k) ? "no dry ford from the valley into land " : "no dry crossing from the valley into land ") : "no dry crossing out of land " } + std::to_string(static_cast<int>(land));
				continue;
			}
			if (line == 0 && moatOf(k)) {
				best.c.tints = 0;
				best.c.stoneA = best.c.stoneB = best.c.at;
				m_plan.fords.push_back(best.c);
				continue;
			}
			m_plan.crossings.push_back(best.c);
		}
		// The ray k : between the land before it and this one, both tints (their Etude ; a land alone in the ring : none)
		if (Rays() > 0) {
			const auto before = Around((k + RingCount() - 1) % RingCount());
			auto best = Found{};
			const auto from = m_plan.valley + Layout().valleyWave + Paper + CrossingWidth * 2.;
			const auto to = m_plan.outer - Layout().outerWave - Paper - CrossingWidth * 2.;
			for (auto r = from; r <= to; r += 6.) {
				const auto a = rayAt(k, r);
				const auto side = (Bank + 1.) / r;
				const auto aside = CrossingWidth / 2. + 1.5;
				auto c = Crossing{ before, land, at(r, a), at(r + aside, rayAt(k, r + aside) - (Bank + 1.) / (r + aside)), at(r + aside, rayAt(k, r + aside) + (Bank + 1.) / (r + aside)),
					tint | TintOf(before), false, 2 + k, r };
				auto middle = std::vector<Block>{};
				for (auto d = -Paper / 2; d <= Paper / 2; d += 2) {
					middle.push_back(at(r, a + d / r));
				}
				// (The middle of the ray first ; a ford : its bank on the side of the moat past its water)
				const auto beforeSide = moatOf((k + RingCount() - 1) % RingCount()) ? past / r : side, afterSide = moatOf(k) ? past / r : side;
				auto found = judge(c, { std::make_pair(r, a - beforeSide), std::make_pair(r, a + afterSide) }, middle);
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
			// (A ford : the land of the moat its b)
			if (moatOf(k) || moatOf((k + RingCount() - 1) % RingCount())) {
				if (moatOf((k + RingCount() - 1) % RingCount())) {
					std::swap(best.c.a, best.c.b);
				}
				best.c.tints = 0;
				best.c.stoneA = best.c.stoneB = best.c.at;
				m_plan.fords.push_back(best.c);
				continue;
			}
			m_plan.crossings.push_back(best.c);
		}
	}
	// The stones, each on its bank whatever the shape of the border there (it bends around the villages : a point a few blocks beside the way
	// can be on the paper)
	if (const auto why = settleStones(world, 0); !why.empty()) {
		refuse += refuse.empty() ? "" : ", ";
		refuse += why;
	}
	// (The islands of the second ring : the room for them counts ; those inside a land on the plan kept only, borders::Fit)
	if (crossings) {
		addRingIslands(world);
	}
	auto why = std::vector<std::string>{};
	auto hard = m_plan.cut > 0 || !refuse.empty() || m_plan.isles.size() != Layout().isles.size();
	auto lacking = std::max(0, Layout().valleyLand - m_plan.valleyLand);
	if (m_plan.cut > 0) {
		why.push_back(std::to_string(m_plan.cut) + " village(s) on the paper");
	}
	if (m_plan.valleyLand < Layout().valleyLand) {
		why.push_back("the valley is " + std::to_string(m_plan.valleyLand) + " % land");
	}
	for (auto k = 0; k < RingCount(); k++) {
		const auto land = Around(k);
		const auto share = m_plan.land[static_cast<std::size_t>(land)];
		if (share < WantedShare(static_cast<int>(land))) {
			why.push_back("land " + std::to_string(static_cast<int>(land)) + " is " + std::to_string(share) + " % land");
			lacking += WantedShare(static_cast<int>(land)) - share;
		}
		if (m_plan.villages[static_cast<std::size_t>(land)] == 0) {
			why.push_back("land " + std::to_string(static_cast<int>(land)) + " has no village");
			hard = true;
		}
	}
	for (const auto& isle : m_plan.isles) {
		const auto l = static_cast<std::size_t>(isle.land);
		if (m_plan.land[l] < WantedShare(static_cast<int>(isle.land))) {
			why.push_back("island " + std::to_string(static_cast<int>(isle.land)) + " is " + std::to_string(m_plan.land[l]) + " % land");
			lacking += WantedShare(static_cast<int>(isle.land)) - m_plan.land[l];
		}
		if (m_plan.villages[l] == 0) {
			why.push_back("island " + std::to_string(static_cast<int>(isle.land)) + " has no village");
			hard = true;
		}
	}
	if (m_plan.isles.size() != Layout().isles.size()) {
		why.push_back("no room for an island");
	}
	if (!refuse.empty()) {
		why.push_back(refuse);
	}
	for (const auto& w : why) {
		m_plan.refused += (m_plan.refused.empty() ? "" : " ; ") + w;
	}
	m_plan.lacking = hard ? 0 : lacking;
}

borders::Borders::Borders(worldgen::Infinite& world, const std::optional<worldgen::Cell2> village, const bool lacking) : m_seed(world.seed()) {
	m_plan.village = village ? *village : world.start();
	const auto* v = world.village(m_plan.village.first, m_plan.village.second);
	m_plan.start = v != nullptr ? v->v.center : Block{ worldgen::Center, worldgen::Center };
	readMoats();
	m_plan.around = Lands().around;
	for (const auto& isle : Layout().isles) {
		m_plan.coasts.push_back(isle.coast);
	}
	const auto begin = std::chrono::steady_clock::now();
	choose(world);
	const auto chosen = std::chrono::steady_clock::now();
	// (Refused already : its crossings are not looked for ; a lack of land alone, "lacking" : they are)
	auto shaped = m_plan.cut == 0 && (lacking || m_plan.valleyLand >= Layout().valleyLand);
	for (auto k = 0; k < RingCount(); k++) {
		const auto land = Around(k);
		const auto l = static_cast<std::size_t>(land);
		shaped = shaped && m_plan.villages[l] > 0 && (lacking || m_plan.land[l] >= WantedShare(static_cast<int>(land)));
	}
	for (const auto& isle : m_plan.isles) {
		const auto l = static_cast<std::size_t>(isle.land);
		shaped = shaped && m_plan.villages[l] > 0 && (lacking || m_plan.land[l] >= WantedShare(static_cast<int>(isle.land)));
	}
	shaped = shaped && m_plan.isles.size() == Layout().isles.size();
	place(world, shaped);
	const auto ms = [](auto a, auto b) { return static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(b - a).count()); };
	m_plan.chooseMs = ms(begin, chosen);
	m_plan.placeMs = ms(chosen, std::chrono::steady_clock::now());
}

namespace {
	// The Beyond between the lands and the first outer ring (blocks, past the wave of the outer edge), between two outer rings
	constexpr int RingGap = 360;
	// The widest arc of a land of an outer ring (a turn shared by this many at least : the Beyond on both ends of the ring)
	constexpr int RingSlots = 8;
}

double borders::Borders::ringInnerAt(const int i, const double angle) const {
	return m_plan.rings[static_cast<std::size_t>(i)].inner + Layout().outerWave * Circular(angle, 6.5, m_seed + 3200 + 7 * i);
}

double borders::Borders::ringOuterAt(const int i, const double angle) const {
	const auto& ring = m_plan.rings[static_cast<std::size_t>(i)];
	return ring.inner + ring.width + Layout().outerWave * Circular(angle, 7.5, m_seed + 3201 + 7 * i);
}

double borders::Borders::ringRayAt(const int i, const int k, const double radius) const {
	const auto& ring = m_plan.rings[static_cast<std::size_t>(i)];
	return ring.rotation + k * ring.span + Layout().rayWave * 0.5 * (2. * worldgen::ValueNoise(radius / 110., k * 7.31 + 50. * (i + 1), m_seed + 3210) - 1.);
}

std::optional<borders::Land> borders::Borders::outerAt(const int i, const double r, const double a) const {
	const auto& ring = m_plan.rings[static_cast<std::size_t>(i)];
	constexpr auto Half = Paper / 2.;
	const auto inner = ringInnerAt(i, a), outer = ringOuterAt(i, a);
	if (r < inner - Half || r > outer + Half) {
		return std::nullopt;
	}
	const auto n = static_cast<int>(ring.lands.size());
	const auto full = n * ring.span > 2. * Pi - 1e-6;
	// (Its sector : after ray k, before ray k + 1 ; its ends against the Beyond)
	const auto from = Signed(a - ringRayAt(i, 0, r));
	const auto to = Signed(a - ringRayAt(i, n, r));
	const auto across = [r](const double d) { return r * std::abs(std::sin(d)); };
	if (!full) {
		const auto off = Wrap(a - ringRayAt(i, 0, r));
		const auto end = n * ring.span;
		const auto inside = off < end || off > 2. * Pi - Half / std::max(r, 1.);
		if (!inside && !(std::abs(to) < Quarter && across(to) < Half)) {
			return std::nullopt;
		}
		if ((std::abs(from) < Quarter && across(from) < Half) || (std::abs(to) < Quarter && across(to) < Half)) {
			return PaperLand();
		}
		if (!inside) {
			return std::nullopt;
		}
	}
	if (std::abs(r - inner) < Half || std::abs(r - outer) < Half) {
		return PaperLand();
	}
	for (auto k = full ? 0 : 1; k < n; k++) {
		const auto d = Signed(a - ringRayAt(i, k, r));
		if (std::abs(d) < Quarter && across(d) < Half) {
			return PaperLand();
		}
	}
	auto sector = 0;
	auto least = 10.;
	for (auto k = 0; k < n; k++) {
		const auto after = Wrap(a - ringRayAt(i, k, r));
		if (after < least) {
			least = after;
			sector = k;
		}
	}
	return ring.lands[static_cast<std::size_t>(sector)];
}

double borders::Borders::outerPaperAt(const int i, const double r, const double a) const {
	const auto& ring = m_plan.rings[static_cast<std::size_t>(i)];
	constexpr auto Half = Paper / 2.;
	const auto inner = ringInnerAt(i, a), outer = ringOuterAt(i, a);
	if (r < inner - Paper || r > outer + Paper) {
		return -1e9;
	}
	const auto n = static_cast<int>(ring.lands.size());
	const auto full = n * ring.span > 2. * Pi - 1e-6;
	auto in = -1e9;
	const auto ray = [&](const int k) {
		const auto d = Signed(a - ringRayAt(i, k, r));
		if (std::abs(d) < Quarter && r > inner - Half && r < outer + Half) {
			in = std::max(in, Half - r * std::abs(std::sin(d)));
		}
	};
	const auto off = Wrap(a - ringRayAt(i, 0, r));
	const auto inside = full || off < n * ring.span;
	if (inside) {
		in = std::max(in, std::max(Half - std::abs(r - inner), Half - std::abs(r - outer)));
	}
	for (auto k = 0; k <= n; k++) {
		if (k > 0 || !full) {
			ray(k);
		}
	}
	return in;
}

int borders::Borders::ringsReach() const {
	auto most = m_plan.outer + static_cast<int>(Layout().outerWave);
	for (const auto& ring : m_plan.rings) {
		most = std::max(most, ring.inner + ring.width + static_cast<int>(Layout().outerWave));
	}
	return most;
}

namespace {
	borders::PlanCheck& Checked() {
		static auto check = borders::PlanCheck{};
		return check;
	}
}

namespace {
	borders::PlanCheck& RingChecked() {
		static auto check = borders::PlanCheck{};
		return check;
	}
}

void borders::SetRingCheck(PlanCheck check) {
	RingChecked() = std::move(check);
}

namespace {
	borders::RingKeep& Kept() {
		static auto keep = borders::RingKeep{};
		return keep;
	}
}

bool borders::Borders::fitRing(worldgen::Infinite& world, const std::vector<Land>& lands, const int inner, std::string& refused) {
	const auto [sx, sy] = m_plan.start;
	const auto n = static_cast<int>(lands.size());
	const auto i = static_cast<int>(m_plan.rings.size());
	const auto span = 2. * Pi / std::max(n, RingSlots);
	const auto width = std::clamp(m_plan.outer - m_plan.valley, 300, 520);
	const auto at = [sx = sx, sy = sy](const double r, const double a) {
		return Block{ sx + static_cast<int>(std::lround(r * std::cos(a))), sy + static_cast<int>(std::lround(r * std::sin(a))) };
	};
	// The shapes tried : the share of dry land of its least land first (each its own wanted share), then a village each
	struct Tried {
		double score;
		int inner;
		double rotation;
	};
	auto tried = std::vector<Tried>{};
	constexpr auto Turns = 36;
	for (const auto push : { 0, 160, 320 }) {
		for (auto t = 0; t < Turns; t++) {
			const auto rotation = t * 2. * Pi / Turns;
			auto least = 100;
			auto lonely = 0;
			for (auto k = 0; k < n; k++) {
				auto dry = 0, all = 0;
				for (auto r = inner + push + 24.; r < inner + push + width - 24.; r += 24.) {
					const auto step = 24. / r;
					for (auto a = rotation + k * span + step; a < rotation + (k + 1) * span - step; a += step) {
						const auto b = at(r, a);
						all++;
						dry += Dry(world, b.first, b.second) ? 1 : 0;
					}
				}
				const auto share = all == 0 ? 0 : 100 * dry / all;
				least = std::min(least, share - WantedShare(static_cast<int>(lands[static_cast<std::size_t>(k)])) + Layout().landShare);
				// (A village : one of the generator whose middle is well inside)
				auto found = false;
				const auto mid = rotation + (k + 0.5) * span;
				const auto cr = inner + push + width / 2.;
				const auto c = at(cr, mid);
				const auto reachCells = static_cast<int>(std::max(cr * span, static_cast<double>(width)) / worldgen::VillageCell) + 1;
				const auto ci = worldgen::FloorDiv(c.first, worldgen::VillageCell), cj = worldgen::FloorDiv(c.second, worldgen::VillageCell);
				for (auto j = cj - reachCells; j <= cj + reachCells && !found; j++) {
					for (auto ii = ci - reachCells; ii <= ci + reachCells && !found; ii++) {
						const auto* v = world.village(ii, j);
						if (v == nullptr) {
							continue;
						}
						const auto dx = static_cast<double>(v->v.center.first - sx), dy = static_cast<double>(v->v.center.second - sy);
						const auto vr = std::hypot(dx, dy), off = Wrap(std::atan2(dy, dx) - rotation - k * span);
						found = vr > inner + push + 60. && vr < inner + push + width - 60. && off * vr > 60. && (span - off) * vr > 60.;
					}
				}
				lonely += found ? 0 : 1;
			}
			tried.push_back({ static_cast<double>(std::min(least, 60)) - 40. * lonely - push / 40., inner + push, rotation });
		}
	}
	// (The places of the Beyond the plan has before this ring : none of the shapes over them, its paper neither)
	auto keep = Kept() ? Kept()(*this, world) : std::vector<std::array<int, 4>>{};
	// (The islands, their moats and the paper around them)
	for (const auto& isle : m_plan.isles) {
		const auto m = static_cast<int>(std::ceil(isle.radius * 1.1 + Layout().moat)) + Paper + 4;
		keep.push_back({ isle.middle.first - m, isle.middle.second - m, isle.middle.first + m, isle.middle.second + m });
	}
	const auto ox = sx, oy = sy;
	const auto covers = [&](const Tried& shape) {
		const auto sx = ox, sy = oy;
		const auto margin = static_cast<double>(Layout().outerWave + Paper);
		for (const auto& box : keep) {
			// (Far from the ring's radii : untouched)
			const auto nx = std::clamp(sx, box[0], box[2]), ny = std::clamp(sy, box[1], box[3]);
			const auto nearest = std::hypot(static_cast<double>(nx - sx), static_cast<double>(ny - sy));
			const auto farthest = std::hypot(static_cast<double>(std::max(std::abs(box[0] - sx), std::abs(box[2] - sx))), static_cast<double>(std::max(std::abs(box[1] - sy), std::abs(box[3] - sy))));
			if (farthest < shape.inner - margin || nearest > shape.inner + width + margin) {
				continue;
			}
			m_plan.rings.push_back({ shape.inner, width, shape.rotation, span, lands });
			auto touched = false;
			for (auto y = box[1]; y <= box[3] + 3 && !touched; y += 4) {
				for (auto x = box[0]; x <= box[2] + 3 && !touched; x += 4) {
					const auto dx = static_cast<double>(std::min(x, box[2]) - sx), dy = static_cast<double>(std::min(y, box[3]) - sy);
					touched = outerAt(i, std::hypot(dx, dy), std::atan2(dy, dx)).has_value();
				}
			}
			m_plan.rings.pop_back();
			if (touched) {
				return true;
			}
		}
		return false;
	};
	std::sort(tried.begin(), tried.end(), [](const Tried& a, const Tried& b) { return a.score > b.score; });
	tried.erase(std::remove_if(tried.begin(), tried.end(), covers), tried.end());
	if (tried.empty()) {
		refused = "every shape of the ring over a place of the Beyond";
		return false;
	}
	const auto kept = m_plan;
	for (auto t = std::size_t{ 0 }; t < tried.size() && t < 8; t++) {
		m_plan = kept;
		m_plan.rings.push_back({ tried[t].inner, width, tried[t].rotation, span, lands });
		const auto first = m_plan.crossings.size();
		auto why = std::string{};
		const auto line = RingLine(i);
		const auto aside = CrossingWidth / 2. + 1.5;
		// (Both banks dry along the way, straight first, the middle of the land first)
		const auto dryBanks = [&](const Block& inside, const Block& outside) { return Dry(world, inside.first, inside.second) && Dry(world, outside.first, outside.second); };
		for (auto k = 0; k < n && why.empty(); k++) {
			const auto land = lands[static_cast<std::size_t>(k)];
			// Its inner edge (from the Beyond : its tint) and its outer edge (out to the Beyond : all the tints)
			for (const auto part : { 0, 1 }) {
				auto best = std::optional<std::pair<double, Crossing>>{};
				constexpr auto Steps = 30;
				for (auto s = 0; s <= Steps; s++) {
					const auto r0 = part == 0 ? ringInnerAt(i, 0.) : ringOuterAt(i, 0.);
					const auto margin = (Paper + 3. * CrossingWidth) / r0;
					const auto a = tried[t].rotation + k * span + margin + (span - 2. * margin) * s / Steps;
					const auto edge = part == 0 ? ringInnerAt(i, a) : ringOuterAt(i, a);
					const auto stoneIn = at(edge - Bank, a + aside / (edge - Bank)), stoneOut = at(edge + Bank, a + aside / (edge + Bank));
					if (!dryBanks(at(edge - Bank, a), at(edge + Bank, a))) {
						continue;
					}
					const auto step = 5. / edge;
					const auto slope = std::abs(((part == 0 ? ringInnerAt(i, a + step) - ringInnerAt(i, a - step) : ringOuterAt(i, a + step) - ringOuterAt(i, a - step))) / (2. * step * edge));
					const auto score = 100. * (1. - std::min(1., slope)) - std::abs(s - Steps / 2.);
					auto c = part == 0 ? Crossing{ Beyond(), land, at(edge, a), stoneIn, stoneOut, TintOf(land), false, line, Wrap(a) }
						: Crossing{ land, Beyond(), at(edge, a), stoneIn, stoneOut, AllTints() | TintOf(land), false, line + 1, Wrap(a) };
					if (!best || score > best->first) {
						best = std::make_pair(score, c);
					}
				}
				if (!best) {
					why = std::string{ part == 0 ? "no dry crossing into land " : "no dry crossing out of land " } + std::to_string(static_cast<int>(land));
					break;
				}
				m_plan.crossings.push_back(best->second);
			}
			// The ray between it and the land before it (their Etude, else a crossing of both tints)
			if (k > 0 && why.empty()) {
				const auto before = lands[static_cast<std::size_t>(k - 1)];
				auto best = std::optional<std::pair<double, Crossing>>{};
				const auto from = tried[t].inner + Layout().outerWave + Paper + CrossingWidth * 2.;
				const auto to = tried[t].inner + width - Layout().outerWave - Paper - CrossingWidth * 2.;
				for (auto r = from; r <= to; r += 6.) {
					const auto a = ringRayAt(i, k, r);
					const auto side = (Bank + 1.) / r;
					if (!dryBanks(at(r, a - side), at(r, a + side))) {
						continue;
					}
					const auto score = -std::abs(r - (from + to) / 2.);
					const auto c = Crossing{ before, land, at(r, a), at(r + aside, ringRayAt(i, k, r + aside) - side), at(r + aside, ringRayAt(i, k, r + aside) + side),
						TintOf(land) | TintOf(before), false, line + 2 + k, r };
					if (!best || score > best->first) {
						best = std::make_pair(score, c);
					}
				}
				if (!best) {
					why = "no dry crossing between lands " + std::to_string(static_cast<int>(before)) + " and " + std::to_string(static_cast<int>(land));
					break;
				}
				m_plan.crossings.push_back(best->second);
			}
		}
		if (why.empty()) {
			why = settleStones(world, first);
		}
		// (Room in its lands for what stands there, as for the lands of a plan fitted)
		if (why.empty() && (RingChecked() || Checked())) {
			why = RingChecked() ? RingChecked()(m_plan, world) : Checked()(m_plan, world);
		}
		if (why.empty()) {
			return true;
		}
		refused = why;
	}
	m_plan = kept;
	return false;
}

bool borders::Borders::growRings(worldgen::Infinite& world, const std::function<bool(int cx, int cy)>& written, const int least, std::string& refused) {
	// The lands to place : those of the outer rings not in a ring yet
	const auto& outer = Lands().outer;
	const auto placed = [this](const int land) {
		for (const auto& ring : m_plan.rings) {
			if (std::find(ring.lands.begin(), ring.lands.end(), static_cast<Land>(land)) != ring.lands.end()) {
				return true;
			}
		}
		return false;
	};
	// (A ring none of whose chunks is written : fitted again when the lands to place are not its own, a pack added or taken away)
	const auto touched = [&](const Plan::Ring& ring) {
		const auto from = ring.inner - static_cast<int>(Layout().outerWave) - Paper, to = ring.inner + ring.width + static_cast<int>(Layout().outerWave) + Paper;
		const auto [sx, sy] = m_plan.start;
		const auto c0x = worldgen::FloorDiv(sx - to, worldgen::Chunk), c1x = worldgen::FloorDiv(sx + to, worldgen::Chunk);
		const auto c0y = worldgen::FloorDiv(sy - to, worldgen::Chunk), c1y = worldgen::FloorDiv(sy + to, worldgen::Chunk);
		for (auto cy = c0y; cy <= c1y; cy++) {
			for (auto cx = c0x; cx <= c1x; cx++) {
				const auto dx = static_cast<double>(cx * worldgen::Chunk + worldgen::Chunk / 2 - sx), dy = static_cast<double>(cy * worldgen::Chunk + worldgen::Chunk / 2 - sy);
				const auto d = std::hypot(dx, dy);
				if (d > from - worldgen::Chunk && d < to + worldgen::Chunk && written(cx, cy)) {
					return true;
				}
			}
		}
		return false;
	};
	auto changed = false;
	if (!m_plan.rings.empty() && !touched(m_plan.rings.back())) {
		auto mine = std::vector<int>{};
		for (const auto land : m_plan.rings.back().lands) {
			mine.push_back(static_cast<int>(land));
		}
		auto wanted = std::vector<int>{};
		for (const auto land : outer) {
			const auto inOther = std::any_of(m_plan.rings.begin(), m_plan.rings.end() - 1, [land](const Plan::Ring& r) { return std::find(r.lands.begin(), r.lands.end(), static_cast<Land>(land)) != r.lands.end(); });
			if (!inOther) {
				wanted.push_back(land);
			}
		}
		std::sort(mine.begin(), mine.end());
		std::sort(wanted.begin(), wanted.end());
		if (mine != wanted) {
			const auto line = RingLine(static_cast<int>(m_plan.rings.size()) - 1);
			m_plan.crossings.erase(std::remove_if(m_plan.crossings.begin(), m_plan.crossings.end(), [line](const Crossing& c) { return c.line >= line; }), m_plan.crossings.end());
			m_plan.rings.pop_back();
			changed = true;
		}
	}
	auto lands = std::vector<Land>{};
	for (const auto land : outer) {
		if (!placed(land)) {
			lands.push_back(LandOf(land));
		}
	}
	if (lands.empty()) {
		return changed;
	}
	const auto inner = std::max(ringsReach() + RingGap, least);
	if (!fitRing(world, lands, inner, refused)) {
		return changed;
	}
	return true;
}

std::vector<worldgen::Cell2> borders::StartCandidates(worldgen::Infinite& world, const int count, const int search) {
	const auto first = world.start();
	auto found = std::vector<std::pair<long long, worldgen::Cell2>>{};
	for (auto j = first.second - search; j <= first.second + search; j++) {
		for (auto i = first.first - search; i <= first.first + search; i++) {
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

void borders::SetPlanCheck(PlanCheck check) {
	Checked() = std::move(check);
}

void borders::SetRingKeep(RingKeep keep) {
	Kept() = std::move(keep);
}

std::optional<borders::Plan> borders::Fit(worldgen::Infinite& world) {
	// (The first Tries as they always were : a world kept by them the same ; then villages farther away, when none of them fits)
	auto candidates = StartCandidates(world, Tries, 6);
	for (const auto& far : StartCandidates(world, Tries + FarTries, FarSearch)) {
		if (static_cast<int>(candidates.size()) >= Tries + FarTries) {
			break;
		}
		if (std::find(candidates.begin(), candidates.end(), far) == candidates.end()) {
			candidates.push_back(far);
		}
	}
	const auto scope = FitScope{};
	world.keepRoadCosts(true);
	// (Its Etudes inside a land, once, away from the villages it was fitted around)
	const auto kept = [&world](Borders& edges, const int n) {
		edges.addIslands(world);
		auto plan = edges.plan();
		plan.moved = n;
		plan.refused.clear();
		world.keepRoadCosts(false);
		return plan;
	};
	// (The starts refused for a lack of land alone, by how much : when none has all its land, the one that lacks the least whose crossings
	// and places are good is kept, a world never without its lands)
	auto lacking = std::vector<std::pair<int, int>>{};
	for (auto n = 0u; n < candidates.size(); n++) {
		// (The first village is larger : the one tried is the first one)
		world.setStart(candidates[n]);
		auto edges = Borders{ world, candidates[n] };
		auto plan = edges.plan();
		// (Good borders, and room in each land for what stands there : else the next start)
		if (plan.refused.empty() && Checked()) {
			plan.refused = Checked()(plan, world);
		}
		if (plan.refused.empty()) {
			return kept(edges, static_cast<int>(n));
		}
		if (plan.lacking > 0) {
			lacking.emplace_back(plan.lacking, static_cast<int>(n));
		}
	}
	std::sort(lacking.begin(), lacking.end());
	for (const auto& [by, n] : lacking) {
		const auto village = candidates[static_cast<std::size_t>(n)];
		world.setStart(village);
		auto edges = Borders{ world, village, true };
		const auto& plan = edges.plan();
		// (Its crossings, its stones placed : refused for nothing but its land)
		if (plan.lacking > 0 && (!Checked() || Checked()(plan, world).empty())) {
			return kept(edges, n);
		}
	}
	world.keepRoadCosts(false);
	world.setStart(candidates.front());
	return std::nullopt;
}

borders::Borders::Borders(Plan plan, const std::int64_t seed) : m_plan(std::move(plan)), m_seed(seed) {
	readMoats();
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
	// (Its islands : none, nothing written, a plan as before them)
	if (!plan.isles.empty()) {
		out << "isles " << plan.isles.size() << "\n";
		for (const auto& isle : plan.isles) {
			out << static_cast<int>(isle.land) << " " << isle.middle.first << " " << isle.middle.second << " " << isle.radius << " " << isle.ford << "\n";
		}
	}
	// (The fords of the moats of the ring : none, nothing written)
	if (!plan.fords.empty()) {
		out << "fords " << plan.fords.size() << "\n";
		for (const auto& f : plan.fords) {
			out << static_cast<int>(f.a) << " " << static_cast<int>(f.b) << " " << f.at.first << " " << f.at.second << " " << (f.road ? 1 : 0) << " " << f.line << " " << f.param << "\n";
		}
	}
	// (The coasts of its islands, the lands of its ring : a save played with more lands keeps them)
	if (!plan.coasts.empty()) {
		out << "coasts " << plan.coasts.size();
		for (const auto coast : plan.coasts) {
			out << " " << coast;
		}
		out << "\n";
	}
	out << "around " << plan.around.size();
	for (const auto land : plan.around) {
		out << " " << land;
	}
	out << "\n";
	if (plan.insides) {
		out << "insides 1\n";
	}
	// (Its outer rings : none, nothing written)
	if (!plan.rings.empty()) {
		out << "rings " << plan.rings.size() << "\n";
		for (const auto& ring : plan.rings) {
			out << ring.inner << " " << ring.width << " " << ring.rotation << " " << ring.span << " " << ring.lands.size();
			for (const auto land : ring.lands) {
				out << " " << static_cast<int>(land);
			}
			out << "\n";
		}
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
	// (Then its optional parts, by their word)
	while (in >> word) {
		if (word == "isles" && in >> count) {
			for (auto k = std::size_t{ 0 }; k < count; k++) {
				auto isle = Plan::Isle{};
				auto land = 0;
				if (!(in >> land >> isle.middle.first >> isle.middle.second >> isle.radius >> isle.ford)) {
					return std::nullopt;
				}
				isle.land = static_cast<Land>(land);
				plan.isles.push_back(isle);
			}
		} else if (word == "fords" && in >> count) {
			for (auto k = std::size_t{ 0 }; k < count; k++) {
				auto f = Crossing{};
				auto a = 0, b = 0, road = 0;
				if (!(in >> a >> b >> f.at.first >> f.at.second >> road >> f.line >> f.param)) {
					return std::nullopt;
				}
				f.a = static_cast<Land>(a);
				f.b = static_cast<Land>(b);
				f.road = road != 0;
				f.stoneA = f.stoneB = f.at;
				plan.fords.push_back(f);
			}
		} else if (word == "coasts" && in >> count) {
			for (auto k = std::size_t{ 0 }; k < count; k++) {
				auto coast = 0;
				if (!(in >> coast)) {
					return std::nullopt;
				}
				plan.coasts.push_back(coast);
			}
		} else if (word == "around" && in >> count) {
			for (auto k = std::size_t{ 0 }; k < count; k++) {
				auto land = 0;
				if (!(in >> land)) {
					return std::nullopt;
				}
				plan.around.push_back(land);
			}
		} else if (word == "insides" && in >> count) {
			plan.insides = count != 0;
		} else if (word == "rings" && in >> count) {
			for (auto k = std::size_t{ 0 }; k < count; k++) {
				auto ring = Plan::Ring{};
				auto lands = std::size_t{ 0 };
				if (!(in >> ring.inner >> ring.width >> ring.rotation >> ring.span >> lands)) {
					return std::nullopt;
				}
				for (auto l = std::size_t{ 0 }; l < lands; l++) {
					auto land = 0;
					if (!(in >> land)) {
						return std::nullopt;
					}
					ring.lands.push_back(static_cast<Land>(land));
				}
				plan.rings.push_back(ring);
			}
		} else {
			return std::nullopt;
		}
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
			// (A plan saved before its ring was written in it : the ring of now)
			auto changed = plan->around.empty() || plan->coasts.size() != plan->isles.size();
			if (plan->around.empty()) {
				plan->around = Lands().around;
			}
			if (plan->coasts.size() != plan->isles.size()) {
				plan->coasts.clear();
				for (auto i = std::size_t{ 0 }; i < plan->isles.size(); i++) {
					plan->coasts.push_back(i < Layout().isles.size() ? Layout().isles[i].coast : BeyondNumber);
				}
			}
			// (The chunks written already)
			auto written = std::set<std::pair<int, int>>{};
			auto farthest = 0.;
			{
				std::error_code error;
				for (const auto& entry : std::filesystem::directory_iterator{ folder, error }) {
					auto cx = 0, cy = 0;
					auto rest = 0;
					const auto name = entry.path().filename().string();
					if (std::sscanf(name.c_str(), "w_%d_%d%n", &cx, &cy, &rest) == 2 && rest == static_cast<int>(name.size())) {
						written.insert({ cx, cy });
						const auto dx = cx * worldgen::Chunk + worldgen::Chunk / 2. - plan->start.first, dy = cy * worldgen::Chunk + worldgen::Chunk / 2. - plan->start.second;
						farthest = std::max(farthest, std::hypot(dx, dy));
					}
				}
			}
			// (A plan saved before the second ring : its islands added, saved again ; one inside a land : off the chunks written)
			auto with = Borders{ *plan, world.seed() };
			changed = with.addIslands(world, [&written](int cx, int cy) { return written.count({ cx, cy }) > 0; }) || changed;
			// (The lands of a pack added since : an outer ring, past every chunk written ; a ring not entered yet fitted again for the lands of now)
			if (!Lands().outer.empty() || !with.plan().rings.empty()) {
				// (Past the farthest chunk written, its region and the apron the generator reads around it)
				const auto least = static_cast<int>(farthest) + worldgen::Region + 2 * worldgen::Chunk;
				auto refused = std::string{};
				changed = with.growRings(world, [&written](int cx, int cy) { return written.count({ cx, cy }) > 0; }, least, refused) || changed;
				if (!refused.empty()) {
					std::fprintf(stderr, "Borders : no outer ring for the lands added (%s)\n", refused.c_str());
				}
			}
			if (!changed) {
				return with.plan();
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
