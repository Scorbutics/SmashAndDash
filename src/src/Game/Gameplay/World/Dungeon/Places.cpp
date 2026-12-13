#include "Places.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <vector>
#include <tuple>
#include "../Generation/Infinite.h"
#include "../Generation/Region.h"
#include "Catalog.h"
#include "Ford.h"
#include "Layout.h"
#include "Moat.h"
#include "Route.h"
#include "../Generation/Noise.h"

namespace {
	constexpr int RegionSide = 320;
	// (As InfiniteFiles : no entrance nearer to the paper)
	constexpr double AwayFromPaper = 6.;
}

namespace {
	// How far the lands reach from the start (blocks) : the ring (the base's : its outer radius), the islands past it
	int Far(const borders::Borders& b) {
		return b.plan().isles.empty() && b.plan().rings.empty() ? b.plan().outer : b.reach();
	}
	// The window of blocks looked at around the start, sampled every "step" blocks from its corner : the outer rings widen it by whole steps,
	// the blocks sampled without them sampled again (the places of the lands of before where they were)
	int Window(const borders::Borders& b, const int step) {
		const auto inner = (b.plan().isles.empty() ? b.plan().outer : b.innerReach()) + 120;
		const auto more = std::max(0, Far(b) + 120 - inner);
		return inner + (more + step - 1) / step * step;
	}
	// Open ground : out of the sea and of the moats
	bool Open(worldgen::Infinite& plain, const borders::Borders& b, const int x, const int y) {
		auto ford = false;
		return plain.ocean(x, y) == worldgen::Sea::None && (!b.hasMoats() || b.moatAt(x, y, ford) <= 0.);
	}
	// The radii of the ring of a land (from the start, blocks) : the ring of the lands', or its outer ring's
	std::pair<double, double> RadiiOf(const borders::Plan& plan, const borders::Land land) {
		for (const auto& ring : plan.rings) {
			if (std::find(ring.lands.begin(), ring.lands.end(), land) != ring.lands.end()) {
				return { static_cast<double>(ring.inner), static_cast<double>(ring.inner + ring.width) };
			}
		}
		return { static_cast<double>(plan.valley), static_cast<double>(plan.outer) };
	}
	// The island of a land, none
	const borders::Plan::Isle* IsleOf(const borders::Plan& plan, const borders::Land land) {
		for (const auto& isle : plan.isles) {
			if (isle.land == land) {
				return &isle;
			}
		}
		return nullptr;
	}
}

bool dungeon::HomeInValley() {
	// (The where= of the kind of the home land's masterpiece, Data/Dungeons : a kind of a pack that takes its place, else the base's ; read once)
	static const auto where = []() {
		try {
			const auto catalog = LoadCatalog("./Data/Dungeons");
			const auto home = borders::HomeLand();
			const auto* pack = catalog.masterpieceOf(home);
			const auto& own = pack != nullptr && !pack->where.empty() ? pack->where : catalog.of(home).where;
			return own;
		} catch (const std::exception&) {
			return std::vector<std::string>{};
		}
	}();
	// (No land : no masterpiece)
	if (borders::HomeLand() < 0 || borders::HomeLand() >= borders::LandCount()) {
		return false;
	}
	for (const auto& w : where) {
		if (w == "valley" && borders::CenterLand() >= 0) {
			return true;
		}
		if (w == "land") {
			return false;
		}
	}
	// (None : the valley, then its land)
	return borders::CenterLand() >= 0;
}

bool dungeon::Places::inside(const int rx, const int ry) const {
	return m_borders != nullptr && m_borders->landAt(rx * RegionSide + RegionSide / 2, ry * RegionSide + RegionSide / 2) != borders::Beyond();
}

dungeon::Places::Places(worldgen::Infinite& plain, const borders::Borders* borders) : m_borders(borders) {
	if (borders == nullptr) {
		return;
	}
	const auto& plan = borders->plan();
	const auto [sx, sy] = plan.start;
	const auto home = worldgen::RegionOf(sx, sy);
	m_home = { home.first, home.second };
	const auto reach = Far(*borders) / RegionSide + 2;
	// Each land but the home land (its masterpiece stands in the valley) : the region with the most of that land on
	// dry ground (100 points over it : in the land, out of the sea ; 4 at least, a land may be an island : its entrance stands there,
	// Places::stands), the nearest to the start between two as good ; a region each
	for (auto l = 0; l < borders::LandCount(); l++) {
		// (A land whose pack is gone : nothing of it placed)
		if ((l == borders::HomeLand() && HomeInValley()) || borders::IsBlank(borders::LandOf(l))) {
			continue;
		}
		const auto land = borders::LandOf(l);
		auto best = std::optional<std::tuple<int, int, std::pair<int, int>>>{};
		for (auto ry = home.second - reach; ry <= home.second + reach; ry++) {
			for (auto rx = home.first - reach; rx <= home.first + reach; rx++) {
				// (A region of the masterpiece of a land before : narrow lands may have the same best region, one would be lost)
				if (worldgen::Cell2{ rx, ry } == home || m_masterpieces.count({ rx, ry }) > 0) {
					continue;
				}
				auto ours = 0;
				for (auto i = 0; i < 100; i++) {
					const auto x = rx * RegionSide + 16 + 32 * (i % 10), y = ry * RegionSide + 16 + 32 * (i / 10);
					// (Where an entrance may stand : InfiniteFiles keeps them AwayFromPaper of the paper)
					ours += borders->landAt(x, y) == land && Open(plain, *borders, x, y) && borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper ? 1 : 0;
				}
				if (ours < 4) {
					continue;
				}
				const auto key = std::make_tuple(-ours, std::abs(rx - home.first) + std::abs(ry - home.second), std::make_pair(rx, ry));
				if (!best || key < *best) {
					best = key;
				}
			}
		}
		if (best) {
			m_masterpieces[std::get<2>(*best)] = static_cast<int>(land);
		}
	}
	// The white tower : the Blank island nearest the start, its middle on dry ground
	{
		const auto side = borders::BlankSquare * RegionSide;
		const auto qx = worldgen::FloorDiv(sx, side), qy = worldgen::FloorDiv(sy, side);
		auto best = std::optional<std::pair<long long, worldgen::Block>>{};
		for (auto j = qy - 3; j <= qy + 3; j++) {
			for (auto i = qx - 3; i <= qx + 3; i++) {
				const auto island = borders->blankIsland(i, j);
				if (!island || plain.ocean(island->first, island->second) != worldgen::Sea::None || plain.height(island->first, island->second) < 0.42) {
					continue;
				}
				const auto dx = static_cast<long long>(island->first - sx), dy = static_cast<long long>(island->second - sy);
				if (!best || dx * dx + dy * dy < best->first) {
					best = std::pair{ dx * dx + dy * dy, *island };
				}
			}
		}
		if (best) {
			m_white = best->second;
		}
	}
	// The frozen lake : the Beyond, ring after ring around the start (the nearest first, then the first along a ring), away from the paper
	const auto keep = [borders](const int x, const int y) { return borders->landAt(x, y) == borders::Beyond() && borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper; };
	for (auto ring = 1; ring <= reach + 3 && !m_lake; ring++) {
		for (auto j = -ring; j <= ring && !m_lake; j++) {
			for (auto i = -ring; i <= ring && !m_lake; i++) {
				if (std::max(std::abs(i), std::abs(j)) == ring && !inside(home.first + i, home.second + j)) {
					m_lake = LakeSite(plain, home.first + i, home.second + j, keep);
				}
			}
		}
	}
}

std::optional<worldgen::Block> dungeon::Places::hole(worldgen::Infinite& plain, const int rx, const int ry) const {
	if (m_borders == nullptr) {
		return std::nullopt;
	}
	const auto region = std::make_pair(rx, ry);
	if (const auto found = m_holes.find(region); found != m_holes.end()) {
		return found->second;
	}
	auto site = std::optional<worldgen::Block>{};
	if (region != m_home && lakeRegion() != region && whiteRegion() != region && m_masterpieces.count(region) == 0
		&& worldgen::H01(rx, ry, plain.seed() + 989) < 0.25) {
		const auto keep = [this](const int x, const int y) {
			const auto land = m_borders->landAt(x, y);
return land != borders::PaperLand() && land != borders::Valley() && m_borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper && !m_borders->blankAt(x, y);
		};
		site = HoleSite(plain, rx, ry, keep);
	}
	return m_holes[region] = site;
}

std::optional<std::pair<int, int>> dungeon::Places::whiteRegion() const {
	if (!m_white) {
		return std::nullopt;
	}
	return worldgen::RegionOf(m_white->first, m_white->second);
}

std::optional<std::pair<int, int>> dungeon::Places::lakeRegion() const {
	if (!m_lake) {
		return std::nullopt;
	}
	return worldgen::RegionOf(m_lake->middle.first, m_lake->middle.second);
}

std::optional<int> dungeon::Places::at(worldgen::Infinite& plain, const int rx, const int ry, const std::pair<int, int> home) const {
	if (std::make_pair(rx, ry) == home || lakeRegion() == std::make_pair(rx, ry)) {
		return std::nullopt;
	}
	if (whiteRegion() == std::make_pair(rx, ry)) {
		return borders::Tower();
	}
	if (inside(rx, ry)) {
		const auto found = m_masterpieces.find({ rx, ry });
		return found == m_masterpieces.end() ? std::nullopt : std::optional<int>{ found->second };
	}
	if (Chosen(rx, ry, plain.seed())) {
		return FactionOf(rx, ry);
	}
	// (A tower : the first region of its square in the Beyond that can have it)
	if (Tower(plain, rx, ry, home, [this](int x, int y) { return !inside(x, y); })) {
		return borders::Tower();
	}
	return std::nullopt;
}

std::optional<borders::Land> dungeon::Places::landOf(const int rx, const int ry) const {
	const auto found = m_masterpieces.find({ rx, ry });
	return found == m_masterpieces.end() ? std::nullopt : std::optional<borders::Land>{ static_cast<borders::Land>(found->second) };
}

bool dungeon::Places::stands(const int rx, const int ry, const int x, const int y) const {
	const auto land = landOf(rx, ry);
	return !land || (m_borders != nullptr && m_borders->landAt(x, y) == *land);
}

const std::array<std::array<std::optional<dungeon::Places::Small>, 2>, borders::MaxLands>& dungeon::Places::smalls(worldgen::Infinite& plain) const {
	if (m_smalls) {
		return *m_smalls;
	}
	m_smalls.emplace();
	if (m_borders == nullptr) {
		return *m_smalls;
	}
	const auto& plan = m_borders->plan();
	const auto [sx, sy] = plan.start;
	const auto home = worldgen::RegionOf(sx, sy);
	constexpr auto Step = 8;
	// (Away from the paper as a Croquis : out of the way of its band and its crossings)
	constexpr auto Away = 12.;
	constexpr auto InsideRegion = 24;
	constexpr auto InLand = 20;
	const auto reach = Window(*m_borders, Step);
	const auto wrap = [](double a) { return std::remainder(a, 6.283185307179586); };
	for (auto l = 0; l < borders::LandCount(); l++) {
		const auto land = borders::LandOf(l);
		if (borders::IsBlank(land)) {
			continue;
		}
		// The direction of the land (the mean of its blocks seen from the start), then its span on each side of it
		auto mx = 0., my = 0.;
		auto all = std::vector<std::pair<double, double>>{};
		auto dry = std::vector<worldgen::Block>{};
		for (auto y = sy - reach; y <= sy + reach; y += Step) {
			for (auto x = sx - reach; x <= sx + reach; x += Step) {
				if (m_borders->landAt(x, y) != land) {
					continue;
				}
				const auto a = std::atan2(y - sy, x - sx), r = std::hypot(x - sx, y - sy);
				// (Without a valley the start land wraps the disc around the start : its direction and its span are those of its sector)
				if (!(borders::CenterLand() < 0 && land == borders::LandOf(borders::StartLand()) && r < plan.valley + borders::Layout().valleyWave + borders::Paper)) {
					mx += std::cos(a);
					my += std::sin(a);
					all.emplace_back(a, r);
				}
				const auto region = worldgen::RegionOf(x, y);
				// (Inside its region : its site is looked for around it in that region, DungeonFiles SmallSiteOf ; at its edge, half the ground is
				// another region's)
				const auto inside = std::min({ worldgen::FloorMod(x, worldgen::Region), worldgen::FloorMod(y, worldgen::Region),
					worldgen::Region - 1 - worldgen::FloorMod(x, worldgen::Region), worldgen::Region - 1 - worldgen::FloorMod(y, worldgen::Region) }) >= InsideRegion;
				// (Deep in its land : not on a strip of it along a moat or a neighbour, its ground there taken by the water, the paper)
				const auto ours = [this, land](int bx, int by) {
					auto ford = false;
					return m_borders->landAt(bx, by) == land && m_borders->moatAt(bx, by, ford) <= 0.;
				};
				const auto deep = inside && ours(x - InLand, y) && ours(x + InLand, y) && ours(x, y - InLand) && ours(x, y + InLand);
				if (region != home && deep && m_masterpieces.count({ region.first, region.second }) == 0 && Open(plain, *m_borders, x, y)
					&& m_borders->paperAt(x + 0.5, y + 0.5) < -Away) {
					dry.emplace_back(x, y);
				}
			}
		}
		if (all.empty() || dry.empty()) {
			continue;
		}
		const auto middle = std::atan2(my, mx);
		auto low = 0., high = 0.;
		for (const auto& [a, r] : all) {
			low = std::min(low, wrap(a - middle));
			high = std::max(high, wrap(a - middle));
		}
		const auto [inner, outer] = RadiiOf(plan, land);
		const auto radius = (inner + outer) / 2.;
		// (An island : its two on it, either side of its middle ; their theme the coast's, out in the Beyond its own)
		if (const auto* isle = IsleOf(plan, land)) {
			const auto toward = std::atan2(static_cast<double>(sy - isle->middle.second), static_cast<double>(sx - isle->middle.first));
			// (Their themes : the land of its coast, the next one around the ring ; out in the Beyond, the first two of the ring)
			const auto index = static_cast<std::size_t>(isle - plan.isles.data());
			const auto coast = index < borders::Layout().isles.size() ? borders::Layout().isles[index].coast : -1;
			auto at = 0;
			for (auto k = 0; k < borders::RingCount(); k++) {
				at = static_cast<int>(borders::Around(k)) == coast ? k : at;
			}
			const auto themes = std::array<int, 2>{ static_cast<int>(borders::Around(at)), static_cast<int>(borders::Around((at + 1) % borders::RingCount())) };
			auto chosen = std::array<std::optional<Small>, 2>{};
			for (std::size_t i = 0; i < 2; i++) {
				const auto a = toward + (i == 0 ? 1.2 : -1.2);
				const auto tx = isle->middle.first + isle->radius * 0.5 * std::cos(a), ty = isle->middle.second + isle->radius * 0.5 * std::sin(a);
				auto best = std::optional<std::pair<double, worldgen::Block>>{};
				for (const auto& b : dry) {
					if (i == 1 && chosen[0] && std::hypot(b.first - chosen[0]->entrance.first, b.second - chosen[0]->entrance.second) < 80.) {
						continue;
					}
					const auto d = std::hypot(b.first - tx, b.second - ty);
					if (!best || d < best->first) {
						best = std::pair{ d, b };
					}
				}
				if (best) {
					chosen[i] = Small{ best->second, themes[i] };
				}
			}
			(*m_smalls)[static_cast<std::size_t>(l)] = chosen;
			continue;
		}
		// The neighbour on each side : the land past its paper there
		const auto neighbour = [&](double side) {
			for (auto out = borders::Paper + 4.; out < borders::Paper + 60.; out += 4.) {
				const auto a = middle + side + (side < 0. ? -out : out) / radius;
				const auto found = m_borders->landAt(sx + static_cast<int>(radius * std::cos(a)), sy + static_cast<int>(radius * std::sin(a)));
if (borders::IsLand(found) && found != land) {
					return static_cast<int>(found);
				}
			}
			return -1;
		};
		auto chosen = std::array<std::optional<Small>, 2>{};
		const auto sides = std::array<double, 2>{ low, high };
		for (std::size_t i = 0; i < 2; i++) {
			// (No neighbour, a land alone in the ring : its own theme ; the abilities of the factions not there, the pack's to give)
			const auto next = neighbour(sides[i]);
			const auto theme = next >= 0 ? next : static_cast<int>(land);
			const auto a = middle + sides[i] * 0.6;
			const auto tx = sx + radius * std::cos(a), ty = sy + radius * std::sin(a);
			auto best = std::optional<std::pair<double, worldgen::Block>>{};
			for (const auto& b : dry) {
				const auto d = std::hypot(b.first - tx, b.second - ty);
				if (i == 1 && chosen[0] && std::hypot(b.first - chosen[0]->entrance.first, b.second - chosen[0]->entrance.second) < 80.) {
					continue;
				}
				if (!best || d < best->first) {
					best = std::pair{ d, b };
				}
			}
			if (best && theme >= 0) {
				chosen[i] = Small{ best->second, theme };
			}
		}
		// The first one : the nearest to where the valley comes into the land (its Croquis, the first met)
		const auto in = m_borders->entryOf(land);
		if (in && chosen[0] && chosen[1]) {
			const auto far = [&](const Small& s) { return std::hypot(s.entrance.first - in->at.first, s.entrance.second - in->at.second); };
			if (far(*chosen[1]) < far(*chosen[0])) {
				std::swap(chosen[0], chosen[1]);
			}
		}
		(*m_smalls)[static_cast<std::size_t>(l)] = chosen;
	}
	return *m_smalls;
}

const std::array<std::array<std::optional<worldgen::Block>, dungeon::Places::Neutrals>, borders::MaxLands>& dungeon::Places::neutrals(worldgen::Infinite& plain) const {
	if (m_neutrals) {
		return *m_neutrals;
	}
	m_neutrals.emplace();
	if (m_borders == nullptr) {
		return *m_neutrals;
	}
	const auto& plan = m_borders->plan();
	const auto [sx, sy] = plan.start;
	const auto home = worldgen::RegionOf(sx, sy);
	const auto& smalls = this->smalls(plain);
	constexpr auto Step = 8;
	constexpr auto Away = 12.;
	const auto reach = Window(*m_borders, Step);
	for (auto l = 0; l < borders::LandCount(); l++) {
		const auto land = borders::LandOf(l);
		if (borders::IsBlank(land)) {
			continue;
		}
		auto mx = 0., my = 0.;
		auto dry = std::vector<worldgen::Block>{};
		for (auto y = sy - reach; y <= sy + reach; y += Step) {
			for (auto x = sx - reach; x <= sx + reach; x += Step) {
				if (m_borders->landAt(x, y) != land) {
					continue;
				}
				const auto a = std::atan2(y - sy, x - sx);
				mx += std::cos(a);
				my += std::sin(a);
				const auto region = worldgen::RegionOf(x, y);
				const auto nearSmall = std::any_of(smalls[static_cast<std::size_t>(l)].begin(), smalls[static_cast<std::size_t>(l)].end(), [x = x, y = y](const std::optional<Small>& s) {
					return s && std::hypot(s->entrance.first - x, s->entrance.second - y) < 60.;
				});
				if (region != home && m_masterpieces.count({ region.first, region.second }) == 0 && !nearSmall && Open(plain, *m_borders, x, y)
					&& m_borders->paperAt(x + 0.5, y + 0.5) < -Away) {
					dry.emplace_back(x, y);
				}
			}
		}
		if (dry.empty()) {
			continue;
		}
		const auto middle = std::atan2(my, mx);
		// (The outpost : 50 blocks inside from the way out of the land to the Beyond ; the camp : the middle of the land)
		auto targets = std::array<std::pair<double, double>, Neutrals>{};
		// (A land of an outer ring : its edges are the ring's, its way out the outer edge of its ring)
		const auto [inner, outer] = RadiiOf(plan, land);
		const auto out = std::find_if(plan.crossings.begin(), plan.crossings.end(), [land](const borders::Crossing& c) {
			return (c.line == 1 || borders::RingPart(c.line) == 1) && c.a == land;
		});
		const auto radius = (inner + outer) / 2.;
		if (out != plan.crossings.end()) {
			const auto d = std::max(1., std::hypot(out->at.first - sx, out->at.second - sy));
			targets[0] = { out->at.first - (out->at.first - sx) / d * 50., out->at.second - (out->at.second - sy) / d * 50. };
		} else {
			targets[0] = { sx + outer * 0.8 * std::cos(middle), sy + outer * 0.8 * std::sin(middle) };
		}
		targets[1] = { sx + radius * std::cos(middle), sy + radius * std::sin(middle) };
		{
			const auto a = middle + 0.35, r = inner + (outer - inner) * 0.8;
			targets[2] = { sx + r * std::cos(a), sy + r * std::sin(a) };
		}
		// (An island : the outpost on the side of its coast, the camp in its middle, the third across it)
		if (const auto* isle = IsleOf(plan, land)) {
			const auto toward = std::atan2(static_cast<double>(sy - isle->middle.second), static_cast<double>(sx - isle->middle.first));
			const auto mx = static_cast<double>(isle->middle.first), my = static_cast<double>(isle->middle.second), r = isle->radius * 0.6;
			targets[0] = { mx + r * std::cos(toward), my + r * std::sin(toward) };
			targets[1] = { mx, my };
			targets[2] = { mx + r * std::cos(toward + 2.4), my + r * std::sin(toward + 2.4) };
		}
		auto& chosen = (*m_neutrals)[static_cast<std::size_t>(l)];
		for (std::size_t k = 0; k < Neutrals; k++) {
			auto best = std::optional<std::pair<double, worldgen::Block>>{};
			for (const auto& b : dry) {
				if (std::any_of(chosen.begin(), chosen.begin() + static_cast<std::ptrdiff_t>(k), [&b](const std::optional<worldgen::Block>& other) {
						return other && std::hypot(b.first - other->first, b.second - other->second) < 80.;
					})) {
					continue;
				}
				const auto d = std::hypot(b.first - targets[k].first, b.second - targets[k].second);
				if (!best || d < best->first) {
					best = std::pair{ d, b };
				}
			}
			if (best) {
				chosen[k] = best->second;
			}
		}
	}
	return *m_neutrals;
}

const std::array<std::optional<worldgen::Block>, dungeon::Places::Neutrals>& dungeon::Places::valleyNeutrals(worldgen::Infinite& plain) const {
	if (m_valleyNeutrals) {
		return *m_valleyNeutrals;
	}
	m_valleyNeutrals.emplace();
	// (No valley : none, the start land has those of a land)
	if (!borders::HasValley()) {
		return *m_valleyNeutrals;
	}
	if (m_borders == nullptr) {
		return *m_valleyNeutrals;
	}
	const auto& plan = m_borders->plan();
	const auto [sx, sy] = plan.start;
	constexpr auto Step = 6;
	constexpr auto Away = 12.;
	// (Away from the village of the start and from its paper, on dry ground of the valley)
	constexpr auto FromVillage = 70.;
	auto dry = std::vector<worldgen::Block>{};
	for (auto y = sy - plan.valley - 40; y <= sy + plan.valley + 40; y += Step) {
		for (auto x = sx - plan.valley - 40; x <= sx + plan.valley + 40; x += Step) {
if (m_borders->landAt(x, y) == borders::Valley() && plain.ocean(x, y) == worldgen::Sea::None && m_borders->paperAt(x + 0.5, y + 0.5) < -Away
				&& std::hypot(x - sx, y - sy) > FromVillage) {
				dry.emplace_back(x, y);
			}
		}
	}
	if (dry.empty()) {
		return *m_valleyNeutrals;
	}
	// The outpost : 40 blocks inside from the nearest way out of the valley ; the camp : across the valley from it ; the lookout : to its side
	const auto out = std::min_element(plan.crossings.begin(), plan.crossings.end(), [sx = sx, sy = sy](const borders::Crossing& a, const borders::Crossing& b) {
		return (a.line == 0 ? 0 : 1) * 1e9 + std::hypot(a.at.first - sx, a.at.second - sy) < (b.line == 0 ? 0 : 1) * 1e9 + std::hypot(b.at.first - sx, b.at.second - sy);
	});
	auto toward = 0.;
	if (out != plan.crossings.end()) {
		toward = std::atan2(out->at.second - sy, out->at.first - sx);
	}
	const auto r = plan.valley * 0.75;
	auto targets = std::array<std::pair<double, double>, Neutrals>{};
	targets[0] = { sx + (plan.valley - 40.) * std::cos(toward), sy + (plan.valley - 40.) * std::sin(toward) };
	targets[1] = { sx + r * std::cos(toward + 3.14159), sy + r * std::sin(toward + 3.14159) };
	targets[2] = { sx + r * std::cos(toward + 1.5708), sy + r * std::sin(toward + 1.5708) };
	auto& chosen = *m_valleyNeutrals;
	for (std::size_t k = 0; k < Neutrals; k++) {
		auto best = std::optional<std::pair<double, worldgen::Block>>{};
		for (const auto& b : dry) {
			if (std::any_of(chosen.begin(), chosen.begin() + static_cast<std::ptrdiff_t>(k), [&b](const std::optional<worldgen::Block>& other) {
					return other && std::hypot(b.first - other->first, b.second - other->second) < 60.;
				})) {
				continue;
			}
			const auto d = std::hypot(b.first - targets[k].first, b.second - targets[k].second);
			if (!best || d < best->first) {
				best = std::pair{ d, b };
			}
		}
		if (best) {
			chosen[k] = best->second;
		}
	}
	return *m_valleyNeutrals;
}

const std::array<std::optional<worldgen::Block>, borders::MaxLands>& dungeon::Places::peaks(worldgen::Infinite& plain) const {
	if (m_peaks) {
		return *m_peaks;
	}
	m_peaks.emplace();
	if (m_borders == nullptr) {
		return *m_peaks;
	}
	const auto& plan = m_borders->plan();
	const auto [sx, sy] = plan.start;
	const auto home = worldgen::RegionOf(sx, sy);
	constexpr auto Step = 8;
	const auto reach = Window(*m_borders, Step);
	for (auto l = 0; l < borders::LandCount(); l++) {
		const auto land = borders::LandOf(l);
		if (borders::IsBlank(land)) {
			continue;
		}
		// (A peak with a ring : the highest ground with room for its whole ring, else for the least of it, else the highest : rings)
		const auto& kind = borders::PeakKindOf(land);
		const auto ring = kind.ring();
		auto candidates = std::vector<std::pair<double, worldgen::Block>>{};
		for (auto y = sy - reach; y <= sy + reach; y += Step) {
			for (auto x = sx - reach; x <= sx + reach; x += Step) {
				if (m_borders->landAt(x, y) != land) {
					continue;
				}
				const auto r = worldgen::RegionOf(x, y);
				const auto region = std::make_pair(r.first, r.second);
				if (r == home || m_masterpieces.count(region) > 0 || !Open(plain, *m_borders, x, y)
					|| m_borders->paperAt(x + 0.5, y + 0.5) > -20.) {
					continue;
				}
				candidates.emplace_back(plain.height(x, y), worldgen::Block{ x, y });
			}
		}
		// (The highest first ; the same height : the first sampled)
		std::stable_sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
		auto best = std::optional<worldgen::Block>{};
		auto fallback = std::optional<worldgen::Block>{};
		for (const auto& [h, at] : candidates) {
			if (!Joined(plain, at.first, at.second)) {
				continue;
			}
			if (!ring) {
				best = at;
				break;
			}
			const auto room = roomAt(plain, kind, at, nullptr);
			if (room >= RingRoom(kind, kind.radius)) {
				best = at;
				break;
			}
			if (!fallback && room >= RingRoom(kind, kind.least)) {
				fallback = at;
			}
		}
		if (!best && ring) {
			best = fallback;
			for (std::size_t k = 0; k < candidates.size() && !best; k++) {
				if (Joined(plain, candidates[k].second.first, candidates[k].second.second)) {
					best = candidates[k].second;
				}
			}
		}
		if (best) {
			(*m_peaks)[static_cast<std::size_t>(l)] = *best;
		}
	}
	return *m_peaks;
}

std::optional<worldgen::Block> dungeon::Places::beyondPeak(worldgen::Infinite& plain, const int sx, const int sy) const {
	const auto key = std::make_pair(sx, sy);
	if (const auto found = m_beyondPeaks.find(key); found != m_beyondPeaks.end()) {
		return found->second;
	}
	auto best = std::optional<std::pair<double, worldgen::Block>>{};
	if (m_borders != nullptr) {
		// (16 samples a region : the square only chooses its region, the generator its summit there, InfiniteFiles ; a square is asked as the
		// season of its first region is, on the main thread : the height first, the borders only for a better one)
		constexpr auto Step = RegionSide / 4;
		for (auto ry = sy * BeyondPeaks; ry < (sy + 1) * BeyondPeaks; ry++) {
			for (auto rx = sx * BeyondPeaks; rx < (sx + 1) * BeyondPeaks; rx++) {
				const auto region = std::make_pair(rx, ry);
				if (region == m_home || lakeRegion() == region || whiteRegion() == region || inside(rx, ry)) {
					continue;
				}
				for (auto y = ry * RegionSide + Step / 2; y < (ry + 1) * RegionSide; y += Step) {
					for (auto x = rx * RegionSide + Step / 2; x < (rx + 1) * RegionSide; x += Step) {
						// (The land's height, not the villages' levelling : no village cell is made for it)
						const auto h = plain.landHeight(x, y);
						if ((best && h <= best->first) || plain.ocean(x, y) != worldgen::Sea::None || m_borders->landAt(x, y) != borders::Beyond() || m_borders->blankAt(x, y)
							|| m_borders->paperAt(x + 0.5, y + 0.5) > -20.) {
							continue;
						}
						if ((!best || h > best->first) && Joined(plain, x, y)) {
							best = std::pair{ h, worldgen::Block{ x, y } };
						}
					}
				}
			}
		}
	}
	return m_beyondPeaks[key] = best ? std::optional<worldgen::Block>{ best->second } : std::nullopt;
}

bool dungeon::Places::Joined(worldgen::Infinite& plain, const int x, const int y) {
	// (4 blocks apart, the land well above its sand : the terrain's thin fringes of water and sand cut what a coarser look joins)
	constexpr auto Step = 4;
	constexpr auto Cells = RegionSide / Step;
	const auto region = worldgen::RegionOf(x, y);
	const auto x0 = region.first * RegionSide, y0 = region.second * RegionSide;
	const auto land = [&](const int i, const int j) {
		const auto bx = x0 + i * Step + Step / 2, by = y0 + j * Step + Step / 2;
		return plain.ocean(bx, by) == worldgen::Sea::None && plain.height(bx, by) >= 0.445;
	};
	auto seen = std::vector<bool>(static_cast<std::size_t>(Cells * Cells), false);
	auto todo = std::vector<std::pair<int, int>>{ { (x - x0) / Step, (y - y0) / Step } };
	seen[static_cast<std::size_t>(todo[0].second * Cells + todo[0].first)] = true;
	while (!todo.empty()) {
		const auto [i, j] = todo.back();
		todo.pop_back();
		if (i == 0 || j == 0 || i == Cells - 1 || j == Cells - 1) {
			return true;
		}
		for (const auto& [di, dj] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } }) {
			const auto ni = i + di, nj = j + dj;
			if (!seen[static_cast<std::size_t>(nj * Cells + ni)] && land(ni, nj)) {
				seen[static_cast<std::size_t>(nj * Cells + ni)] = true;
				todo.emplace_back(ni, nj);
			}
		}
	}
	return false;
}

int dungeon::Places::peakAt(worldgen::Infinite& plain, const int rx, const int ry) const {
	const auto& all = peaks(plain);
	for (auto l = 0; l < borders::LandCount(); l++) {
		const auto& p = all[static_cast<std::size_t>(l)];
		if (p && worldgen::RegionOf(p->first, p->second) == worldgen::Cell2{ rx, ry }) {
			return l;
		}
	}
return beyondOf(plain, rx, ry) ? static_cast<int>(borders::Beyond()) : -1;
}

int dungeon::Places::iceCaveAt(worldgen::Infinite& plain, const int rx, const int ry) const {
	const auto land = peakAt(plain, rx, ry);
	if (land == static_cast<int>(borders::Beyond())) {
		return land;
	}
	const auto& kind = borders::PeakKindOf(borders::LandOf(land));
	return land >= 0 && borders::IsLand(borders::LandOf(land)) && kind.snow && kind.cave ? land : -1;
}

std::optional<worldgen::Block> dungeon::Places::beyondOf(worldgen::Infinite& plain, const int rx, const int ry) const {
	const auto key = std::make_pair(rx, ry);
	if (const auto found = m_beyondOf.find(key); found != m_beyondOf.end()) {
		return found->second;
	}
	auto best = std::optional<worldgen::Block>{};
	if (m_borders != nullptr && !inside(rx, ry) && key != m_home && lakeRegion() != key && whiteRegion() != key) {
		// (The squares of the regions around : a summit's reach is less than a region)
		auto squares = std::set<std::pair<int, int>>{};
		for (auto j = -1; j <= 1; j++) {
			for (auto i = -1; i <= 1; i++) {
				squares.emplace(worldgen::FloorDiv(rx + i, BeyondPeaks), worldgen::FloorDiv(ry + j, BeyondPeaks));
			}
		}
		auto nearest = static_cast<double>(BeyondReach);
		for (const auto& [sx, sy] : squares) {
			const auto top = beyondPeak(plain, sx, sy);
			if (!top) {
				continue;
			}
			// (Its distance to the region : 0 inside it)
			const auto dx = std::max({ rx * RegionSide - top->first, 0, top->first - ((rx + 1) * RegionSide - 1) });
			const auto dy = std::max({ ry * RegionSide - top->second, 0, top->second - ((ry + 1) * RegionSide - 1) });
			const auto d = std::hypot(dx, dy);
			if (d < nearest) {
				nearest = d;
				best = top;
			}
		}
	}
	return m_beyondOf[key] = best;
}

std::optional<worldgen::Block> dungeon::Places::summitOf(worldgen::Infinite& plain, const int rx, const int ry) const {
	const auto land = peakAt(plain, rx, ry);
	if (land < 0) {
		return std::nullopt;
	}
	if (land < borders::LandCount()) {
		return peaks(plain)[static_cast<std::size_t>(land)];
	}
	return beyondOf(plain, rx, ry);
}

int dungeon::Places::smallLevel(worldgen::Infinite& plain, const int land) const {
	if (m_borders == nullptr) {
		return 3;
	}
	// (Its bank where the way in comes : the side of the land)
	if (const auto c = m_borders->entryOf(borders::LandOf(land))) {
		const auto& bank = static_cast<int>(c->b) == land ? c->stoneB : c->stoneA;
		return std::max(3, plain.zoneLevel(worldgen::FloorDiv(bank.first, worldgen::Chunk), worldgen::FloorDiv(bank.second, worldgen::Chunk)));
	}
	return 3;
}

std::optional<worldgen::Infinite::Peak> dungeon::Places::peakOf(worldgen::Infinite& plain, const int rx, const int ry) const {
	const auto land = peakAt(plain, rx, ry);
	if (land < 0) {
		return std::nullopt;
	}
const auto beyond = land == static_cast<int>(borders::Beyond());
	// (Its kind : its eternal snow or none)
	const auto snow = beyond || borders::PeakKindOf(borders::LandOf(land)).snow;
	return worldgen::Infinite::Peak{ *summitOf(plain, rx, ry), beyond ? BeyondRise : 5, beyond ? BeyondRing : 14, beyond ? BeyondZone : 0, beyond ? BeyondSnow : snow ? LandSnow : 0 };
}

namespace {
	// The inner edge of the band of a ring along an angle from its summit (waving kind.wave of its radius)
	double BandEdge(const dungeon::Places::Ring& ring, const double angle, const std::int64_t seed) {
		const auto n = worldgen::ValueNoise(50. + 3. * std::cos(angle), 50. + 3. * std::sin(angle), seed + 7411);
		return ring.radius * (1. + ring.kind.wave * (2. * n - 1.));
	}
}

bool dungeon::Places::BandAt(const Ring& ring, const int x, const int y, const std::int64_t seed) {
	if (ring.radius <= 0) {
		return false;
	}
	const auto dx = static_cast<double>(x - ring.summit.first), dy = static_cast<double>(y - ring.summit.second);
	const auto d = std::hypot(dx, dy);
	if (d < ring.radius * (1. - ring.kind.wave) - 1. || d > ring.radius * (1. + ring.kind.wave) + ring.kind.width + 1.) {
		return false;
	}
	const auto edge = BandEdge(ring, std::atan2(dy, dx), seed);
	return d >= edge && d < edge + ring.kind.width;
}

namespace {
	constexpr double Turn = 6.283185307179586;
	// (The side of a block along the stream, the distance across it : from the summit along the angle of the spring)
	std::pair<double, double> AlongStream(const dungeon::Places::Ring& ring, const int x, const int y) {
		const auto dx = static_cast<double>(x - ring.summit.first), dy = static_cast<double>(y - ring.summit.second);
		const auto c = std::cos(ring.spring), s = std::sin(ring.spring);
		return { dx * c + dy * s, dy * c - dx * s };
	}

	// Its meanders : how far its middle is off the straight way, "along" blocks out from the band (two waves, their phases from its summit ;
	// straight where it meets the band, Bend blocks to sway in), and its slope there
	constexpr double Sway = 2.6, Wave = 13., Bend = 4.;
	std::pair<double, double> Meander(const dungeon::Places::Ring& ring, const double along, const std::int64_t seed) {
		const auto a = worldgen::H01(ring.summit.first, ring.summit.second, seed + 7461) * Turn;
		const auto b = worldgen::H01(ring.summit.second, ring.summit.first, seed + 7487) * Turn;
		const auto w = Turn / Wave;
		const auto t = std::max(along, 0.);
		const auto wave = std::sin(w * t + a) - std::sin(a) + 0.45 * (std::sin(2.3 * w * t + b) - std::sin(b));
		const auto slope = w * std::cos(w * t + a) + 0.45 * 2.3 * w * std::cos(2.3 * w * t + b);
		const auto in = std::min(t / Bend, 1.);
		return { Sway * wave * in, along <= 0. ? 0. : Sway * (slope * in + (t < Bend ? wave / Bend : 0.)) };
	}
}

bool dungeon::Places::StreamAt(const Ring& ring, const int x, const int y, const std::int64_t seed) {
	if (ring.radius <= 0 || ring.kind.stream <= 0 || BandAt(ring, x, y, seed)) {
		return false;
	}
	const auto [along, across] = AlongStream(ring, x, y);
	const auto edge = BandEdge(ring, ring.spring, seed) + ring.kind.width;
	if (along < edge - 2. || along > edge + ring.kind.stream) {
		return false;
	}
	// (About 3 blocks wide across its way, on its bends too)
	const auto [middle, slope] = Meander(ring, along - edge, seed);
	return std::abs(across - middle) <= 1.4 * std::sqrt(1. + slope * slope);
}

bool dungeon::Places::OpenAt(const Ring& ring, const int x, const int y, const std::int64_t seed) {
	if (ring.kind.stream <= 0 || !BandAt(ring, x, y, seed)) {
		return false;
	}
	const auto dx = static_cast<double>(x - ring.summit.first), dy = static_cast<double>(y - ring.summit.second);
	auto turn = std::fmod(std::atan2(dy, dx) - ring.spring + Turn * 1.5, Turn) - Turn / 2.;
	return std::abs(turn) * std::hypot(dx, dy) <= ring.kind.opens + 0.5;
}

int dungeon::Places::PitAt(const Ring& ring, const int x, const int y, const std::int64_t seed) {
	if (ring.radius <= 0 || ring.kind.pit <= 0.) {
		return 0;
	}
	const auto dx = x - ring.pit.first, dy = y - ring.pit.second;
	const auto d = std::hypot(dx, dy);
	if (d > (ring.kind.pit + ring.kind.rim) * 1.25) {
		return 0;
	}
	const auto a = std::atan2(dy, dx);
	const auto p = worldgen::H01(ring.summit.first, ring.summit.second, seed + 7523) * Turn;
	const auto q = worldgen::H01(ring.summit.second, ring.summit.first, seed + 7541) * Turn;
	const auto pool = ring.kind.pit * (1. + 0.14 * std::sin(3. * a + p) + 0.07 * std::sin(5. * a + q));
	const auto rim = pool + ring.kind.rim * (1. + 0.2 * std::sin(2. * a + q) + 0.1 * std::sin(7. * a + p));
	return d < pool ? 1 : d < rim ? 2 : 0;
}

double dungeon::Places::roomAt(worldgen::Infinite& plain, const borders::PeakKind& kind, const worldgen::Block& top, std::string* why) const {
	const auto& small = smalls(plain);
	const auto& neutral = neutrals(plain);
	const auto& valley = valleyNeutrals(plain);
	const auto [sx, sy] = top;
	// The room around the summit : the outer edge of the ring short of what must stay out of it
	auto room = (kind.radius * (1. + kind.wave)) + kind.width;
	auto limit = std::string{};
	const auto shorter = [&](const double r, const char* what) {
		if (r < room) {
			room = r;
			limit = what;
		}
	};
	const char* what = "";
	const auto keep = [&](const worldgen::Block& b, const double margin) {
		shorter(std::hypot(static_cast<double>(b.first - sx), static_cast<double>(b.second - sy)) - margin, what);
	};
	what = "a small dungeon";
	for (const auto& lands : small) {
		for (const auto& s : lands) {
			if (s) {
				keep(s->entrance, 10.);
			}
		}
	}
	what = "a neutral structure";
	for (const auto& lands : neutral) {
		for (const auto& n : lands) {
			if (n) {
				keep(*n, 14.);
			}
		}
	}
	for (const auto& n : valley) {
		if (n) {
			keep(*n, 14.);
		}
	}
	// (A masterpiece : its entrance anywhere in its region)
	for (const auto& [region, faction] : m_masterpieces) {
		const auto dx = std::max({ region.first * RegionSide - sx, 0, sx - ((region.first + 1) * RegionSide - 1) });
		const auto dy = std::max({ region.second * RegionSide - sy, 0, sy - ((region.second + 1) * RegionSide - 1) });
		shorter(std::hypot(dx, dy) - 12., "a masterpiece");
	}
	// (A village : its streets and its houses, a city the widest)
	what = "a village";
	const auto ci = worldgen::FloorDiv(sx, worldgen::VillageCell), cj = worldgen::FloorDiv(sy, worldgen::VillageCell);
	for (auto j = cj - 1; j <= cj + 1; j++) {
		for (auto i = ci - 1; i <= ci + 1; i++) {
			if (const auto* v = plain.village(i, j)) {
				keep(v->v.center, 56.);
			}
		}
	}
	// (The paper : its crossings, its Etudes)
	what = "the paper";
	const auto far = static_cast<int>(std::ceil(room)) + 8;
	for (auto y = sy - far; y <= sy + far; y += 2) {
		for (auto x = sx - far; x <= sx + far; x += 2) {
			if (m_borders->paperAt(x + 0.5, y + 0.5) > -8.) {
				keep({ x, y }, 2.);
			}
		}
	}
	if (why != nullptr) {
		*why = limit;
	}
	return room;
}

void dungeon::Places::springOf(worldgen::Infinite& plain, Ring& ring) const {
	// The first of 16 ways around (from a turn of its dice) whose stream and spring are on the land, off the paper, the villages, the dungeons
	// and the structures ; none : the first (tools/route-lab ring says it)
	const auto& small = smalls(plain);
	const auto& neutral = neutrals(plain);
	const auto [sx, sy] = ring.summit;
	const auto free = [&](const int x, const int y) {
		// (Off the lakes too : the terrain's water under 0.40 of height, Terrain::classify)
		if (plain.groundAt(x, y) != "land" || plain.height(x, y) < 0.45 || m_borders->paperAt(x + 0.5, y + 0.5) > -8.) {
			return false;
		}
		const auto near = [&](const worldgen::Block& b, const double margin) { return std::hypot(static_cast<double>(b.first - x), static_cast<double>(b.second - y)) < margin; };
		for (const auto& lands : small) {
			for (const auto& s : lands) {
				if (s && near(s->entrance, 8.)) {
					return false;
				}
			}
		}
		for (const auto& lands : neutral) {
			for (const auto& n : lands) {
				if (n && near(*n, 10.)) {
					return false;
				}
			}
		}
		const auto ci = worldgen::FloorDiv(x, worldgen::VillageCell), cj = worldgen::FloorDiv(y, worldgen::VillageCell);
		for (auto j = cj - 1; j <= cj + 1; j++) {
			for (auto i = ci - 1; i <= ci + 1; i++) {
				if (const auto* v = plain.village(i, j); v && near(v->v.center, 50.)) {
					return false;
				}
			}
		}
		return true;
	};
	constexpr auto Ways = 16;
	const auto first = worldgen::H01(sx, sy, plain.seed() + 7457);
	const auto at = [&](const double angle) {
		auto way = ring;
		way.spring = angle;
		const auto edge = RingRoom(way.kind, way.radius);
		const auto reach = edge + ring.kind.stream + 2.;
		for (auto y = static_cast<int>(sy - reach) - 1; y <= sy + reach + 1; y++) {
			for (auto x = static_cast<int>(sx - reach) - 1; x <= sx + reach + 1; x++) {
				if (StreamAt(way, x, y, plain.seed()) && !free(x, y)) {
					return false;
				}
			}
		}
		return true;
	};
	ring.spring = first * Turn;
	for (auto k = 0; k < Ways; k++) {
		const auto angle = std::fmod(first + static_cast<double>(k) / Ways, 1.) * Turn;
		if (at(angle)) {
			ring.spring = angle;
			break;
		}
	}
	// (Its spring : the middle of its way a block before its end, a block of the stream whatever the rounding)
	const auto edge = BandEdge(ring, ring.spring, plain.seed()) + ring.kind.width + ring.kind.stream - 1.;
	const auto off = Meander(ring, ring.kind.stream - 1., plain.seed()).first;
	const auto c = std::cos(ring.spring), s = std::sin(ring.spring);
	ring.source = { sx + static_cast<int>(std::lround(edge * c - off * s)), sy + static_cast<int>(std::lround(edge * s + off * c)) };
}

void dungeon::Places::pitOf(worldgen::Infinite& plain, Ring& ring) const {
	// The ways around (16, from a turn of its dice) and how far (3 to 7 blocks) : the one whose pit lies the most on the level of the
	// summit, within the top of the peak (its rings rise around the summit : Infinite::peakRise, 14 blocks, the level before it here)
	const auto [sx, sy] = ring.summit;
	const auto level = plain.classify(sx, sy).level;
	const auto first = worldgen::H01(sy, sx, plain.seed() + 7559);
	constexpr auto Ways = 16;
	constexpr auto Top = 13.;
	auto best = -1;
	for (auto far = 3; far <= 7; far++) {
		for (auto k = 0; k < Ways; k++) {
			const auto angle = std::fmod(first + static_cast<double>(k) / Ways, 1.) * Turn;
			auto way = ring;
			way.pit = { sx + 0.5 + far * std::cos(angle), sy + 0.5 + far * std::sin(angle) };
			// (Its middle off the summit and the blocks beside it : the way up goes there)
			auto score = 0;
			for (auto dy = -1; dy <= 1; dy++) {
				for (auto dx = -1; dx <= 1; dx++) {
					score -= PitAt(way, sx + dx, sy + dy, plain.seed()) == 1 ? 1000 : 0;
				}
			}
			const auto r = static_cast<int>((ring.kind.pit + ring.kind.rim) * 1.25) + 1;
			for (auto y = static_cast<int>(way.pit.second) - r; y <= way.pit.second + r; y++) {
				for (auto x = static_cast<int>(way.pit.first) - r; x <= way.pit.first + r; x++) {
					if (PitAt(way, x, y, plain.seed()) == 0) {
						continue;
					}
					const auto cell = plain.classify(x, y);
					score += std::hypot(x - sx, y - sy) < Top && cell.level == level && cell.ground == worldgen::Ground::Grass ? 1 : -2;
				}
			}
			if (score > best) {
				best = score;
				ring.pit = way.pit;
			}
		}
	}
}

const std::vector<dungeon::Places::Ring>& dungeon::Places::rings(worldgen::Infinite& plain) const {
	if (m_rings) {
		return *m_rings;
	}
	m_rings.emplace();
	if (m_borders == nullptr) {
		return *m_rings;
	}
	const auto& tops = peaks(plain);
	for (auto l = 0; l < borders::LandCount(); l++) {
		const auto& top = tops[static_cast<std::size_t>(l)];
		const auto& kind = borders::PeakKindOf(borders::LandOf(l));
		if (!top || !kind.ring()) {
			continue;
		}
		auto limit = std::string{};
		const auto room = roomAt(plain, kind, *top, &limit);
		const auto radius = static_cast<int>(std::floor((room - kind.width) / (1. + kind.wave)));
		auto ring = Ring{ *top, radius >= kind.least ? std::min(radius, kind.radius) : 0, l, limit };
		ring.kind = kind;
		if (ring.radius > 0) {
			if (kind.stream > 0) {
				springOf(plain, ring);
			}
			if (kind.pit > 0.) {
				pitOf(plain, ring);
			}
		}
		m_rings->push_back(ring);
	}
	return *m_rings;
}

std::string dungeon::PlacesMissing(const borders::Plan& plan, worldgen::Infinite& world) {
	const auto b = borders::Borders{ plan, world.seed() };
	const auto places = Places{ world, &b };
	auto missing = std::string{};
	const auto add = [&missing](const std::string& what) {
		missing += (missing.empty() ? "" : ", ") + what;
	};
	// (A land of the outer rings with no ring yet : nowhere, nothing of it asked)
	const auto nowhere = [&plan](const int l) {
		return borders::IsBlank(borders::LandOf(l)) || (borders::IsOuter(borders::LandOf(l)) && std::none_of(plan.rings.begin(), plan.rings.end(), [l](const borders::Plan::Ring& ring) {
			return std::find(ring.lands.begin(), ring.lands.end(), borders::LandOf(l)) != ring.lands.end();
		}));
	};
	auto placed = borders::LandCount() - (HomeInValley() ? 1 : 0);
	for (auto l = 0; l < borders::LandCount(); l++) {
		placed -= nowhere(l) ? 1 : 0;
	}
	if (places.masterpieces().size() != static_cast<std::size_t>(placed)) {
		add("a masterpiece");
	}
	const auto& smalls = places.smalls(world);
	const auto& neutrals = places.neutrals(world);
	const auto& peaks = places.peaks(world);
	for (auto l = 0; l < borders::LandCount(); l++) {
		if (nowhere(l)) {
			continue;
		}
		const auto at = static_cast<std::size_t>(l);
		const auto land = " of land " + std::to_string(l);
		if (!smalls[at][0] || !smalls[at][1]) {
			add("a small dungeon" + land);
		}
		if (std::any_of(neutrals[at].begin(), neutrals[at].end(), [](const auto& n) { return !n; })) {
			add("a neutral structure" + land);
		}
		if (!peaks[at]) {
			add("the peak" + land);
		}
	}
	const auto& valley = places.valleyNeutrals(world);
	if (borders::HasValley() && std::any_of(valley.begin(), valley.end(), [](const auto& n) { return !n; })) {
		add("a structure of the valley");
	}
	return missing.empty() ? missing : "no room for " + missing;
}

void dungeon::UsePlacesCheck() {
	borders::SetPlanCheck(PlacesMissing);
	// (An outer ring : room for the places of its lands, and its route finished from the start of each faction, as the route lab asks)
	borders::SetRingCheck([](const borders::Plan& plan, worldgen::Infinite& world) {
		if (auto missing = PlacesMissing(plan, world); !missing.empty()) {
			return missing;
		}
		const auto route = route::Of(plan, route::Rules{});
		for (auto f = 0; f < borders::LandCount(); f++) {
			if (borders::IsBlank(borders::LandOf(f))) {
				continue;
			}
			const auto walk = route::Solve(route, f);
			if (!walk.unreached.empty()) {
				return "a route not finished : from land " + std::to_string(f) + ", " + walk.unreached.front().first + " (" + walk.unreached.front().second + ")";
			}
		}
		return std::string{};
	});
	// (An outer ring fitted later leaves the places of the Beyond where they were : the white tower, its island and the paper away from it ;
	// the region of the frozen lake and the paper away from it)
	borders::SetRingKeep([](const borders::Borders& before, worldgen::Infinite& world) {
		const auto places = Places{ world, &before };
		auto boxes = std::vector<std::array<int, 4>>{};
		if (const auto& white = places.white()) {
			const auto m = borders::BlankRadius + borders::Paper + 4;
			boxes.push_back({ white->first - m, white->second - m, white->first + m, white->second + m });
		}
		if (const auto region = places.lakeRegion()) {
			const auto m = static_cast<int>(AwayFromPaper) + borders::Paper + 4;
			boxes.push_back({ region->first * RegionSide - m, region->second * RegionSide - m, (region->first + 1) * RegionSide + m, (region->second + 1) * RegionSide + m });
		}
		return boxes;
	});
}
