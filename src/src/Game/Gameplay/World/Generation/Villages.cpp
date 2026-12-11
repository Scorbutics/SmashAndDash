#include <algorithm>
#include <cmath>
#include <deque>
#include <mutex>
#include <utility>
#include <sstream>
#include <tuple>
#include "Villages.h"
#include <set>
#include "Noise.h"

double worldgen::Rng::random() {
	m_n++;
	return H01(m_n, m_seed, 4242);
}

int worldgen::Rng::randint(int a, int b) {
	return a + static_cast<int>(random() * (b - a + 1));
}

std::size_t worldgen::Rng::choice(std::size_t count) {
	return std::min(count - 1, static_cast<std::size_t>(random() * static_cast<double>(count)));
}

namespace {
	// math.hypot of whole numbers : correctly rounded, as the square root of their exact sum
	double Hypot(int dx, int dy) {
		return std::sqrt(static_cast<double>(dx * dx + dy * dy));
	}

	bool Intersects(const worldgen::Blocks& a, const worldgen::Blocks& b) {
		const auto& small = a.size() < b.size() ? a : b;
		const auto& large = a.size() < b.size() ? b : a;
		return std::any_of(small.begin(), small.end(), [&large](const worldgen::Block& c) { return large.count(c) > 0; });
	}

	constexpr std::array<std::array<int, 2>, 8> D8{ { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 }, { 1, -1 }, { 1, 1 }, { -1, 1 }, { -1, -1 } } };

}

std::string worldgen::NameForm(std::size_t form, const std::string& word) {
	switch (form) {
	case 0: return "Bourg-" + word;
	case 1: return word + "ville";
	case 2: return "Village " + word;
	default: return "Hameau " + word;
	}
}

worldgen::Village::Village(int cx, int cy) : center{ cx, cy } {
	for (auto y = cy - 2; y <= cy + 2; y++) {
		for (auto x = cx - 2; x <= cx + 2; x++) {
			if (std::abs(x - cx) + std::abs(y - cy) <= 3) {
				road.insert({ x, y });
				cells.insert({ x, y });
			}
		}
	}
}

namespace {
	using VillageKey = std::tuple<int, std::string, int, int, std::int64_t, bool, worldgen::Kind, std::string, std::int64_t>;
	// (The villages kept planned, at most)
	constexpr std::size_t VillageCache = 16384;
	struct VillagePlanners {
		std::mutex mutex;
		worldgen::VillagePlanner planner;
		worldgen::VillageSiter siter;
		std::set<std::string> siteFailed;
		std::vector<std::string> errors;
		std::map<VillageKey, std::shared_ptr<const worldgen::Village>> planned;
	};
	VillagePlanners& ThePlanners() {
		static auto planners = VillagePlanners{};
		return planners;
	}
}

void worldgen::SetVillagePlanner(VillagePlanner planner) {
	auto& p = ThePlanners();
	const auto lock = std::lock_guard{ p.mutex };
	p.planner = std::move(planner);
	p.planned.clear();
}

void worldgen::SetVillageSiter(VillageSiter siter) {
	auto& p = ThePlanners();
	const auto lock = std::lock_guard{ p.mutex };
	p.siter = std::move(siter);
	p.siteFailed.clear();
}

std::optional<int> worldgen::SiteVillage(const VillageSite& site) {
	auto& p = ThePlanners();
	auto siter = VillageSiter{};
	{
		const auto lock = std::lock_guard{ p.mutex };
		siter = p.siter;
	}
	if (!siter) {
		return std::nullopt;
	}
	auto error = std::string{};
	const auto scored = siter(site, error);
	if (!error.empty()) {
		// (Told once a script : the game's choice in its place)
		const auto lock = std::lock_guard{ p.mutex };
		if (p.siteFailed.insert(site.script).second) {
			p.errors.push_back("the site of a village (" + VillageScript(site.script) + ") : " + error);
		}
		return std::nullopt;
	}
	return scored;
}

std::string worldgen::VillageScript(const std::string& name) {
	return "Data/World/villages/" + name + ".miniska";
}

worldgen::Village worldgen::PlanVillage(const VillageSite& site) {
	auto& p = ThePlanners();
	// (The same site asked again, a world fitted again and again : planned once ; the planner runs outside the lock, a VM a thread)
	const auto key = VillageKey{ BiomeKindsGeneration(), site.script, site.x, site.y, site.seed, site.first, site.biome, site.land, site.world };
	auto planner = VillagePlanner{};
	{
		const auto lock = std::lock_guard{ p.mutex };
		if (const auto found = p.planned.find(key); found != p.planned.end()) {
			return *found->second;
		}
		planner = p.planner;
	}
	if (!planner) {
		return Village{ site.x, site.y };
	}
	auto error = std::string{};
	auto planned = planner(site, error);
	auto village = std::make_shared<Village>(planned ? std::move(*planned) : Village{ site.x, site.y });
	village->script = site.script;
	if (planned) {
		village->center = { site.x, site.y };
		for (const auto* set : { &village->road, &village->footprint, &village->flowers, &village->yard, &village->pond, &village->pondRing }) {
			village->cells.insert(set->begin(), set->end());
		}
	}
	const auto lock = std::lock_guard{ p.mutex };
	if (!planned) {
		p.errors.push_back("the village at " + std::to_string(site.x) + " " + std::to_string(site.y) + " (" + VillageScript(site.script) + ") : " + error);
	}
	if (p.planned.size() >= VillageCache) {
		p.planned.clear();
	}
	p.planned.emplace(key, village);
	return *village;
}

std::vector<std::string> worldgen::VillageErrors() {
	auto& p = ThePlanners();
	const auto lock = std::lock_guard{ p.mutex };
	return std::exchange(p.errors, {});
}

worldgen::Village::Village(std::shared_ptr<const CityPlan> plan) : center(plan->gate), city(plan) {
	const auto& p = *plan;
	for (auto y = p.y0; y < p.y0 + p.height; y++) {
		for (auto x = p.x0; x < p.x0 + p.width; x++) {
			footprint.insert({ x, y });
			cells.insert({ x, y });
			if (p.walked(x, y)) {
				road.insert({ x, y });
			}
		}
	}
	// (Its gate, and the block before it : the roads end there)
	for (auto dy = 0; dy < 2; dy++) {
		road.insert({ p.gate.first, p.gate.second + dy });
		cells.insert({ p.gate.first, p.gate.second + dy });
	}
	buildings = p.buildings;
}

worldgen::VillageStyle worldgen::StyleOf(Kind kind) {
	const auto& b = BiomeKinds()[kind];
	return VillageStyle{ b.roofs, b.words, b.line, b.buildings, b.center };
}

std::string worldgen::Village::buildingsRepr() const {
	auto out = std::ostringstream{};
	out << "[";
	for (auto i = 0u; i < buildings.size(); i++) {
		const auto& b = buildings[i];
		out << (i ? ", " : "") << "('" << b.kind << "', " << (b.roof.empty() ? std::string{ "None" } : "'" + b.roof + "'") << ", "
			<< b.x0 << ", " << b.y0 << ", " << b.w << ", " << b.h << ", " << b.door << ", " << b.doorRow << ")";
	}
	out << "]";
	return out.str();
}

worldgen::Block worldgen::AtelierDoor(const Village& village) {
	auto from = village.center;
	for (const auto& b : village.buildings) {
		if (b.kind == "center") {
			from = { b.x0 + b.door, b.y0 + b.doorRow };
		}
	}
	auto best = village.center;
	auto distance = -1;
	for (const auto& b : village.buildings) {
		const auto door = Block{ b.x0 + b.door, b.y0 + b.doorRow };
		const auto d = std::abs(door.first - from.first) + std::abs(door.second - from.second);
		if (b.kind == "house" && (distance < 0 || d < distance)) {
			best = door;
			distance = d;
		}
	}
	return best;
}

std::map<worldgen::Block, int> worldgen::DistanceTo(const Blocks& cells, int limit) {
	auto dist = std::map<Block, int>{};
	auto front = std::vector<Block>{};
	for (const auto& c : cells) {
		dist[c] = 0;
		front.push_back(c);
	}
	for (auto d = 1; d <= limit; d++) {
		auto next = std::vector<Block>{};
		for (const auto& [x, y] : front) {
			for (auto k = 0; k < 4; k++) {
				const auto c = Block{ x + D8[static_cast<std::size_t>(k)][0], y + D8[static_cast<std::size_t>(k)][1] };
				if (dist.count(c) == 0) {
					dist[c] = d;
					next.push_back(c);
				}
			}
		}
		front = std::move(next);
	}
	return dist;
}

worldgen::WorldPlan::WorldPlan(std::int64_t seed, int chunksX, int chunksY) :
	m_seed(seed),
	m_climate(std::in_place, seed, chunksX, chunksY),
	m_width(chunksX * Chunk),
	m_height(chunksY * Chunk) {
	m_town = villageSite();
	planVillages();
	auto all = Blocks{};
	for (const auto& v : m_villages) {
		all.insert(v.cells.begin(), v.cells.end());
	}
	m_nearVillage = DistanceTo(all, 8);
	biomeField();
}

worldgen::Block worldgen::WorldPlan::villageSite() const {
	const auto W = m_climate->width();
	const auto H = m_climate->height();
	const auto cx = W / 2;
	const auto cy = H / 2;
	auto best = Block{ cx / Chunk * Chunk + Chunk / 2, cy / Chunk * Chunk + Chunk / 2 };
	auto hasBest = false;
	auto bestScore = 0.0;
	for (auto y = 25; y < H - 25; y += 2) {
		for (auto x = 25; x < W - 25; x += 2) {
			if (std::abs(x % Chunk - Chunk / 2) > 6 || std::abs(y % Chunk - Chunk / 2) > 6 || m_climate->rawHeight(x, y) < 0.45) {
				continue;
			}
			auto meadow = 0;
			auto count = 0;
			for (auto dx = -20; dx < 21; dx += 4) {
				for (auto dy = -18; dy < 19; dy += 4) {
					meadow += m_climate->label(x + dx, y + dy) == Biome::Meadow ? 1 : 0;
					count++;
				}
			}
			const auto score = static_cast<double>(meadow) / static_cast<double>(count) - Hypot(x - cx, y - cy) / (W + H) - 2 * m_climate->relief(x, y);
			if (!hasBest || score > bestScore) {
				best = Block{ x, y };
				bestScore = score;
				hasBest = true;
			}
		}
	}
	return best;
}

worldgen::Kind worldgen::WorldPlan::chunkKind(int cx, int cy) const {
	// (The finite world : its climate's biomes, the kinds of the base, in the same order)
	if (m_climate) {
		return static_cast<Kind>(m_climate->chunkBiome(cx, cy));
	}
	const auto found = m_chunkBiomes.find({ cx, cy });
	return found == m_chunkBiomes.end() ? Kind{ 0 } : found->second;
}

void worldgen::WorldPlan::planVillages() {
	const auto W = m_climate->width();
	const auto H = m_climate->height();
	auto sites = std::vector<std::pair<Block, Biome>>{ { m_town, Biome::Meadow } };
	for (const auto biome : { Biome::Desert, Biome::Snow, Biome::Autumn, Biome::Meadow, Biome::Desert, Biome::Snow, Biome::Autumn }) {
		auto best = Block{};
		auto hasBest = false;
		auto bestScore = 0.0;
		for (auto cy = 0; cy < H / Chunk; cy++) {
			for (auto cx = 0; cx < W / Chunk; cx++) {
				for (auto y = cy * Chunk + Chunk / 2 - 6; y < cy * Chunk + Chunk / 2 + 7; y += 2) {
					for (auto x = cx * Chunk + Chunk / 2 - 6; x < cx * Chunk + Chunk / 2 + 7; x += 2) {
						if (!(25 <= x && x < W - 25 && 25 <= y && y < H - 25)) {
							continue;
						}
						if (m_climate->relief(x, y) > 0.55 || m_climate->rawHeight(x, y) < 0.45) {
							continue;
						}
						if (std::any_of(sites.begin(), sites.end(), [x, y](const auto& site) { return Hypot(x - site.first.first, y - site.first.second) < VillageSpacing; })) {
							continue;
						}
						auto inside = 0;
						auto count = 0;
						for (auto dx = -20; dx < 21; dx += 5) {
							for (auto dy = -18; dy < 19; dy += 6) {
								inside += m_climate->label(x + dx, y + dy) == biome ? 1 : 0;
								count++;
							}
						}
						const auto share = static_cast<double>(inside) / static_cast<double>(count);
						if (share < 0.7) {
							continue;
						}
						const auto score = share - m_climate->relief(x, y) + 0.05 * H01(x, y, m_seed + 7);
						if (!hasBest || score > bestScore) {
							best = Block{ x, y };
							bestScore = score;
							hasBest = true;
						}
					}
				}
			}
		}
		if (hasBest) {
			sites.emplace_back(best, biome);
		}
	}
	auto used = std::set<std::string>{};
	for (auto i = 0u; i < sites.size(); i++) {
		const auto& [site, biome] = sites[i];
		auto rng = Rng{ m_seed + 1000 * static_cast<std::int64_t>(i) };
		const auto style = StyleOf(static_cast<Kind>(biome));
		auto village = PlanVillage(VillageSite{ BiomeKinds()[static_cast<Kind>(biome)].village, site.first, site.second, m_seed + 1000 * static_cast<std::int64_t>(i), i == 0, static_cast<Kind>(biome), "" });
		village.biome = static_cast<Kind>(biome);
		auto words = std::vector<std::string>{};
		for (const auto& word : style.words) {
			if (used.count(word) == 0) {
				words.push_back(word);
			}
		}
		if (words.empty()) {
			words = style.words;
		}
		const auto word = words[rng.choice(words.size())];
		used.insert(word);
		village.name = NameForm(rng.choice(4), word);
		m_villages.push_back(std::move(village));
	}
	for (const auto& v : m_villages) {
		for (const auto& [c, d] : DistanceTo(v.cells, 12)) {
			m_villageBiome[c] = v.biome;
		}
	}
}

void worldgen::WorldPlan::biomeField() {
	const auto W = m_climate->width();
	const auto H = m_climate->height();
	auto label = std::vector<Biome>(static_cast<std::size_t>(W * H));
	for (auto y = 0; y < H; y++) {
		for (auto x = 0; x < W; x++) {
			const auto found = m_villageBiome.find({ x, y });
			label[index(x, y)] = found != m_villageBiome.end() ? static_cast<Biome>(found->second) : m_climate->label(x, y);
		}
	}
	const auto r = 5;
	m_weights.assign(static_cast<std::size_t>(W * H * BiomeCount), 0.0);
	for (auto b = 0; b < BiomeCount; b++) {
		auto grid = std::vector<double>(static_cast<std::size_t>(W * H));
		for (auto i = 0u; i < grid.size(); i++) {
			grid[i] = label[i] == static_cast<Biome>(b) ? 1.0 : 0.0;
		}
		// Two box blurs : a smooth ramp (the same sums in the same order as the Python generator)
		for (auto pass = 0; pass < 2; pass++) {
			auto rows = std::vector<double>(grid.size());
			for (auto y = 0; y < H; y++) {
				auto pre = std::vector<double>{ 0.0 };
				for (auto x = 0; x < W; x++) {
					pre.push_back(pre.back() + grid[index(x, y)]);
				}
				for (auto x = 0; x < W; x++) {
					const auto lo = std::max(0, x - r);
					const auto hi = std::min(W, x + r + 1);
					rows[index(x, y)] = (pre[static_cast<std::size_t>(hi)] - pre[static_cast<std::size_t>(lo)]) / (hi - lo);
				}
			}
			for (auto x = 0; x < W; x++) {
				auto pre = std::vector<double>{ 0.0 };
				for (auto y = 0; y < H; y++) {
					pre.push_back(pre.back() + rows[index(x, y)]);
				}
				for (auto y = 0; y < H; y++) {
					const auto lo = std::max(0, y - r);
					const auto hi = std::min(H, y + r + 1);
					grid[index(x, y)] = (pre[static_cast<std::size_t>(hi)] - pre[static_cast<std::size_t>(lo)]) / (hi - lo);
				}
			}
		}
		for (auto i = 0u; i < grid.size(); i++) {
			if (grid[i] > 0.001) {
				m_weights[i * BiomeCount + static_cast<std::size_t>(b)] = grid[i];
			}
		}
	}
	// The corners : the mean of their 4 blocks, in MixSteps (the largest remainders round up)
	m_corners.assign(static_cast<std::size_t>((W + 1) * (H + 1)), {});
	for (auto j = 0; j < H + 1; j++) {
		for (auto i = 0; i < W + 1; i++) {
			auto acc = std::array<double, BiomeCount>{};
			for (const auto dx : { -1, 0 }) {
				for (const auto dy : { -1, 0 }) {
					const auto bx = std::min(W - 1, std::max(0, i + dx));
					const auto by = std::min(H - 1, std::max(0, j + dy));
					for (auto k = 0; k < BiomeCount; k++) {
						acc[static_cast<std::size_t>(k)] += m_weights[index(bx, by) * BiomeCount + static_cast<std::size_t>(k)];
					}
				}
			}
			auto total = 0.0;
			for (const auto a : acc) {
				total += a;
			}
			auto raw = std::array<double, BiomeCount>{};
			auto q = std::array<int, BiomeCount>{};
			auto sum = 0;
			for (auto k = 0; k < BiomeCount; k++) {
				raw[static_cast<std::size_t>(k)] = acc[static_cast<std::size_t>(k)] / total * MixSteps;
				q[static_cast<std::size_t>(k)] = static_cast<int>(raw[static_cast<std::size_t>(k)]);
				sum += q[static_cast<std::size_t>(k)];
			}
			auto order = std::array<int, BiomeCount>{ 0, 1, 2, 3 };
			std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
				return -(raw[static_cast<std::size_t>(a)] - q[static_cast<std::size_t>(a)]) < -(raw[static_cast<std::size_t>(b)] - q[static_cast<std::size_t>(b)]);
			});
			for (auto k = 0; k < MixSteps - sum && k < BiomeCount; k++) {
				q[static_cast<std::size_t>(order[static_cast<std::size_t>(k)])]++;
			}
			auto& c = m_corners[static_cast<std::size_t>(j) * static_cast<std::size_t>(W + 1) + static_cast<std::size_t>(i)];
			for (auto k = 0; k < BiomeCount; k++) {
				c[static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(q[static_cast<std::size_t>(k)]);
			}
		}
	}
}
