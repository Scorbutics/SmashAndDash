#include <algorithm>
#include <cmath>
#include <queue>
#include <string>
#include <tuple>
#include "Infinite.h"
#include "Stop.h"
#include "../Dungeon/Moat.h"
#include "Noise.h"

namespace {
	using namespace worldgen;

	// The distribution of fbm (3 and 4 octaves) at each 1/32 of its cumulative distribution
	constexpr std::array<double, 33> Rank3Table{ 0.033, 0.2443, 0.2831, 0.3106, 0.3322, 0.3505, 0.3669, 0.3824, 0.3973, 0.4116, 0.4246, 0.4372, 0.4498, 0.4623,
		0.4748, 0.4867, 0.4989, 0.5109, 0.5226, 0.5347, 0.5472, 0.56, 0.5732, 0.5865, 0.6006, 0.6148, 0.6302, 0.6466,
		0.6656, 0.6874, 0.7144, 0.7532, 0.9573 };
	constexpr std::array<double, 33> Rank4Table{ 0.0539, 0.2602, 0.2967, 0.3222, 0.3425, 0.3609, 0.3762, 0.3904, 0.4044, 0.4173, 0.4295, 0.4414, 0.4534, 0.4654,
		0.4769, 0.4885, 0.4997, 0.5111, 0.5227, 0.5341, 0.5458, 0.5576, 0.5697, 0.5823, 0.5953, 0.6091, 0.6236, 0.6398,
		0.6573, 0.6785, 0.7032, 0.7399, 0.9452 };

	double Rank(const std::array<double, 33>& table, double v) {
		if (v <= table.front()) {
			return 0.0;
		}
		if (v >= table.back()) {
			return 1.0;
		}
		auto lo = std::size_t{ 0 };
		auto hi = table.size() - 1;
		while (hi - lo > 1) {
			const auto mid = (lo + hi) / 2;
			if (table[mid] <= v) {
				lo = mid;
			} else {
				hi = mid;
			}
		}
		return (static_cast<double>(lo) + (v - table[lo]) / (table[hi] - table[lo])) / static_cast<double>(table.size() - 1);
	}

	constexpr double ContinentScale = 520.0;
	constexpr double Ocean = 0.34;
	constexpr double Coast = 0.1;
	constexpr int BiomeStep = 4;
	constexpr int BiomeFilter = 8;
	constexpr double Hot = 0.78, Wet = 0.55;
	// The temperature and the humidity are slow (twice the climate of the relief) : the biomes wide
	constexpr double BiomeScale = 300.0;
	constexpr int VillageMargin = 40;
	constexpr double VillageLand = 0.7, VillageChance = 0.85, VillageShare = 0.6;
	constexpr int VillageTries = 3;
	constexpr int VillageLevel = 8, VillageBiome = 12;
	constexpr int StartSearch = 12;
	constexpr std::size_t RoadNearest = 2;
	constexpr int RoadReach = 300, RoadMargin = 36, RoadEdge = 12;
	// The passes over the terrain and how far they reach
	constexpr int CleanPasses = 2, StairRounds = 1, TerraceOpen = 32;
	constexpr int CleanReach = 17, StairReach = TerraceOpen + 3;
	constexpr int Apron = CleanPasses * CleanReach + StairRounds * (StairReach + CleanReach) + StairReach;
	// (The table of the climate, the lifts : Data/World/biomes.ini. No biome of snow there : the cold lands are meadows and woods, white
	// in winter only ; the snow of the peaks)

	double Clamp01(double v) {
		return std::max(0.0, std::min(1.0, v));
	}

	// worldgen.World.astar over a cost function (a negative cost : not crossed) : 4 neighbours, the Manhattan heuristic,
	// the ties of the heap broken by the block ; within a box (x0 y0 x1 y1, the cost negative out of it : its blocks kept in arrays)
	template <class Cost>
	std::optional<std::vector<Block>> AStar(Cost&& cost, Block start, Block goal, const std::array<int, 4>& box) {
		const auto width = static_cast<std::size_t>(box[2] - box[0] + 1), height = static_cast<std::size_t>(box[3] - box[1] + 1);
		const auto at = [&](int x, int y) { return static_cast<std::size_t>(y - box[1]) * width + static_cast<std::size_t>(x - box[0]); };
		if (start.first < box[0] || box[2] < start.first || start.second < box[1] || box[3] < start.second) {
			return std::nullopt;
		}
		auto best = std::vector<double>(width * height, 1e18);
		auto came = std::vector<std::int32_t>(width * height, -1);
		best[at(start.first, start.second)] = 0.0;
		using Entry = std::tuple<double, int, int>;
		auto heap = std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>>{};
		heap.push(Entry{ 0.0, start.first, start.second });
		while (!heap.empty()) {
			const auto [f, x, y] = heap.top();
			heap.pop();
			if (Block{ x, y } == goal) {
				auto path = std::vector<Block>{ { x, y } };
				for (auto i = came[at(x, y)]; i >= 0; i = came[static_cast<std::size_t>(i)]) {
					path.push_back({ box[0] + static_cast<int>(static_cast<std::size_t>(i) % width), box[1] + static_cast<int>(static_cast<std::size_t>(i) / width) });
				}
				std::reverse(path.begin(), path.end());
				return path;
			}
			const auto g0 = best[at(x, y)];
			for (auto k = 0u; k < 4; k++) {
				const auto nx = x + D8[k][0];
				const auto ny = y + D8[k][1];
				const auto c = cost(nx, ny);
				if (c < 0.0 || nx < box[0] || box[2] < nx || ny < box[1] || box[3] < ny) {
					continue;
				}
				const auto g = g0 + c;
				const auto i = at(nx, ny);
				if (g < best[i]) {
					best[i] = g;
					came[i] = static_cast<std::int32_t>(at(x, y));
					heap.push(Entry{ g + std::abs(nx - goal.first) + std::abs(ny - goal.second), nx, ny });
				}
			}
		}
		return std::nullopt;
	}

	// The terrain of a window cleaned and its stairs placed : right inside, Apron blocks from its
	// edges (the blocks beyond are read as the sea)
	class Window {
	public:
		Window(Infinite& world, int x0, int y0, int x1, int y1) :
			m_world(world), m_x0(x0), m_y0(y0), m_w(x1 - x0), m_h(y1 - y0),
			m_t(static_cast<std::size_t>(m_w) * static_cast<std::size_t>(m_h)),
			m_ground(m_t.size(), 0) {
			for (auto j = 0; j < m_h; j++) {
				CheckStop();
				for (auto i = 0; i < m_w; i++) {
					m_t[idx(i, j)] = world.classify(x0 + i, y0 + j);
				}
			}
			// The yards and the ponds of the villages stay ; the cities as they are planned, their stairs theirs
			m_fixed.assign(m_t.size(), 0);
			for (auto cj = FloorDiv(y0, VillageCell); cj <= FloorDiv(y1 - 1, VillageCell); cj++) {
				for (auto ci = FloorDiv(x0, VillageCell); ci <= FloorDiv(x1 - 1, VillageCell); ci++) {
					const auto* v = world.village(ci, cj);
					if (v == nullptr) {
						continue;
					}
					if (const auto& city = v->v.city) {
						for (auto y = std::max(y0, city->y0); y < std::min(y1, city->y0 + city->height); y++) {
							for (auto x = std::max(x0, city->x0); x < std::min(x1, city->x0 + city->width); x++) {
								m_fixed[idx(x - x0, y - y0)] = 1;
								m_ground[idx(x - x0, y - y0)] = 1;
							}
						}
						for (const auto& [x, y] : city->stairs) {
							if (in(x - x0, y - y0)) {
								m_cityStairs.push_back({ x - x0, y - y0 });
							}
						}
					}
					for (const auto* set : { &v->v.yard, &v->v.pond, &v->v.pondRing }) {
						for (const auto& [x, y] : *set) {
							if (in(x - x0, y - y0)) {
								m_ground[idx(x - x0, y - y0)] = 1;
							}
						}
					}
				}
			}
			for (auto p = 0; p < CleanPasses; p++) {
				CheckStop();
				clean();
			}
			for (auto r = 0; r < StairRounds; r++) {
				CheckStop();
				placeStairs(true);
				clean();
			}
			m_unreached = placeStairs(false);
		}

		int width() const { return m_w; }
		int height() const { return m_h; }
		const Cell& t(int i, int j) const { return m_t[idx(i, j)]; }
		const std::vector<char>& stairs() const { return m_stairs; }
		const std::vector<std::vector<Block>>& unreached() const { return m_unreached; }

	private:
		std::size_t idx(int i, int j) const { return static_cast<std::size_t>(j) * static_cast<std::size_t>(m_w) + static_cast<std::size_t>(i); }
		bool in(int i, int j) const { return 0 <= i && i < m_w && 0 <= j && j < m_h; }
		Ground mat(int i, int j) const { return in(i, j) ? m_t[idx(i, j)].ground : Ground::Water; }
		int level(int i, int j) const { return in(i, j) ? m_t[idx(i, j)].level : 0; }

		std::array<bool, 4> low4(int i, int j) const {
			const auto lv = level(i, j);
			auto out = std::array<bool, 4>{};
			for (auto k = 0u; k < 4; k++) {
				out[k] = lv > 0 && level(i + D8[k][0], j + D8[k][1]) < lv;
			}
			return out;
		}
		static bool any(const std::array<bool, 4>& bits) { return bits[0] || bits[1] || bits[2] || bits[3]; }
		bool isFoot(int i, int j) const { return in(i, j) && mat(i, j) != Ground::Water && level(i, j - 1) > level(i, j); }
		bool flat(int i, int j) const { return in(i, j) && mat(i, j) != Ground::Water && !any(low4(i, j)) && !isFoot(i, j); }
		bool stairOk(int i, int j) const {
			const auto lv = level(i, j);
			const auto low = low4(i, j);
			return lv > 0 && low[2] && !low[0] && !low[1] && !low[3] && level(i - 1, j) == lv && level(i + 1, j) == lv
				&& flat(i, j - 1) && isFoot(i, j + 1) && flat(i, j + 2);
		}

		// The patches of blocks (4 neighbours) where same links two blocks, by their first block in the order of the rows
		template <class Same>
		std::vector<std::vector<Block>> patches(Same&& same) const {
			auto seen = std::vector<char>(m_t.size(), 0);
			auto out = std::vector<std::vector<Block>>{};
			auto front = std::vector<Block>{};
			for (auto j0 = 0; j0 < m_h; j0++) {
				for (auto i0 = 0; i0 < m_w; i0++) {
					if (seen[idx(i0, j0)]) {
						continue;
					}
					seen[idx(i0, j0)] = 1;
					auto patch = std::vector<Block>{ { i0, j0 } };
					front.assign(1, Block{ i0, j0 });
					while (!front.empty()) {
						const auto [a, b] = front.back();
						front.pop_back();
						for (auto k = 0u; k < 4; k++) {
							const auto i = a + D8[k][0];
							const auto j = b + D8[k][1];
							if (in(i, j) && !seen[idx(i, j)] && same(m_t[idx(a, b)], m_t[idx(i, j)])) {
								seen[idx(i, j)] = 1;
								patch.push_back({ i, j });
								front.push_back({ i, j });
							}
						}
					}
					out.push_back(std::move(patch));
				}
			}
			return out;
		}

		void clean() {
			auto next = m_t;
			for (auto j = 0; j < m_h; j++) {
				for (auto i = 0; i < m_w; i++) {
					const auto lv = m_t[idx(i, j)].level;
					if (m_fixed[idx(i, j)] != 0) {
						continue;
					}
					if (lv > 0 && ((level(i, j - 1) < lv && level(i, j + 1) < lv) || (level(i - 1, j) < lv && level(i + 1, j) < lv)
						|| (level(i, j - 1) > lv && any(low4(i, j))))) {
						next[idx(i, j)].level = lv - 1;
					}
				}
			}
			m_t = std::move(next);
			for (const auto& patch : patches([](const Cell& a, const Cell& b) { return a == b; })) {
				const auto kind = m_t[idx(patch[0].first, patch[0].second)];
				if (std::any_of(patch.begin(), patch.end(), [this](const Block& c) { return m_ground[idx(c.first, c.second)] != 0; })) {
					continue;
				}
				auto to = Cell{};
				if (kind.ground == Ground::Grass && kind.level > 0 && patch.size() < 16) {
					to = Cell{ Ground::Grass, kind.level - 1 };
				} else if (kind.ground == Ground::Sand && patch.size() < 5) {
					const auto bar = m_world.ocean(m_x0 + patch[0].first, m_y0 + patch[0].second) == Sea::Bar;
					to = bar ? Cell{ Ground::Water, 0 } : Cell{ Ground::Grass, 0 };
				} else if (kind.ground == Ground::Water && patch.size() < 5) {
					to = Cell{ Ground::Sand, 0 };
				} else {
					continue;
				}
				for (const auto& [i, j] : patch) {
					m_t[idx(i, j)] = to;
				}
			}
		}

		std::vector<std::vector<Block>> placeStairs(bool lower) {
			const auto seed = m_world.seed();
			m_stairs.assign(m_t.size(), 0);
			for (auto j = 0; j < m_h; j++) {
				for (auto i = 0; i < m_w; i++) {
					if (FloorMod(m_x0 + i, 9) == 4 && H01(FloorDiv(m_x0 + i, 9), m_y0 + j, seed + 5) < 0.5 && m_fixed[idx(i, j)] == 0 && stairOk(i, j)) {
						m_stairs[idx(i, j)] = 1;
					}
				}
			}
			for (const auto& [i, j] : m_cityStairs) {
				m_stairs[idx(i, j)] = 1;
			}
			auto unreached = std::vector<std::vector<Block>>{};
			for (auto& patch : patches([](const Cell& a, const Cell& b) { return a.level == b.level; })) {
				const auto lv = level(patch[0].first, patch[0].second);
				if (lv == 0) {
					continue;
				}
				auto minX = m_w, maxX = -1, minY = m_h, maxY = -1;
				for (const auto& [i, j] : patch) {
					minX = std::min(minX, i);
					maxX = std::max(maxX, i);
					minY = std::min(minY, j);
					maxY = std::max(maxY, j);
				}
				if (maxX - minX >= TerraceOpen || maxY - minY >= TerraceOpen || minX == 0 || minY == 0 || maxX == m_w - 1 || maxY == m_h - 1) {
					continue;
				}
				if (std::any_of(patch.begin(), patch.end(), [this](const Block& c) { return m_stairs[idx(c.first, c.second)] != 0; })) {
					continue;
				}
				auto ok = std::vector<Block>{};
				for (const auto& [i, j] : patch) {
					if (m_fixed[idx(i, j)] == 0 && stairOk(i, j)) {
						ok.push_back({ j, i });
					}
				}
				if (!ok.empty()) {
					std::sort(ok.begin(), ok.end());
					const auto [j, i] = ok[ok.size() / 2];
					m_stairs[idx(i, j)] = 1;
				} else if (std::any_of(patch.begin(), patch.end(), [this](const Block& c) { return m_fixed[idx(c.first, c.second)] != 0; })) {
					// (A terrace of a city cut by the window : its stairs out of it)
					continue;
				} else if (lower && m_world.peakRise(m_x0 + patch[0].first, m_y0 + patch[0].second) == 0) {
					for (const auto& [i, j] : patch) {
						m_t[idx(i, j)].level = lv - 1;
					}
				} else if (lower) {
					// (A ring of a peak, no stair : kept, climbed : its stairs are iced anyway, Infinite::setPeaks)
					continue;
				} else {
					unreached.push_back(std::move(patch));
				}
			}
			return unreached;
		}

		Infinite& m_world;
		int m_x0, m_y0, m_w, m_h;
		std::vector<Cell> m_t;
		std::vector<char> m_ground;
		std::vector<char> m_fixed;
		std::vector<Block> m_cityStairs;
		std::vector<char> m_stairs;
		std::vector<std::vector<Block>> m_unreached;
	};
}

double worldgen::Rank3(double v) {
	return Rank(Rank3Table, v);
}

double worldgen::Rank4(double v) {
	return Rank(Rank4Table, v);
}

std::int64_t worldgen::CellSeed(std::int64_t seed, std::int64_t i, std::int64_t j) {
	const auto ui = static_cast<std::uint64_t>(i);
	const auto uj = static_cast<std::uint64_t>(j);
	const auto us = static_cast<std::uint64_t>(seed);
	auto n = ((ui * 73856093ULL) ^ (uj * 19349663ULL) ^ (us * 83492791ULL)) & 0xFFFFFFFFULL;
	n = ((n ^ (n >> 15)) * 2246822519ULL) & 0xFFFFFFFFULL;
	return static_cast<std::int64_t>((n ^ (n >> 13)) & 0x7FFFFFFFULL);
}

worldgen::Infinite::Infinite(std::int64_t seed) :
	m_seed(seed),
	m_kinds(&BiomeKinds()),
	m_snow(m_kinds->find("snow")),
	m_ox(H01(seed, 1, 301) * 500),
	m_oy(H01(seed, 2, 301) * 500) {
}

worldgen::Infinite::~Infinite() = default;

// ---------------------------------------------------------------- the climate

double worldgen::Infinite::continent(int x, int y) const {
	const auto c = Rank4(Fbm((x + m_ox) / ContinentScale, (y + m_oy) / ContinentScale, m_seed + 500, 4));
	return Smooth(Clamp01((c - Ocean) / Coast));
}

double worldgen::Infinite::relief(int x, int y) const {
	const auto r = Rank3(Fbm((x + m_ox) / ClimateScale, (y + m_oy) / ClimateScale, m_seed + 320, 3));
	return Smooth(Clamp01((r - ReliefFrom) / (ReliefFull - ReliefFrom)));
}

worldgen::Kind worldgen::Infinite::climateAt(int x, int y) {
	const auto key = Key(x, y);
	if (const auto found = m_climate.find(key); found != m_climate.end()) {
		return found->second;
	}
	const auto s = m_seed;
	const auto wx = x + 12 * (Fbm(x / 30.0, y / 30.0, s + 404, 2) - 0.5) / 0.25 + 4 * (Fbm(x / 9.0, y / 9.0, s + 400, 3) - 0.5) / 0.25;
	const auto wy = y + 12 * (Fbm(x / 30.0, y / 30.0, s + 405, 2) - 0.5) / 0.25 + 4 * (Fbm(x / 9.0, y / 9.0, s + 401, 3) - 0.5) / 0.25;
	const auto t = Rank3(Fbm((wx + m_ox) / BiomeScale, (wy + m_oy) / BiomeScale, s + 300, 3));
	const auto h = Rank3(Fbm((wx + m_ox) / BiomeScale, (wy + m_oy) / BiomeScale, s + 310, 3));
	const auto biome = (*m_kinds).climate(t, h);
	m_climate.emplace(key, biome);
	return biome;
}

bool worldgen::Infinite::InSnow(const Peak& peak, const int x, const int y, const std::int64_t seed) {
	if (peak.snow <= 0) {
		return false;
	}
	const auto d = std::hypot(static_cast<double>(x - peak.at.first), static_cast<double>(y - peak.at.second));
	const auto wave = 0.18 * (2. * ValueNoise(x / 17., y / 17., seed + 7311) - 1.);
	return d < static_cast<double>(peak.snow) * (1. + wave);
}

worldgen::Kind worldgen::Infinite::biome(int x, int y) {
	// (The eternal snow of a peak : the game only, as the peaks ; the kind "snow" of the data)
	if (m_peaks) {
		if (const auto* peak = peakOfBlock(x, y); m_snow >= 0 && peak != nullptr && InSnow(*peak, x, y, m_seed)) {
			return m_lands && m_kinds->hasVariants() ? m_kinds->variant(static_cast<Kind>(m_snow), m_lands(x, y)) : static_cast<Kind>(m_snow);
		}
	}
	const auto* v = villageOf(x, y);
	if (v != nullptr && v->nearBiomeFast.count(Key(x, y)) > 0) {
		return v->v.biome;
	}
	return baseBiome(x, y);
}

worldgen::Kind worldgen::Infinite::baseBiome(int x, int y) {
	const auto gx = FloorDiv(x, BiomeStep) * BiomeStep;
	const auto gy = FloorDiv(y, BiomeStep) * BiomeStep;
	const auto key = Key(gx, gy);
	if (const auto found = m_base.find(key); found != m_base.end()) {
		return found->second;
	}
	auto count = std::array<int, MaxKinds>{};
	constexpr auto r = BiomeFilter / BiomeStep;
	for (auto j = -r; j <= r; j++) {
		for (auto i = -r; i <= r; i++) {
			if (i * i + j * j > r * r) {
				continue;
			}
			count[static_cast<std::size_t>(climateAt(gx + i * BiomeStep, gy + j * BiomeStep))]++;
		}
	}
	const auto best = *std::max_element(count.begin(), count.end());
	const auto own = climateAt(gx, gy);
	auto biome = own;
	if (count[static_cast<std::size_t>(own)] != best) {
		auto found = false;
		for (auto b = 0; b < (*m_kinds).size(); b++) {
			const auto candidate = static_cast<Kind>(b);
			if (count[static_cast<std::size_t>(b)] == best && (!found || (*m_kinds)[candidate].name < (*m_kinds)[biome].name)) {
				biome = candidate;
				found = true;
			}
		}
	}
	// (Its variant in its land of the borders)
	if (m_lands && m_kinds->hasVariants()) {
		biome = m_kinds->variant(biome, m_lands(gx, gy));
	}
	m_base.emplace(key, biome);
	return biome;
}

// ---------------------------------------------------------------- the ocean, the height

double worldgen::Infinite::height(int x, int y) {
	const auto h = landHeight(x, y);
	const auto* v = villageOf(x, y);
	if (v == nullptr) {
		return h;
	}
	const auto found = v->near.find(Key(x, y));
	if (found == v->near.end()) {
		return h;
	}
	const auto k = Smooth(Clamp01((7 - found->second) / 5.0));
	return h * (1 - k) + 0.52 * k;
}

double worldgen::Infinite::landHeight(int x, int y) {
	auto h = bareHeight(x, y);
	// The moat of an island of the borders : deep water (its ford shallow), its shores sloping down to it
	if (m_landMoat) {
		auto ford = false;
		if (const auto water = m_landMoat(x, y, ford); water > 0.) {
			const auto w = Smooth(std::min(1.0, water));
			h = std::min(h, h * (1. - w) + (ford ? 0.375 : 0.30) * w);
		}
	}
	return h;
}

std::string worldgen::Infinite::groundAt(int x, int y) {
	const auto h = bareHeight(x, y);
	const auto land = continent(x, y);
	if (land <= 0.6 && h < 0.27) {
		return "deep";
	}
	if (land <= 0.6 && h < 0.40) {
		return "water";
	}
	if (h < 0.425 || (land < 0.3 && h < 0.415)) {
		return "sand";
	}
	return "land";
}

double worldgen::Infinite::bareHeight(int x, int y) {
	const auto s = m_seed;
	auto h = 0.6 * Fbm(x / 30.0, y / 30.0, s) + 0.4 * Fbm(x / 11.0, y / 11.0, s + 50, 3);
	h += (*m_kinds)[baseBiome(x, y)].lift;
	h += 0.06 * relief(x, y);
	const auto land = continent(x, y);
	const auto sea = 1.0 - land;
	h -= 0.42 * sea;
	// Islands : a ragged noise over the sea, chains of them
	const auto isles = Fbm(x / 46.0, y / 46.0, s + 520, 3);
	if (isles > 0.6) {
		h += 0.55 * sea * Smooth(std::min(1.0, (isles - 0.6) / 0.18));
	}
	return h;
}

worldgen::Sea worldgen::Infinite::ocean(int x, int y) {
	if (!m_ford.empty() && m_ford.count(Key(x, y)) > 0) {
		return Sea::Bar;
	}
	const auto land = continent(x, y);
	if (land > 0.6) {
		return Sea::None;
	}
	const auto h = height(x, y);
	if (0.40 <= h && h < 0.415 && land < 0.3) {
		return Sea::Bar;
	}
	if (h >= 0.40) {
		return Sea::None;
	}
	if (h < 0.27) {
		return Sea::Deep;
	}
	if (h > 0.34 && Fbm(x / 5.0, y / 5.0, m_seed + 530, 2) > 0.66) {
		return Sea::Reef;
	}
	return Sea::Shallows;
}

// ---------------------------------------------------------------- the villages

// (A village levels the ground around it : near the moat of an island it would fill it)
bool worldgen::Infinite::nearMoat(int x, int y) const {
	if (!m_villageMoat) {
		return false;
	}
	auto ford = false;
	for (const auto r : { 0, 20, 40, 60 }) {
		for (auto m = 0; m < (r == 0 ? 1 : 12); m++) {
			const auto a = m * 2. * 3.141592653589793 / 12.;
			if (m_villageMoat(x + static_cast<int>(std::lround(r * std::cos(a))), y + static_cast<int>(std::lround(r * std::sin(a))), ford) > 0.) {
				return true;
			}
		}
	}
	return false;
}

std::optional<std::pair<worldgen::Block, worldgen::Kind>> worldgen::Infinite::site(int i, int j, const bool scripted) {
	const auto key = std::make_pair(Cell2{ i, j }, scripted);
	if (const auto found = m_sites.find(key); found != m_sites.end()) {
		return found->second;
	}
	auto chosen = chooseSite(i, j, scripted);
	// (Its script took none of its blocks, a port far from the sea : its village all the same, where the game chose, planned by its script)
	if (scripted && !chosen) {
		chosen = site(i, j, false);
	}
	m_sites.emplace(key, chosen);
	return chosen;
}

std::optional<std::pair<worldgen::Block, worldgen::Kind>> worldgen::Infinite::chooseSite(int i, int j, const bool scripted) {
	const auto cs = CellSeed(m_seed, i, j);
	if (H01(cs, 0, 77) >= VillageChance) {
		return std::nullopt;
	}
	constexpr auto span = (VillageCell - 2 * VillageMargin) / VillageTries;
	// (A script that chooses its sites : more blocks tried, over more of the cell, its shores)
	constexpr auto ScriptTries = 5, ScriptMargin = 16;
	constexpr auto scriptSpan = (VillageCell - 2 * ScriptMargin) / ScriptTries;
	auto best = std::optional<std::pair<Block, Kind>>{};
	auto bestScore = 0.0;
	auto byScript = false;
	for (auto t = 0; t < VillageTries * VillageTries + (byScript ? ScriptTries * ScriptTries : 0); t++) {
		const auto more = t >= VillageTries * VillageTries;
		const auto u = more ? t - VillageTries * VillageTries : t;
		const auto x = more ? i * VillageCell + ScriptMargin + u % ScriptTries * scriptSpan + static_cast<int>(H01(cs, 2 * u + 1, 78) * scriptSpan)
			: i * VillageCell + VillageMargin + t % VillageTries * span + static_cast<int>(H01(cs, 2 * t + 1, 77) * span);
		const auto y = more ? j * VillageCell + ScriptMargin + u / ScriptTries * scriptSpan + static_cast<int>(H01(cs, 2 * u + 2, 78) * scriptSpan)
			: j * VillageCell + VillageMargin + t / VillageTries * span + static_cast<int>(H01(cs, 2 * t + 2, 77) * span);
		const auto r = relief(x, y);
		if (r > 0.55 || landHeight(x, y) < 0.45) {
			continue;
		}
		if (nearMoat(x, y)) {
			continue;
		}
		const auto b = baseBiome(x, y);
		auto inside = 0;
		auto count = 0;
		for (auto dx = -20; dx < 21; dx += 5) {
			for (auto dy = -18; dy < 19; dy += 6) {
				inside += baseBiome(x + dx, y + dy) == b ? 1 : 0;
				count++;
			}
		}
		const auto share = static_cast<double>(inside) / static_cast<double>(count);
		if (share < VillageShare) {
			continue;
		}
		// (Its script's choice : its score of the block, -1 never there)
		const auto scored = scripted ? SiteVillage(VillageSite{ (*m_kinds)[b].village, x, y, cs, false, b, m_lands ? LandName(m_lands(x, y)) : std::string{}, m_seed,
			[this](int gx, int gy) { return groundAt(gx, gy); } }) : std::nullopt;
		byScript = byScript || scored.has_value();
		if (scored && *scored < 0) {
			continue;
		}
		// (The game's choice : well into the land ; a script's own, by its shore if it likes)
		if (!scored && continent(x, y) < VillageLand) {
			continue;
		}
		const auto score = scored ? *scored / 1000.0 + 0.05 * H01(x, y, m_seed + 7) : share - r + 0.05 * H01(x, y, m_seed + 7);
		if (!best || score > bestScore) {
			best = std::make_pair(Block{ x, y }, b);
			bestScore = score;
		}
	}
	return best;
}

worldgen::Cell2 worldgen::Infinite::start() {
	if (m_start) {
		return *m_start;
	}
	const auto c = Center / VillageCell;
	auto found = std::optional<Cell2>{};
	// (First a village where the first one may grow : start=1, the meadows ; else any)
	for (const auto wantStart : { true, false }) {
		auto best = std::optional<std::pair<std::tuple<long long, int, int>, Cell2>>{};
		for (auto r = 0; r <= StartSearch; r++) {
			for (auto j = c - r; j <= c + r; j++) {
				for (auto i = c - r; i <= c + r; i++) {
					if (std::max(std::abs(i - c), std::abs(j - c)) != r) {
						continue;
					}
					const auto got = site(i, j);
					if (!got || (wantStart && !(*m_kinds)[got->second].start)) {
						continue;
					}
					const auto dx = static_cast<long long>(got->first.first - Center);
					const auto dy = static_cast<long long>(got->first.second - Center);
					const auto key = std::make_tuple(dx * dx + dy * dy, j, i);
					if (!best || key < best->first) {
						best = std::make_pair(key, Cell2{ i, j });
					}
				}
			}
			if (best && r > std::max(std::abs(best->second.first - c), std::abs(best->second.second - c))) {
				break;
			}
		}
		if (best) {
			found = best->second;
			break;
		}
	}
	m_start = found.value_or(Cell2{ c, c });
	return *m_start;
}

void worldgen::Infinite::setStart(const Cell2 cell) {
	m_start = cell;
	m_villages.clear();
	m_roads.clear();
	m_cellRoads.clear();
	m_nearest.clear();
	if (m_roadCosts) {
		m_roadCosts->clear();
	}
}

const worldgen::CellVillage* worldgen::Infinite::village(int i, int j) {
	const auto key = Cell2{ i, j };
	if (const auto found = m_villages.find(key); found != m_villages.end()) {
		return found->second.get();
	}
	auto made = std::unique_ptr<CellVillage>{};
	// (The capital of a land stands where the game chose : the scripts of the villages do not move it ; the others where theirs choose)
	auto got = site(i, j);
	if (const auto plain = site(i, j, false); plain && !(*m_kinds)[plain->second].city.empty() && m_lands && m_landMiddle && key != start()) {
		if (const auto capitalCell = capital(m_lands(plain->first.first, plain->first.second)); capitalCell && *capitalCell == key) {
			got = plain;
		}
	}
	if (got) {
		const auto [at, b] = *got;
		const auto first = key == start();
		auto rng = Rng{ CellSeed(m_seed + 1000, i, j) };
		const auto& style = StyleOf(b);
		// (The capital of its land : a city, never the first village)
		const auto& cityName = (*m_kinds)[b].city;
		auto city = std::shared_ptr<const CityPlan>{};
		if (!first && !cityName.empty() && m_lands && m_landMiddle) {
			const auto land = m_lands(at.first, at.second);
			const auto capitalCell = capital(land);
			if (capitalCell && *capitalCell == key) {
				city = PlanCity(CitySite{ cityName, at.first, at.second, CellSeed(m_seed + 1001, i, j), LandName(land) });
			}
		}
		// (A town : the other villages of a biome with town=, a small city ; its plan failed : a village)
		if (!first && !city && !(*m_kinds)[b].town.empty()) {
			city = PlanCity(CitySite{ (*m_kinds)[b].town, at.first, at.second, CellSeed(m_seed + 1002, i, j), m_lands ? LandName(m_lands(at.first, at.second)) : std::string{} });
		}
		made = std::make_unique<CellVillage>(city ? Village{ city } : PlanVillage(VillageSite{ (*m_kinds)[b].village, at.first, at.second, CellSeed(m_seed + 1000, i, j), first, b,
			m_lands ? LandName(m_lands(at.first, at.second)) : std::string{}, m_seed, [this](int x, int y) { return groundAt(x, y); } }));
		auto& v = made->v;
		v.biome = b;
		made->first = first;
		made->cell = key;
		const auto form = rng.choice(4);
		v.name = NameForm(form, style.words[rng.choice(style.words.size())]);
		made->nearBiome = DistanceTo(v.cells, VillageBiome);
		for (const auto& [c, d] : made->nearBiome) {
			made->nearBiomeFast.emplace(Key(c.first, c.second), d);
			if (d <= VillageLevel) {
				made->near.emplace(Key(c.first, c.second), d);
			}
		}
	}
	const auto* out = made.get();
	m_villages.emplace(key, std::move(made));
	return out;
}

std::optional<worldgen::Cell2> worldgen::Infinite::capital(const int land) {
	if (const auto found = m_capitals.find(land); found != m_capitals.end()) {
		return found->second;
	}
	auto best = std::optional<std::pair<long long, Cell2>>{};
	const auto middle = land >= 0 && m_lands && m_landMiddle ? m_landMiddle(land) : std::nullopt;
	if (middle) {
		// Ring by ring around the cell of the middle, the site nearest it (its land's, its biome a city's) ; done when a ring is past it
		constexpr auto Search = 8;
		const auto c = Cell2{ FloorDiv(middle->first, VillageCell), FloorDiv(middle->second, VillageCell) };
		for (auto r = 0; r <= Search; r++) {
			for (auto j = c.second - r; j <= c.second + r; j++) {
				for (auto i = c.first - r; i <= c.first + r; i++) {
					if (std::max(std::abs(i - c.first), std::abs(j - c.second)) != r) {
						continue;
					}
					const auto got = site(i, j, false);
					if (!got || (*m_kinds)[got->second].city.empty() || m_lands(got->first.first, got->first.second) != land) {
						continue;
					}
					const auto dx = static_cast<long long>(got->first.first - middle->first);
					const auto dy = static_cast<long long>(got->first.second - middle->second);
					if (!best || dx * dx + dy * dy < best->first) {
						best = std::make_pair(dx * dx + dy * dy, Cell2{ i, j });
					}
				}
			}
			if (best && static_cast<long long>(r - 1) * VillageCell * static_cast<long long>(r - 1) * VillageCell > best->first) {
				break;
			}
		}
	}
	const auto out = best ? std::optional<Cell2>{ best->second } : std::nullopt;
	m_capitals.emplace(land, out);
	return out;
}

// ---------------------------------------------------------------- the roads

const std::vector<worldgen::Cell2>& worldgen::Infinite::nearest(int i, int j) {
	static const auto none = std::vector<Cell2>{};
	if (const auto found = m_nearest.find({ i, j }); found != m_nearest.end()) {
		return found->second;
	}
	const auto* v = village(i, j);
	if (v == nullptr) {
		return none;
	}
	auto near = std::vector<std::tuple<long long, int, int>>{};
	for (auto sj = j - RoadCells; sj <= j + RoadCells; sj++) {
		for (auto si = i - RoadCells; si <= i + RoadCells; si++) {
			if (si == i && sj == j) {
				continue;
			}
			const auto* o = village(si, sj);
			if (o == nullptr) {
				continue;
			}
			const auto dx = static_cast<long long>(o->v.center.first - v->v.center.first);
			const auto dy = static_cast<long long>(o->v.center.second - v->v.center.second);
			const auto d = dx * dx + dy * dy;
			if (d <= static_cast<long long>(RoadReach) * RoadReach) {
				near.emplace_back(d, sj, si);
			}
		}
	}
	std::sort(near.begin(), near.end());
	auto out = std::vector<Cell2>{};
	for (auto k = 0u; k < near.size() && k < RoadNearest; k++) {
		out.push_back({ std::get<2>(near[k]), std::get<1>(near[k]) });
	}
	return m_nearest.emplace(Cell2{ i, j }, std::move(out)).first->second;
}

std::vector<worldgen::Cell2> worldgen::Infinite::links(int i, int j) {
	const auto& own = nearest(i, j);
	auto out = std::set<Cell2>(own.begin(), own.end());
	for (auto sj = j - RoadCells; sj <= j + RoadCells; sj++) {
		for (auto si = i - RoadCells; si <= i + RoadCells; si++) {
			if (si == i && sj == j) {
				continue;
			}
			const auto& other = nearest(si, sj);
			if (std::find(other.begin(), other.end(), Cell2{ i, j }) != other.end()) {
				out.insert({ si, sj });
			}
		}
	}
	return { out.begin(), out.end() };
}

std::array<int, 4> worldgen::Infinite::roadBox(const Village& a, const Village& b) const {
	const auto [ax, ay] = a.center;
	const auto [bx, by] = b.center;
	return { std::min(ax, bx) - RoadMargin, std::min(ay, by) - RoadMargin, std::max(ax, bx) + RoadMargin, std::max(ay, by) + RoadMargin };
}

const worldgen::Blocks* worldgen::Infinite::road(Cell2 ca, Cell2 cb) {
	if (cb < ca) {
		std::swap(ca, cb);
	}
	auto& entry = m_roads[{ ca, cb }];
	if (entry.done) {
		return entry.blocks ? &*entry.blocks : nullptr;
	}
	const auto& a = village(ca.first, ca.second)->v;
	const auto& b = village(cb.first, cb.second)->v;
	const auto box = roadBox(a, b);
	auto blocked = std::unordered_set<std::uint64_t>{};
	for (auto cj = FloorDiv(box[1], VillageCell); cj <= FloorDiv(box[3], VillageCell); cj++) {
		for (auto ci = FloorDiv(box[0], VillageCell); ci <= FloorDiv(box[2], VillageCell); ci++) {
			const auto* o = village(ci, cj);
			if (o == nullptr) {
				continue;
			}
			for (const auto* set : { &o->v.footprint, &o->v.pond }) {
				for (const auto& [x, y] : *set) {
					blocked.insert(Key(x, y));
				}
			}
		}
	}
	auto memo = std::unordered_map<std::uint64_t, double>{};
	const auto cost = [&](int x, int y) {
		const auto key = Key(x, y);
		if (const auto found = memo.find(key); found != memo.end()) {
			return found->second;
		}
		auto c = -1.0;
		if (box[0] <= x && x <= box[2] && box[1] <= y && y <= box[3] && blocked.count(key) == 0 && height(x, y) >= 0.41) {
			const auto* o = villageOf(x, y);
			const auto near = o != nullptr && o->near.count(key) > 0;
			const auto edge = std::min({ x - box[0], box[2] - x, y - box[1], box[3] - y });
			c = 1.0 + 10.0 * relief(x, y) + (near ? 0.0 : 0.5) + 3.0 * Fbm(x / 6.0, y / 6.0, m_seed + 500, 2) + 0.5 * std::max(0, RoadEdge - edge);
		}
		memo.emplace(key, c);
		return c;
	};
	auto path = AStar(cost, a.center, b.center, box);
	if (path) {
		auto blocks = Blocks{};
		for (auto n = 0u; n < path->size(); n++) {
			const auto [x, y] = (*path)[n];
			blocks.insert({ x, y });
			const auto [nx, ny] = (*path)[std::min<std::size_t>(n + 1, path->size() - 1)];
			const auto side = nx == x ? Block{ x + 1, y } : Block{ x, y + 1 };
			if (cost(side.first, side.second) >= 0.0) {
				blocks.insert(side);
			}
		}
		for (auto it = blocks.begin(); it != blocks.end();) {
			it = blocked.count(Key(it->first, it->second)) > 0 ? blocks.erase(it) : std::next(it);
		}
		// (the map may have grown : the entry again)
		auto& done = m_roads[{ ca, cb }];
		done.blocks = std::move(blocks);
		done.path = std::move(path);
	}
	auto& done = m_roads[{ ca, cb }];
	done.done = true;
	return done.blocks ? &*done.blocks : nullptr;
}

const std::vector<worldgen::Block>* worldgen::Infinite::roadPath(Cell2 ca, Cell2 cb) {
	road(ca, cb);
	const auto& entry = m_roads[{ std::min(ca, cb), std::max(ca, cb) }];
	return entry.path ? &*entry.path : nullptr;
}

std::vector<std::pair<worldgen::Cell2, worldgen::Cell2>> worldgen::Infinite::roads(int ci0, int cj0, int ci1, int cj1) {
	auto out = std::set<std::pair<Cell2, Cell2>>{};
	for (auto cj = cj0; cj <= cj1; cj++) {
		for (auto ci = ci0; ci <= ci1; ci++) {
			for (const auto& o : links(ci, cj)) {
				const auto c = Cell2{ ci, cj };
				out.insert({ std::min(c, o), std::max(c, o) });
			}
		}
	}
	return { out.begin(), out.end() };
}

const std::unordered_set<std::uint64_t>& worldgen::Infinite::roadsOfCell(int i, int j) {
	if (const auto found = m_cellRoads.find({ i, j }); found != m_cellRoads.end()) {
		return found->second;
	}
	const auto x0 = i * VillageCell - 3;
	const auto y0 = j * VillageCell - 3;
	const auto x1 = x0 + VillageCell + 6;
	const auto y1 = y0 + VillageCell + 6;
	auto out = std::unordered_set<std::uint64_t>{};
	for (const auto& [ca, cb] : roads(i - RoadCells, j - RoadCells, i + RoadCells, j + RoadCells)) {
		if (std::max(std::abs(ca.first - i), std::abs(ca.second - j)) > RoadCells || std::max(std::abs(cb.first - i), std::abs(cb.second - j)) > RoadCells) {
			continue;
		}
		const auto box = roadBox(village(ca.first, ca.second)->v, village(cb.first, cb.second)->v);
		if (box[2] < x0 || box[0] > x1 || box[3] < y0 || box[1] > y1) {
			continue;
		}
		if (const auto* blocks = road(ca, cb)) {
			for (const auto& [x, y] : *blocks) {
				out.insert(Key(x, y));
			}
		}
	}
	for (const auto key : fordRoads()) {
		const auto x = static_cast<int>(static_cast<std::uint32_t>(key >> 32)), y = static_cast<int>(static_cast<std::uint32_t>(key & 0xffffffffU));
		if (x0 <= x && x <= x1 && y0 <= y && y <= y1) {
			out.insert(key);
		}
	}
	return m_cellRoads.emplace(Cell2{ i, j }, std::move(out)).first->second;
}

// A road from a block to the nearest village the A* reaches over the land, as a road between two villages goes ("blocked" : blocks it
// does not cross ; "villageOk" : the villages it may go to) : its blocks, none if no village is reached
// The cost of a block for a road : -1 not walked (water, a village's footprint or pond)
double worldgen::Infinite::roadCost(int x, int y) {
	const auto key = Key(x, y);
	if (m_roadCosts) {
		if (const auto found = m_roadCosts->find(key); found != m_roadCosts->end()) {
			return found->second;
		}
	}
	auto c = -1.0;
	if (height(x, y) >= 0.41) {
		const auto* o = villageOf(x, y);
		const auto inside = o != nullptr && (o->v.footprint.count({ x, y }) > 0 || o->v.pond.count({ x, y }) > 0);
		c = inside ? -1.0 : 1.0 + 10.0 * relief(x, y) + 3.0 * Fbm(x / 6.0, y / 6.0, m_seed + 500, 2);
	}
	if (m_roadCosts) {
		m_roadCosts->emplace(key, c);
	}
	return c;
}

std::optional<std::vector<worldgen::Block>> worldgen::Infinite::roadToVillage(const Block end, const std::function<bool(int, int)>& blocked,
	const std::function<bool(const Block&)>& villageOk) {
	constexpr auto Cells = 3, Tries = 4;
	const auto ci = FloorDiv(end.first, VillageCell), cj = FloorDiv(end.second, VillageCell);
	auto near = std::vector<std::pair<long long, Block>>{};
	for (auto j = cj - Cells; j <= cj + Cells; j++) {
		for (auto i = ci - Cells; i <= ci + Cells; i++) {
			if (const auto* v = village(i, j); v != nullptr && (!villageOk || villageOk(v->v.center))) {
				const auto dx = static_cast<long long>(v->v.center.first - end.first), dy = static_cast<long long>(v->v.center.second - end.second);
				near.emplace_back(dx * dx + dy * dy, v->v.center);
			}
		}
	}
	std::sort(near.begin(), near.end());
	if (near.size() > static_cast<std::size_t>(Tries)) {
		near.resize(static_cast<std::size_t>(Tries));
	}
	if (near.empty()) {
		return std::nullopt;
	}
	// (The cost of each block the same for every village tried : kept from one to the next, over the boxes of all of them)
	auto all = std::array<int, 4>{ end.first, end.second, end.first, end.second };
	for (const auto& [d, goal] : near) {
		all = { std::min(all[0], goal.first), std::min(all[1], goal.second), std::max(all[2], goal.first), std::max(all[3], goal.second) };
	}
	all = { all[0] - RoadMargin, all[1] - RoadMargin, all[2] + RoadMargin, all[3] + RoadMargin };
	const auto width = all[2] - all[0] + 1, height = all[3] - all[1] + 1;
	constexpr auto Unknown = -2.0;
	auto memo = std::vector<double>(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), Unknown);
	const auto known = [&](int x, int y) {
		auto& c = memo[static_cast<std::size_t>(y - all[1]) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x - all[0])];
		if (c == Unknown) {
			c = blocked && blocked(x, y) ? -1.0 : roadCost(x, y);
		}
		return c;
	};
	for (auto n = 0u; n < near.size(); n++) {
		const auto goal = near[n].second;
		const auto box = std::array<int, 4>{ std::min(end.first, goal.first) - RoadMargin, std::min(end.second, goal.second) - RoadMargin,
			std::max(end.first, goal.first) + RoadMargin, std::max(end.second, goal.second) + RoadMargin };
		const auto cost = [&](int x, int y) {
			if (x < box[0] || box[2] < x || y < box[1] || box[3] < y) {
				return -1.0;
			}
			return known(x, y);
		};
		if (const auto path = AStar(cost, end, goal, box)) {
			auto out = std::vector<Block>{};
			for (auto k = 0u; k < path->size(); k++) {
				const auto [x, y] = (*path)[k];
				out.push_back({ x, y });
				const auto [nx, ny] = (*path)[std::min<std::size_t>(k + 1, path->size() - 1)];
				const auto side = nx == x ? Block{ x + 1, y } : Block{ x, y + 1 };
				if (cost(side.first, side.second) >= 0.0) {
					out.push_back(side);
				}
			}
			return out;
		}
	}
	return std::nullopt;
}

// The roads of the fords of the islands : from each of their ends to a village (on the land : no road across the moat)
const std::unordered_set<std::uint64_t>& worldgen::Infinite::fordRoads() {
	if (m_fordRoads) {
		return *m_fordRoads;
	}
	auto out = std::unordered_set<std::uint64_t>{};
	for (const auto& end : m_fordEnds) {
		if (const auto road = roadToVillage(end, nullptr, nullptr)) {
			for (const auto& [x, y] : *road) {
				out.insert(Key(x, y));
			}
		}
	}
	m_fordRoads = std::move(out);
	return *m_fordRoads;
}

bool worldgen::Infinite::onRoad(int x, int y) {
	return roadsOfCell(FloorDiv(x, VillageCell), FloorDiv(y, VillageCell)).count(Key(x, y)) > 0;
}

bool worldgen::Infinite::nearRoad(int x, int y, int limit) {
	const auto& blocks = roadsOfCell(FloorDiv(x, VillageCell), FloorDiv(y, VillageCell));
	if (blocks.empty()) {
		return false;
	}
	for (auto dy = -limit; dy <= limit; dy++) {
		for (auto dx = -limit + std::abs(dy); dx <= limit - std::abs(dy); dx++) {
			if (blocks.count(Key(x + dx, y + dy)) > 0) {
				return true;
			}
		}
	}
	return false;
}

// ---------------------------------------------------------------- the zones

int worldgen::Infinite::zoneLevel(int cx, int cy) {
	constexpr auto ZoneBase = 3.0, ZoneSlope = 2.2, ZoneCalm = 400.0;
	const auto [i, j] = start();
	const auto* v = village(i, j);
	const auto sx = v != nullptr ? v->v.center.first : Center;
	const auto sy = v != nullptr ? v->v.center.second : Center;
	const auto x = cx * Chunk + Chunk / 2;
	const auto y = cy * Chunk + Chunk / 2;
	const auto dx = static_cast<long long>(x - sx);
	const auto dy = static_cast<long long>(y - sy);
	const auto d = std::sqrt(static_cast<double>(dx * dx + dy * dy));
	auto level = ZoneBase + ZoneSlope * std::sqrt(d / 20.0);
	auto mods = 4.0 * relief(x, y);
	mods += (*m_kinds)[biome(x, y)].zone;
	const auto sea = ocean(x, y);
	if (sea == Sea::Deep) {
		mods += 4.0;
	} else if (sea != Sea::None) {
		mods += 1.0;
	}
	mods += 8.0 * (Fbm((x + m_ox) / 600.0, (y + m_oy) / 600.0, m_seed + 610, 2) - 0.5);
	level += std::min(1.0, d / ZoneCalm) * mods;
	const auto* o = villageOf(x, y);
	if (o != nullptr && static_cast<long long>(x - o->v.center.first) * (x - o->v.center.first) + static_cast<long long>(y - o->v.center.second) * (y - o->v.center.second) < 60 * 60) {
		level -= 3.0;
	} else if (nearRoad(x, y, 3)) {
		level -= 2.0;
	}
	// (A peak of the Beyond : harder as it rises, its summit "zone" levels higher)
	if (const auto* peak = peakOfBlock(x, y); peak != nullptr && peak->zone > 0) {
		level += static_cast<double>(peak->zone * peakRise(x, y)) / peak->rise;
	}
	return std::max(2, std::min(100, static_cast<int>(std::floor(level + 0.5)) + m_baseline));
}

// ---------------------------------------------------------------- the terrain

const std::optional<worldgen::Block>& worldgen::Infinite::moatOf(int rx, int ry) {
	auto found = m_moat.find({ rx, ry });
	if (found == m_moat.end()) {
		found = m_moat.emplace(Cell2{ rx, ry }, m_moats ? m_moats(rx, ry) : std::nullopt).first;
	}
	return found->second;
}

int worldgen::Infinite::moat(int x, int y) {
	if (m_lake) {
		const auto dx = x - m_lake->middle.first, dy = y - m_lake->middle.second, d = dx * dx + dy * dy;
		const auto within = [d](int radius) { return d <= radius * radius + radius; };
		if (within(m_lake->ground)) {
			return within(m_lake->island) ? 1 : within(m_lake->water) ? 2 : 3;
		}
	}
	if (!m_moats) {
		return 0;
	}
	const auto& middle = moatOf(FloorDiv(x, Region), FloorDiv(y, Region));
	if (!middle) {
		return 0;
	}
	const auto dx = x - middle->first;
	const auto dy = y - middle->second;
	const auto d = dx * dx + dy * dy;
	const auto within = [d](int radius) { return d <= radius * radius + radius; };
	return within(dungeon::MoatIsland) ? 1 : within(dungeon::MoatWater) ? 2 : within(dungeon::MoatGround) ? 3 : 0;
}

worldgen::Cell worldgen::Infinite::classify(int x, int y) {
	if (const auto kind = moat(x, y); kind != 0) {
		return { kind == 2 ? Ground::Water : Ground::Grass, 0 };
	}
	const auto* v = villageOf(x, y);
	if (v != nullptr && v->v.city && v->v.city->inside(x, y)) {
		// (A city : its terraces ; its streets paved by the tiles of its pavings, Layers)
		return { Ground::Grass, v->v.city->level(x, y) };
	}
	if (v != nullptr) {
		const auto b = Block{ x, y };
		if ((v->v.road.count(b) > 0 && v->v.deck.count(b) == 0 && v->v.paving.count(b) == 0) || v->v.pondRing.count(b) > 0) {
			return { Ground::Pave, 0 };
		}
		if (v->v.pond.count(b) > 0) {
			return { Ground::Water, 0 };
		}
		if (v->v.yard.count(b) > 0) {
			return { Ground::Sand, 0 };
		}
	}
	if (onRoad(x, y)) {
		return { Ground::Path, 0 };
	}
	const auto h = height(x, y);
	const auto sea = ocean(x, y);
	if (sea == Sea::Bar) {
		return { Ground::Sand, 0 };
	}
	if (sea == Sea::Reef) {
		return { Ground::Reef, 0 };
	}
	if (h < 0.40) {
		return { Ground::Water, 0 };
	}
	if (h < 0.425) {
		return { Ground::Sand, 0 };
	}
	if (v != nullptr) {
		const auto found = v->near.find(Key(x, y));
		if (found != v->near.end() && found->second <= 6) {
			return { Ground::Grass, 0 };
		}
	}
	if (nearRoad(x, y) || (m_fordWay && m_fordWay(x, y))) {
		return { Ground::Grass, 0 };
	}
	const auto a = relief(x, y) * continent(x, y);
	const auto plateau = Fbm(x / 15.0, y / 15.0, m_seed + 60, 3) > 0.6 && h > 0.47;
	const auto m = (h - 0.43) * 14 * a + 1.2 * a * (Fbm(x / 7.0, y / 7.0, m_seed + 330, 2) - 0.5);
	// (A peak : its rings above the land, the game only)
	return { Ground::Grass, std::max(plateau ? 1 : 0, std::min(MaxLevel, static_cast<int>(std::max(0.0, m)))) + (m_peaks ? peakRise(x, y) : 0) };
}

const worldgen::Infinite::Peak* worldgen::Infinite::peakOfBlock(const int x, const int y) {
	if (!m_peaks) {
		return nullptr;
	}
	const auto region = Cell2{ FloorDiv(x, Region), FloorDiv(y, Region) };
	auto found = m_peak.find(region);
	if (found == m_peak.end()) {
		found = m_peak.emplace(region, m_peaks(region.first, region.second)).first;
	}
	return found->second ? &*found->second : nullptr;
}

int worldgen::Infinite::peakRise(const int x, const int y) {
	const auto* found = peakOfBlock(x, y);
	if (found == nullptr) {
		return 0;
	}
	const auto& peak = *found;
	const auto d = std::hypot(x - peak.at.first, y - peak.at.second);
	return std::clamp(peak.rise - static_cast<int>(d / peak.ring), 0, peak.rise);
}

worldgen::Area worldgen::Infinite::area(int x0, int y0, int x1, int y1) {
	const auto win = Window{ *this, x0 - Apron, y0 - Apron, x1 + Apron, y1 + Apron };
	auto out = Area{};
	out.x0 = x0;
	out.y0 = y0;
	out.width = x1 - x0;
	out.height = y1 - y0;
	out.terrain.reserve(static_cast<std::size_t>(out.width) * static_cast<std::size_t>(out.height));
	for (auto j = 0; j < out.height; j++) {
		for (auto i = 0; i < out.width; i++) {
			out.terrain.push_back(win.t(Apron + i, Apron + j));
		}
	}
	for (auto j = 0; j < out.height; j++) {
		for (auto i = 0; i < out.width; i++) {
			if (win.stairs()[static_cast<std::size_t>(Apron + j) * static_cast<std::size_t>(win.width()) + static_cast<std::size_t>(Apron + i)]) {
				out.stairs.push_back({ x0 + i, y0 + j });
			}
		}
	}
	for (const auto& patch : win.unreached()) {
		if (std::any_of(patch.begin(), patch.end(), [&](const Block& c) {
			return Apron <= c.first && c.first < Apron + out.width && Apron <= c.second && c.second < Apron + out.height;
		})) {
			out.unreached++;
		}
	}
	return out;
}

std::size_t worldgen::Infinite::cached() const {
	auto total = m_climate.size() + m_base.size() + m_nearest.size();
	for (const auto& [cell, blocks] : m_cellRoads) {
		total += blocks.size();
	}
	for (const auto& [key, road] : m_roads) {
		total += road.blocks ? road.blocks->size() * 2 : 1;
	}
	for (const auto& [cell, v] : m_villages) {
		total += v ? v->nearBiome.size() * 3 : 1;
	}
	return total;
}

void worldgen::Infinite::forgetLater() {
	// (What was still waiting is freed now : it is not left to pile up)
	m_forgotten = Forgotten{};
	m_forgotten.climate.swap(m_climate);
	m_forgotten.base.swap(m_base);
	m_forgotten.villages.swap(m_villages);
	m_forgotten.roads.swap(m_roads);
	m_forgotten.cellRoads.swap(m_cellRoads);
	m_forgotten.nearest.swap(m_nearest);
}

void worldgen::Infinite::release(std::size_t count) {
	const auto some = [&count](auto& values) {
		while (count > 0 && !values.empty()) {
			values.erase(values.begin());
			count--;
		}
	};
	// (A village is thousands of values : one a call)
	if (!m_forgotten.villages.empty()) {
		m_forgotten.villages.erase(m_forgotten.villages.begin());
	}
	some(m_forgotten.climate);
	some(m_forgotten.base);
	some(m_forgotten.nearest);
	// (The blocks of a road : as a village)
	if (count > 0 && !m_forgotten.roads.empty()) {
		m_forgotten.roads.erase(m_forgotten.roads.begin());
	}
	if (count > 0 && !m_forgotten.cellRoads.empty()) {
		m_forgotten.cellRoads.erase(m_forgotten.cellRoads.begin());
	}
}

void worldgen::Infinite::forget() {
	m_climate.clear();
	m_base.clear();
	m_villages.clear();
	m_roads.clear();
	m_cellRoads.clear();
	m_nearest.clear();
}
