// tools/border-lab : the borders of the painted world (World/Borders), without the game.
//   sad_border_lab draw <seed> <out.png> [tints]   a picture of the start of the world, 2 blocks a pixel (tints : the bits of the
//                                                  seasons ; what they reach is lit, the rest dimmed)
//   sad_border_lab check <first> <last> [jobs]     each world : its plan, then what can be reached on foot (any ground, the water
//                                                  too : only the paper stops) with no tint, each one, all : a line a world
//   sad_border_lab leak <seed> <out.png>           draw with no tint : all that is lit beyond the valley is a leak
//   sad_border_lab lands [--write | --check]         the lands gathered from their files (Data/World/lands/<key>.miniska) as the game
//                                                  reads them ; --write : the base's Data/World/lands.miniska, --check : it is
//   sad_border_lab rings <first> <last> <order> <around> [<isle>:<coast>...]  the saves made before a pack (SAD_PACKS : the lands now) : the save's
//                                                  order (keys, a comma between them), what its world placed (its ring, its islands) ; the lands
//                                                  it did not place given an outer ring (Borders::growRings) : the places of before where they were
//                                                  (the white tower, the frozen lake, those of each land), room for the new lands' places, the route
//                                                  finished from each faction ; exit 1 if not (SAD_RING_PNG=<out.png> and one world : its picture)
//   sad_border_lab world <folder> <out.png>        a world as written (its plan, its outer rings, lands.txt the frozen lab's) : its crossings, its picture
//   sad_border_lab land <seed> <x> <y> <w> <h>      the land of each block of a window (# paper, = crossing, . valley, R F P M, ~ beyond)
//   sad_border_lab test <first> <last>             check, and fails (exit 1) on a leak, a land unreached, a broken crossing unseen, fewer than 80 % accepted
//   sad_border_lab etudes-dump <first> <last>      every block of every Etude in each state (the rules of the Etudes changed : the same)
//   sad_border_lab etudes <first> <last>           the puzzle of each Etude of each world (Borders::etudeCell), on foot from the landing of a side to the
//                                                  other's : closed as it is found, crossed by changing its season (one of its two, on a landing or its
//                                                  crest) and its lever (the basin of the dam, the fire of the kiln), open both ways once done ; exit 1 if not
#include <filesystem>
#include "Game/Packs/Packs.h"
#include "Base/IO/Assets.h"
#include "Game/Gameplay/World/Hooks/ScriptHooks.h"
#include "Game/Gameplay/World/Generation/Biomes.h"
#include <algorithm>
#include <array>
#include <map>
#include <optional>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include "Game/Gameplay/World/Borders/Borders.h"
#include "Game/Gameplay/World/Generation/InfiniteFiles.h"
#include "Game/Gameplay/World/Dungeon/Places.h"
#include "Game/Gameplay/World/Dungeon/Route.h"
#include "Game/Gameplay/World/Generation/Region.h"
#include "Game/Gameplay/World/Dungeon/Ford.h"
#include "Game/Gameplay/World/Dungeon/Layout.h"
#include "Game/Gameplay/World/Generation/Noise.h"
#include "Game/Gameplay/World/Generation/Png.h"

namespace {
	using namespace borders;
	// The grid of the flood : a cell each Step blocks, out to Reach blocks from the start
	// (Wider when the layout has islands : off a coast, out in the Beyond ; set in main)
	constexpr int Step = 2;
	int Reach = 740;
	int Side = 2 * Reach / Step + 1;
	// What a cell is : its land (Land), or a crossing (Crossing + its index)
	constexpr std::uint8_t CrossingCell = 32;

	struct Grid {
		std::vector<std::uint8_t> cell;
		std::vector<std::uint8_t> dry;
		// The water of the moats of the islands : 1 deep (crossed frozen only), 2 its ford (crossed dried too)
		std::vector<std::uint8_t> moat;
		int sx = 0, sy = 0;
		int x(int i) const { return sx - Reach + i * Step; }
		int y(int j) const { return sy - Reach + j * Step; }
	};

	Grid Make(const Borders& b, worldgen::Infinite* world, const bool drawn = false) {
		auto g = Grid{};
		g.sx = b.plan().start.first;
		g.sy = b.plan().start.second;
		g.cell.assign(static_cast<std::size_t>(Side) * Side, 0);
		g.moat.assign(g.cell.size(), 0);
		if (world != nullptr) {
			g.dry.assign(g.cell.size(), 0);
		}
		for (auto j = 0; j < Side; j++) {
			for (auto i = 0; i < Side; i++) {
				const auto x = g.x(i), y = g.y(j);
				const auto land = b.landAt(x, y);
				const auto c = land == PaperLand() ? b.crossingAt(x, y) : -1;
				const auto k = static_cast<std::size_t>(j) * Side + i;
				g.cell[k] = c >= 0 ? static_cast<std::uint8_t>(CrossingCell + c) : static_cast<std::uint8_t>(land);
				if (b.hasMoats()) {
					auto ford = false;
					g.moat[k] = b.moatAt(x, y, ford) >= 1. ? (ford ? 2 : 1) : 0;
				}
				// (The ground : the valley walked, the picture)
				if (world != nullptr && (land == Valley() || drawn)) {
					g.dry[k] = world->ocean(x, y) == worldgen::Sea::None && world->height(x, y) >= 0.40 ? 1 : 0;
				}
			}
		}
		return g;
	}

	// The cells reached from the start with these tints ; "dryOnly" : on the land only (the valley walked, before any chromis)
	// ("broken" : that crossing needs no tint, as a mistake would : the check must see it)
	// ("moats" : the water of the moats crossed, 0 never, 1 frozen (all of it), 2 its ford dried)
	std::vector<int> Flood(const Borders& b, const Grid& g, const int tints, const bool dryOnly, std::vector<int>* from = nullptr, const int broken = -1, const int moats = 0) {
		auto seen = std::vector<int>(g.cell.size(), -2);
		const auto open = [&](const std::size_t k) {
			const auto c = g.cell[k];
			if (dryOnly && g.dry[k] == 0) {
				return false;
			}
			if (g.moat[k] != 0 && !(moats == 1 || (moats == 2 && g.moat[k] == 2))) {
				return false;
			}
			if (c >= CrossingCell) {
				const auto need = c - CrossingCell == broken ? 0 : b.plan().crossings[c - CrossingCell].tints;
				return (tints & need) == need;
			}
			return static_cast<Land>(c) != PaperLand();
		};
		const auto first = static_cast<std::size_t>(Side / 2) * Side + Side / 2;
		auto stack = std::vector<std::size_t>{ first };
		seen[first] = -1;
		while (!stack.empty()) {
			const auto k = stack.back();
			stack.pop_back();
			const auto i = static_cast<int>(k % Side), j = static_cast<int>(k / Side);
			for (auto dj = -1; dj <= 1; dj++) {
				for (auto di = -1; di <= 1; di++) {
					const auto ni = i + di, nj = j + dj;
					if (ni < 0 || nj < 0 || ni >= Side || nj >= Side) {
						continue;
					}
					const auto n = static_cast<std::size_t>(nj) * Side + ni;
					if (seen[n] != -2 || !open(n)) {
						continue;
					}
					seen[n] = static_cast<int>(k);
					stack.push_back(n);
				}
			}
		}
		if (from != nullptr) {
			*from = seen;
		}
		// (By land ; the crossings last)
		auto reached = std::vector<int>(MaxLands + 4, 0);
		for (auto k = 0u; k < g.cell.size(); k++) {
			if (seen[k] != -2) {
				const auto c = g.cell[k];
				reached[c >= CrossingCell ? MaxLands + 3 : c]++;
			}
		}
		return reached;
	}

	struct Result {
		std::string line;
		bool accepted = false, leak = false, unreached = false;
		// (The crossings out of the valley, each opened with no tint : those that leak into their land, as they must)
		int broken = 0, caught = 0;
	};

	// (The numbers of the lands, the valley and the Beyond)
	std::vector<int> Placed() {
		auto out = LandsAndValley();
		out.push_back(BeyondNumber);
		return out;
	}

	// (A land : its key capitalised, the base's Pinceaux, Racines, Forges, Marees)
	std::string Name(const Land l) {
		const auto n = static_cast<int>(l) - ValleyNumber;
		if (n >= 0) {
			static const char* others[] = { "Valley", "Beyond", "Paper" };
			return others[n];
		}
		auto name = Lands().keys[static_cast<std::size_t>(l)];
		name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
		return name;
	}

	Result Check(const std::int64_t seed) {
		auto world = worldgen::Infinite{ seed };
		const auto begin = std::chrono::steady_clock::now();
		const auto plan = Fit(world);
		auto r = Result{};
		char buffer[1024];
		if (!plan) {
			const auto first = Borders{ world };
			// (Good borders whose places did not fit : what lacked room, at the first start)
			const auto why = first.plan().refused.empty() ? dungeon::PlacesMissing(first.plan(), world) : first.plan().refused;
			std::snprintf(buffer, sizeof buffer, "%lld refused : %s", static_cast<long long>(seed), why.c_str());
			r.line = buffer;
			return r;
		}
		const auto fitted = std::chrono::steady_clock::now();
		r.accepted = true;
		// (The borders of the plan, as the game reads them back : not fitted again)
		const auto b = Borders{ *plan, seed };
		auto g = Make(b, &world);
		// The check can fail : each crossing out of the valley opened with no tint leaks into its land (on the grid as made, before the sand)
		for (auto k = 0u; k < plan->crossings.size(); k++) {
			if (plan->crossings[k].a == Valley()) {
				r.broken++;
				r.caught += Flood(b, g, 0, false, nullptr, static_cast<int>(k))[static_cast<int>(plan->crossings[k].b)] > 0 ? 1 : 0;
			}
		}
		// (The sand the generator lays so that a cave is walked to (World/Dungeon/Ford) : across a moat, the moat crossed in any season)
		if (b.hasMoats()) {
			const auto places = dungeon::Places{ world, &b };
			if (const auto ford = dungeon::FindFord(world, places)) {
				for (const auto key : ford->sand) {
					// (worldgen::Key : x in the high half, y in the low one)
					const auto x = static_cast<int>(static_cast<std::uint32_t>(key >> 32)), y = static_cast<int>(static_cast<std::uint32_t>(key & 0xffffffffU));
					const auto i = (x - g.sx + Reach) / Step, j = (y - g.sy + Reach) / Step;
					if (i >= 0 && j >= 0 && i < Side && j < Side) {
						g.moat[static_cast<std::size_t>(j) * Side + i] = 0;
					}
				}
			}
		}
		auto problems = std::string{};
		// The plan as the game reads it back (borders.txt) : the same land everywhere
		{
			auto text = std::stringstream{};
			Save(*plan, text);
			const auto read = Load(text);
			if (!read) {
				problems += " PLAN NOT READ BACK";
				r.leak = true;
			} else {
				const auto again = Borders{ *read, seed };
				for (auto k = 0; k < 4000; k++) {
					const auto x = g.sx - Reach + static_cast<int>(worldgen::H01(k, 1, seed) * 2 * Reach), y = g.sy - Reach + static_cast<int>(worldgen::H01(k, 2, seed) * 2 * Reach);
					if (again.landAt(x, y) != b.landAt(x, y) || again.crossingAt(x, y) != b.crossingAt(x, y)) {
						problems += " PLAN READ BACK DIFFERS at " + std::to_string(x) + "," + std::to_string(y);
						r.leak = true;
						break;
					}
				}
			}
		}
		// The stones of the crossings : each on its bank, a block of its land (never of the paper : nobody could paint it)
		for (const auto& c : plan->crossings) {
			// (Those of the second ring stand in the Beyond, between lands that do not touch)
			if (c.line != IslandLine() && (b.landAt(c.stoneA.first, c.stoneA.second) != c.a || b.landAt(c.stoneB.first, c.stoneB.second) != c.b)) {
				r.unreached = true;
				problems += std::string{ " STONE off its bank : " } + Name(c.a) + " - " + Name(c.b) + " at " + std::to_string(c.at.first) + "," + std::to_string(c.at.second)
					+ " (" + Name(b.landAt(c.stoneA.first, c.stoneA.second)) + ", " + Name(b.landAt(c.stoneB.first, c.stoneB.second)) + ")";
			}
		}
		// The crossings out of a border : on a straight stretch of it, their stones on either side near their middle
		for (const auto& c : plan->crossings) {
			if (c.line < 2) {
				const auto reach = [&](const worldgen::Block& s) { return std::hypot(s.first - c.at.first, s.second - c.at.second); };
				if (std::max(reach(c.stoneA), reach(c.stoneB)) > 34.) {
					r.unreached = true;
					problems += " STONE far from its crossing at " + std::to_string(c.at.first) + "," + std::to_string(c.at.second);
				}
			}
		}
		// A crossing is where it is only : never at the point across the start from it (the same radius, the sine of the angle near 0 there too)
		for (auto k = 0u; k < plan->crossings.size(); k++) {
			const auto& c = plan->crossings[k];
			if (c.line >= 2 && c.line != IslandLine()) {
				const auto x = 2 * plan->start.first - c.at.first, y = 2 * plan->start.second - c.at.second;
				if (std::abs(b.crossingFrame(static_cast<int>(k), x + 0.5, y + 0.5).second) < Paper / 2.) {
					r.leak = true;
					problems += " CROSSING MIRRORED across the start : " + std::to_string(c.at.first) + "," + std::to_string(c.at.second);
				}
			}
		}
		// (Where the trainer wakes : the valley ; without one, the start land, whose tint it holds from the start)
		const auto home = LandOf(StartLand());
		const auto held = HasValley() ? 0 : TintOf(home);
		// One tint : the valley and its land (those of its season : two may share one) ; what the crossings the tints open lead to from the start
		// (without a valley : the Etudes of the start land, its tint and this one)
		const auto reachable = [&](const int tints) {
			// (The valley alone, no land around it : its edge open into the Beyond, a sandbox)
			auto in = RingCount() == 0 ? std::set<Land>{ home, Beyond() } : std::set<Land>{ home };
			for (auto grown = true; grown;) {
				grown = false;
				for (const auto& c : plan->crossings) {
					if (c.line == IslandLine() || (c.tints & tints) != c.tints) {
						continue;
					}
					for (const auto& [from, to] : { std::pair{ c.a, c.b }, std::pair{ c.b, c.a } }) {
						if (in.count(from) > 0 && in.insert(to).second) {
							grown = true;
						}
					}
				}
			}
			return in;
		};
		// No tint : the valley only (the start land ; the sandbox : the Beyond too)
		const auto none = Flood(b, g, held, false);
		const auto open = reachable(held);
		for (const auto n : Placed()) {
			const auto l = LandOf(n);
			if (open.count(l) == 0 && none[static_cast<std::size_t>(n)] > 0) {
				r.leak = true;
				problems += std::string{ " LEAK into " } + Name(l);
			}
			if (l == Beyond() && open.count(l) > 0 && none[static_cast<std::size_t>(n)] == 0) {
				r.unreached = true;
				problems += " the Beyond unreached with no tint";
			}
		}
		for (auto k = 0; k < LandCount(); k++) {
			const auto land = LandOf(k);
			auto path = std::vector<int>{};
			const auto tints = TintOf(land) | held;
			const auto got = Flood(b, g, tints, false, &path);
			const auto expected = reachable(tints);
			for (auto o = 0; o < LandCount(); o++) {
				// (An island, a land of the ring with a moat : across its moat only, never by a tint)
				auto isle = IsMoatLand(LandOf(o));
				for (const auto& i : plan->isles) {
					isle = isle || static_cast<int>(i.land) == o;
				}
				const auto same = !isle && expected.count(LandOf(o)) > 0;
				if (same && got[static_cast<std::size_t>(o)] == 0) {
					r.unreached = true;
					problems += std::string{ " " } + Name(LandOf(o)) + " unreached with its tint";
				}
				if (!same && got[static_cast<std::size_t>(o)] > 0) {
					r.leak = true;
					problems += std::string{ " LEAK into " } + Name(LandOf(o)) + " with the tint of " + Name(land);
					// (Where : the way in, its last cells out of that land)
					for (auto k = 0u; k < g.cell.size(); k++) {
						if (path[k] != -2 && g.cell[k] == o) {
							auto at = static_cast<int>(k);
							for (auto back = 0; back < 400 && path[static_cast<std::size_t>(at)] >= 0 && g.cell[static_cast<std::size_t>(at)] == o; back++) {
								at = path[static_cast<std::size_t>(at)];
							}
							problems += " (by " + std::to_string(g.x(at % Side)) + "," + std::to_string(g.y(at / Side)) + ")";
							break;
						}
					}
				}
			}
			if (got[static_cast<std::size_t>(Beyond())] > 0 && expected.count(Beyond()) == 0) {
				r.leak = true;
				problems += std::string{ " LEAK beyond with the tint of " } + Name(land);
			}
		}
		// An island : from its coast across its moat, frozen or at its ford dried (the tint of the coast ; the Beyond : all of them), nothing
		// else
		for (auto i = std::size_t{ 0 }; i < plan->isles.size(); i++) {
			const auto& isle = plan->isles[i];
			const auto coast = Layout().isles[i].coast;
			const auto tints = coast == static_cast<int>(Beyond()) ? AllTints() : TintOf(LandOf(coast)) | held;
			// (Neither frozen nor dried : not reached, whatever lies across its moat (the sand to a cave, World/Dungeon/Ford))
			if (Flood(b, g, tints, false, nullptr, -1, 0)[static_cast<std::size_t>(isle.land)] > 0) {
				r.leak = true;
				problems += std::string{ " LEAK onto the island " } + Name(isle.land) + " in its own seasons";
			}
			for (const auto moats : { 1, 2 }) {
				const auto got = Flood(b, g, tints, false, nullptr, -1, moats);
				if (got[static_cast<std::size_t>(isle.land)] == 0) {
					r.unreached = true;
					problems += std::string{ " " } + Name(isle.land) + (moats == 1 ? " unreached across its moat frozen" : " unreached across its ford");
				}
				if (coast != static_cast<int>(Beyond()) && got[static_cast<std::size_t>(Beyond())] > 0) {
					r.leak = true;
					problems += std::string{ " LEAK beyond from the island " } + Name(isle.land);
				}
			}
		}
		// A land of the ring with a moat : from the valley across its water, frozen or at its fords dried (no tint), never into the Beyond
		for (auto k = 0; k < RingCount(); k++) {
			const auto land = Around(k);
			if (!IsMoatLand(land) || IsIsle(land)) {
				continue;
			}
			for (const auto moats : { 1, 2 }) {
				const auto got = Flood(b, g, held, false, nullptr, -1, moats);
				if (got[static_cast<std::size_t>(land)] == 0) {
					r.unreached = true;
					problems += std::string{ " " } + Name(land) + (moats == 1 ? " unreached across its moat frozen" : " unreached across its fords");
				}
				if (got[static_cast<std::size_t>(Beyond())] > 0) {
					r.leak = true;
					problems += std::string{ " LEAK beyond across the moat of " } + Name(land);
				}
			}
			if (std::count_if(plan->fords.begin(), plan->fords.end(), [land](const Crossing& f) { return f.b == land; }) != (Rays() > 0 ? 3 : 1)) {
				r.unreached = true;
				problems += std::string{ " the moat of " } + Name(land) + " lacks a ford";
			}
		}
		// All of them : everything (and back : the ways are both ways)
		const auto all = Flood(b, g, AllTints(), false, nullptr, -1, 1);
		for (const auto n : Placed()) {
			const auto l = LandOf(n);
			if (l != Valley() && all[static_cast<std::size_t>(n)] == 0) {
				r.unreached = true;
				problems += std::string{ " " } + Name(l) + " unreached with all tints";
			}
		}
		// The valley on foot, on the land
		const auto walked = Flood(b, g, held, true);
		auto valleyDry = 0;
		for (auto k = 0u; k < g.cell.size(); k++) {
			valleyDry += g.cell[k] == static_cast<std::uint8_t>(home) && g.dry[k] != 0 ? 1 : 0;
		}
		const auto walkedShare = valleyDry == 0 ? 0 : 100 * walked[static_cast<int>(home)] / valleyDry;
		auto roads = 0, valleyRoads = 0;
		for (const auto& c : plan->crossings) {
			roads += c.road ? 1 : 0;
			valleyRoads += c.road && c.a == Valley() ? 1 : 0;
		}
		const auto ms = [](auto a, auto b) { return static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(b - a).count()); };
		// (The lands around the valley : the first letter of each, its share of land, its villages)
		auto lands = std::string{};
		for (auto k = 0; k < RingCount(); k++) {
			const auto l = static_cast<std::size_t>(Around(k));
			lands += (lands.empty() ? "" : " ") + Name(Around(k)).substr(0, 1) + std::to_string(plan->land[l]) + "%/" + std::to_string(plan->villages[l]) + "v";
		}
		for (const auto& isle : plan->isles) {
			const auto l = static_cast<std::size_t>(isle.land);
			// (Its middle, the middle of its ford)
			const auto toward = isle.ford;
			const auto ford = isle.radius + Layout().moat / 2.;
			lands += " island " + Name(isle.land).substr(0, 1) + std::to_string(plan->land[l]) + "%/" + std::to_string(plan->villages[l]) + "v r" + std::to_string(isle.radius)
				+ " at " + std::to_string(isle.middle.first) + "," + std::to_string(isle.middle.second) + " ford " + std::to_string(isle.middle.first + static_cast<int>(std::lround(ford * std::cos(toward))))
				+ "," + std::to_string(isle.middle.second + static_cast<int>(std::lround(ford * std::sin(toward))));
		}
		std::snprintf(buffer, sizeof buffer, "%lld ok start+%d valley %d (land %d%%, walked %d%%, %d villages) outer %d lands %s crossings %zu (roads %d, out of the valley %d) fit %lld ms (last start : shape %lld, crossings %lld) check %lld ms%s",
			static_cast<long long>(seed), plan->moved, plan->valley, plan->valleyLand, walkedShare, plan->valleyVillages, plan->outer, lands.c_str(),
			plan->crossings.size(), roads, valleyRoads, ms(begin, fitted), plan->chooseMs, plan->placeMs, ms(fitted, std::chrono::steady_clock::now()), problems.c_str());
		r.line = buffer;
		return r;
	}

	std::array<std::uint8_t, 3> Colour(const Land l, const bool dry) {
		static const std::array<std::array<std::uint8_t, 3>, 6> lands = { {
			{ 196, 120, 200 }, // Pinceaux
			{ 110, 180, 90 },  // Racines
			{ 220, 120, 70 },  // Forges
			{ 90, 150, 220 },  // Marees
			{ 235, 215, 150 }, // Valley
			{ 160, 160, 160 }, // Beyond
		} };
		if (l == PaperLand()) {
			return { 250, 246, 232 };
		}
		// (A land : the colour of the base faction it is like)
		auto c = lands[static_cast<std::size_t>(IsLand(l) ? Like(static_cast<int>(l)) : 4 + static_cast<int>(l) - ValleyNumber)];
		if (!dry) {
			for (auto& v : c) {
				v = static_cast<std::uint8_t>(v * 0.45);
			}
		}
		return c;
	}

	// The seasons : spring, summer, autumn, winter
	const std::array<std::array<std::uint8_t, 3>, 4> Seasons = { { { 255, 120, 180 }, { 255, 220, 0 }, { 200, 90, 0 }, { 0, 230, 255 } } };

	void Draw(worldgen::Infinite& world, const Borders& b, const Grid& g, const std::string& out, const int tints) {
		auto image = worldgen::RgbImage{ Side, Side };
		auto reached = std::vector<int>{};
		if (tints >= 0) {
			Flood(b, g, tints, false, &reached);
		}
		for (auto j = 0; j < Side; j++) {
			for (auto i = 0; i < Side; i++) {
				const auto k = static_cast<std::size_t>(j) * Side + i;
				const auto c = g.cell[k];
				auto colour = std::array<std::uint8_t, 3>{};
				if (c >= CrossingCell) {
					const auto& crossing = b.plan().crossings[c - CrossingCell];
					auto season = 0;
					while (season < 3 && (crossing.tints & (1 << season)) == 0) {
						season++;
					}
					// (Two tints : striped)
					auto second = season + 1;
					while (second < 4 && (crossing.tints & (1 << second)) == 0) {
						second++;
					}
					const auto striped = second < 4 && crossing.tints != 15 && ((i + j) / 2) % 2 == 1;
					colour = crossing.tints == 15 ? std::array<std::uint8_t, 3>{ 40, 40, 40 } : Seasons[static_cast<std::size_t>(striped ? second : season)];
				} else if (g.moat[k] != 0) {
					// (The moat of an island : deep, its ford lighter)
					colour = g.moat[k] == 2 ? std::array<std::uint8_t, 3>{ 120, 200, 240 } : std::array<std::uint8_t, 3>{ 30, 70, 160 };
				} else {
					colour = Colour(static_cast<Land>(c), g.dry[k] != 0);
				}
				if (tints >= 0 && reached[k] == -2 && static_cast<Land>(c) != PaperLand()) {
					for (auto& v : colour) {
						v = static_cast<std::uint8_t>(v / 3);
					}
				}
				const auto x = g.x(i), y = g.y(j);
				if (world.onRoad(x, y)) {
					colour = { 120, 70, 30 };
				}
				std::copy(colour.begin(), colour.end(), image.at(i, j));
			}
		}
		const auto dot = [&](const int x, const int y, const int radius, std::array<std::uint8_t, 3> colour) {
			const auto ci = (x - g.sx + Reach) / Step, cj = (y - g.sy + Reach) / Step;
			for (auto dj = -radius; dj <= radius; dj++) {
				for (auto di = -radius; di <= radius; di++) {
					if (ci + di >= 0 && cj + dj >= 0 && ci + di < Side && cj + dj < Side && di * di + dj * dj <= radius * radius) {
						std::copy(colour.begin(), colour.end(), image.at(ci + di, cj + dj));
					}
				}
			}
		};
		// The villages, the stones, the start
		const auto ci = worldgen::FloorDiv(g.sx, worldgen::VillageCell), cj = worldgen::FloorDiv(g.sy, worldgen::VillageCell);
		for (auto j = cj - 7; j <= cj + 7; j++) {
			for (auto i = ci - 7; i <= ci + 7; i++) {
				if (const auto* v = world.village(i, j)) {
					dot(v->v.center.first, v->v.center.second, 5, { 30, 30, 30 });
				}
			}
		}
		for (const auto& c : b.plan().crossings) {
			dot(c.stoneA.first, c.stoneA.second, 2, { 0, 0, 0 });
			dot(c.stoneB.first, c.stoneB.second, 2, { 0, 0, 0 });
		}
		dot(g.sx, g.sy, 7, { 230, 0, 0 });
		worldgen::WriteFile(out, worldgen::EncodePng(image));
	}

	// The fingerprint of a world's borders : its plan as saved, the place of every block around the start (landAt, crossingAt) and the
	// paper (paperAt, to a thousandth) : the same line, the same borders (a change of their code that must change nothing : before, after)
	std::string Fingerprint(const std::int64_t seed) {
		auto world = worldgen::Infinite{ seed };
		const auto plan = Fit(world);
		if (!plan) {
			return std::to_string(seed) + " refused";
		}
		const auto b = Borders{ *plan, world.seed() };
		auto saved = std::ostringstream{};
		Save(*plan, saved);
		auto h = std::uint64_t{ 1469598103934665603ULL };
		const auto mix = [&h](const std::int64_t v) {
			h ^= static_cast<std::uint64_t>(v);
			h *= 1099511628211ULL;
		};
		// (Without what the plan keeps for the saves made before a pack, its lands placed : the ring "around", the coasts of the islands)
		auto text = std::istringstream{ saved.str() };
		for (auto line = std::string{}; std::getline(text, line);) {
			if (line.rfind("around ", 0) == 0 || line.rfind("coasts ", 0) == 0) {
				continue;
			}
			for (const auto c : line + "\n") {
				mix(c);
			}
		}
		const auto planHash = h;
		// (The base's : 760 ; wider for islands)
		const auto Reach = std::max(760, b.reach() + 40);
		const auto [sx, sy] = plan->start;
		for (auto y = sy - Reach; y <= sy + Reach; y++) {
			for (auto x = sx - Reach; x <= sx + Reach; x++) {
				mix(static_cast<int>(b.landAt(x, y)));
				mix(b.crossingAt(x, y));
				if ((x & 3) == 0 && (y & 3) == 0) {
					mix(std::llround(b.paperAt(x + 0.5, y + 0.5) * 1000.));
				}
			}
		}
		char line[96];
		std::snprintf(line, sizeof line, "%lld plan %016llx blocks %016llx", static_cast<long long>(seed), static_cast<unsigned long long>(planHash), static_cast<unsigned long long>(h));
		return line;
	}

	int Fingerprints(const std::int64_t first, const std::int64_t last, const int jobs) {
		auto lines = std::vector<std::string>(static_cast<std::size_t>(last - first + 1));
		auto next = std::atomic<std::int64_t>{ first };
		auto workers = std::vector<std::thread>{};
		for (auto w = 0; w < jobs; w++) {
			workers.emplace_back([&]() {
				for (auto seed = next++; seed <= last; seed = next++) {
					lines[static_cast<std::size_t>(seed - first)] = Fingerprint(seed);
				}
			});
		}
		for (auto& w : workers) {
			w.join();
		}
		for (const auto& l : lines) {
			std::printf("%s\n", l.c_str());
		}
		return 0;
	}

	int Checks(const std::vector<std::int64_t>& seeds, const int jobs, const bool test) {
		auto next = std::atomic<std::size_t>{ 0 };
		auto lock = std::mutex{};
		auto accepted = 0, leaks = 0, unreached = 0, total = 0, moved = 0;
		// (The first world accepted, in the order of the seeds : its crossings opened by mistake)
		auto opened = std::map<std::int64_t, std::pair<int, int>>{};
		auto workers = std::vector<std::thread>{};
		for (auto w = 0; w < jobs; w++) {
			workers.emplace_back([&]() {
				for (auto i = next++; i < seeds.size(); i = next++) {
					const auto seed = seeds[i];
					const auto r = Check(seed);
					auto guard = std::lock_guard{ lock };
					std::printf("%s\n", r.line.c_str());
					std::fflush(stdout);
					total++;
					accepted += r.accepted ? 1 : 0;
					moved += r.accepted && r.line.find(" ok start+0 ") == std::string::npos ? 1 : 0;
					leaks += r.leak ? 1 : 0;
					unreached += r.unreached ? 1 : 0;
					if (r.accepted) {
						opened[seed] = { r.broken, r.caught };
					}
				}
			});
		}
		for (auto& w : workers) {
			w.join();
		}
		// The check can fail : in the first world accepted, each crossing out of the valley opened with no tint must leak into its land (Check)
		auto broken = 0, caught = 0;
		for (const auto& [seed, crossings] : opened) {
			if (crossings.first > 0) {
				broken = crossings.first;
				caught = crossings.second;
				break;
			}
		}
		std::printf("crossings opened by mistake : %d of %d seen\n", caught, broken);
		std::printf("worlds %d : accepted %d (%d with the start moved), refused %d ; leaks %d, unreached %d\n", total, accepted, moved, total - accepted, leaks, unreached);
		if (!test) {
			return 0;
		}
		// (The worlds of a random seed are drawn again : a few refused cost a few tries)
		return leaks == 0 && unreached == 0 && accepted * 100 >= total * 80 && broken > 0 && caught == broken ? 0 : 1;
	}
}

namespace {
	// A block of an Etude the trainer walks on (WorldStreamer::stageEtude : its floors, the bed dried ; the water, the walls, the rocks stop)
	bool Walked(const EtudeCell c) {
		return CellOf(c).walked();
	}

	// The window of an Etude (its band, its landings, the ground around them)
	constexpr int EtudeReach = Paper / 2 + 6;

	// The second ring (Island) : a patch of paper in the Beyond, the Beyond all around it (walked around : its puzzle is the patch alone)
	bool Ring2(const Borders& b, const int k) { return b.plan().crossings[static_cast<std::size_t>(k)].line == IslandLine(); }

	// Where the trainer comes from on a side of the Etude k (-1 : the land a, 1 : b) : the ground of that land around it (a side may have no
	// landing : the border bends, its band meets the land) ; the second ring : its landings
	std::vector<worldgen::Block> Sides(const Borders& b, const int k, const int side) {
		const auto& c = b.plan().crossings[static_cast<std::size_t>(k)];
		auto out = std::vector<worldgen::Block>{};
		for (auto y = c.at.second - EtudeReach; y <= c.at.second + EtudeReach; y++) {
			for (auto x = c.at.first - EtudeReach; x <= c.at.first + EtudeReach; x++) {
				const auto part = b.etudePart(k, x, y);
				const auto ours = (b.crossingFrame(k, x + 0.5, y + 0.5).second < 0.) == (side < 0);
				if (Ring2(b, k) ? part == EtudePart::Landing && ours : part == EtudePart::Out && b.landAt(x, y) == (side < 0 ? c.a : c.b)) {
					out.push_back({ x, y });
				}
			}
		}
		return out;
	}

	// From a side of the Etude k ("from" : Sides) to the other, through its window (out of the Etude : the ground of a land, the paper stops ;
	// the second ring : the Etude only), in the state "state" ; "change" : its season (one of the crossing's) and its lever changed where the trainer can (its
	// stones : on a landing, on its crest)
	bool Across(const Borders& b, const int k, const int from, const EtudeState& state, const bool change) {
		const auto& c = b.plan().crossings[static_cast<std::size_t>(k)];
		const auto x0 = c.at.first - EtudeReach, y0 = c.at.second - EtudeReach, side = 2 * EtudeReach + 1;
		const auto inside = [&](const int x, const int y) { return x >= x0 && y >= y0 && x < x0 + side && y < y0 + side; };
		// (A state : the season + 1 (0 : none), the lever)
		const auto index = [&](const int x, const int y, const int season, const bool lever) {
			return ((static_cast<std::size_t>(y - y0) * side + static_cast<std::size_t>(x - x0)) * 5 + static_cast<std::size_t>(season + 1)) * 2 + (lever ? 1 : 0);
		};
		const auto walked = [&](const int x, const int y, const EtudeState& s) {
			const auto cell = b.etudeCell(k, x, y, s);
			return cell == Cells::Out ? !Ring2(b, k) && b.landAt(x, y) != PaperLand() : Walked(cell);
		};
		auto goal = std::vector<bool>(static_cast<std::size_t>(side) * side, false);
		for (const auto& [x, y] : Sides(b, k, -from)) {
			goal[static_cast<std::size_t>(y - y0) * side + static_cast<std::size_t>(x - x0)] = true;
		}
		auto seen = std::vector<bool>(static_cast<std::size_t>(side) * side * 10, false);
		struct Node { int x, y, season; bool lever; };
		auto queue = std::vector<Node>{};
		for (const auto& [x, y] : Sides(b, k, from)) {
			queue.push_back({ x, y, state.season, state.lever });
			seen[index(x, y, state.season, state.lever)] = true;
		}
		for (auto i = std::size_t{ 0 }; i < queue.size(); i++) {
			const auto n = queue[i];
			if (goal[static_cast<std::size_t>(n.y - y0) * side + static_cast<std::size_t>(n.x - x0)]) {
				return true;
			}
			const auto s = EtudeState{ n.season, n.lever, state.done };
			auto next = std::vector<Node>{};
			if (change && (b.etudePart(k, n.x, n.y) == EtudePart::Landing || std::abs(b.crossingFrame(k, n.x + 0.5, n.y + 0.5).second) < 1.25)) {
				for (auto season = 0; season < 4; season++) {
					if ((c.tints & (1 << season)) != 0) {
						next.push_back({ n.x, n.y, season, n.lever });
					}
				}
				next.push_back({ n.x, n.y, n.season, !n.lever });
			}
			for (const auto& [dx, dy] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } }) {
				const auto x = n.x + dx, y = n.y + dy;
				if (inside(x, y) && walked(x, y, s)) {
					next.push_back({ x, y, n.season, n.lever });
				}
			}
			for (const auto& m : next) {
				const auto key = index(m.x, m.y, m.season, m.lever);
				if (!seen[key]) {
					seen[key] = true;
					queue.push_back(m);
				}
			}
		}
		if (std::getenv("SAD_ACROSS_DUMP") && std::atoi(std::getenv("SAD_ACROSS_DUMP")) == k) {
			std::fprintf(stderr, "from %d season %d lever %d done %d change %d\n", from, state.season, state.lever ? 1 : 0, state.done ? 1 : 0, change ? 1 : 0);
			auto reached = std::vector<bool>(static_cast<std::size_t>(side) * side, false);
			for (const auto& n : queue) reached[static_cast<std::size_t>(n.y - y0) * side + static_cast<std::size_t>(n.x - x0)] = true;
			for (auto y = y0; y < y0 + side; y++) {
				auto line = std::string{};
				for (auto x = x0; x < x0 + side; x++) {
					const auto i = static_cast<std::size_t>(y - y0) * side + static_cast<std::size_t>(x - x0);
					const auto cell = b.etudeCell(k, x, y, state);
					line += reached[i] ? 'R' : goal[i] ? 'G' : walked(x, y, state) ? (cell == Cells::Out ? ',' : 'w') : (b.landAt(x, y) == PaperLand() ? '#' : 'x');
				}
				std::fprintf(stderr, "%s\n", line.c_str());
			}
			std::fprintf(stderr, "\n");
		}
		return false;
	}

	int Etudes(const long long first, const long long last) {
		auto failures = 0, etudes = 0;
		for (auto seed = first; seed <= last; seed++) {
			auto world = worldgen::Infinite{ seed };
			const auto plan = Fit(world);
			auto b = plan ? Borders{ *plan, world.seed() } : Borders{ world };
			b.addIslands(world);
			for (auto k = 0; k < static_cast<int>(b.plan().crossings.size()); k++) {
				const auto& e = EtudeOf(b.plan().crossings[static_cast<std::size_t>(k)]);
				// (The haunted cave : crossed through its rooms, World/Dungeon/Cave : sad_dungeon)
				if (e.empty() || IsCave(e)) {
					continue;
				}
				etudes++;
				auto wrong = std::string{};
				const auto found = EtudeState{};
				const auto done = EtudeState{ -1, false, true };
				if (Sides(b, k, -1).empty() || Sides(b, k, 1).empty()) {
					wrong += " a side out of its window";
				} else {
					for (const auto from : { -1, 1 }) {
						if (Across(b, k, from, found, false)) {
							wrong += from < 0 ? " open from a as it is found" : " open from b as it is found";
						}
						if (!Across(b, k, from, done, false)) {
							wrong += from < 0 ? " closed from a once done" : " closed from b once done";
						}
					}
					if (!Across(b, k, -1, found, true) && !Across(b, k, 1, found, true)) {
						wrong += " no way across by its seasons and its lever";
					}
				}
				// What its script places aside on its crest (the kiln) : on the crest, walked to
				if (auto* rules = Rules(); rules != nullptr) {
					for (const auto& thing : rules->things(e)) {
						auto in = std::istringstream{ thing };
						auto anchor = std::string{};
						auto n = 0;
						if ((in >> anchor) && anchor == "aside" && (in >> n)) {
							const auto spot = b.etudeAside(k, n);
							if (b.etudeCell(k, spot.first, spot.second, found) != Cells::Deck) {
								wrong += " its thing aside " + std::to_string(n) + " off its crest (" + std::to_string(spot.first) + ", " + std::to_string(spot.second) + ")";
							}
						}
					}
				}
				failures += wrong.empty() ? 0 : 1;
				const auto& at = b.plan().crossings[static_cast<std::size_t>(k)].at;
				std::printf("%lld %s %d at (%d, %d) :%s\n", seed, e.c_str(), k, at.first, at.second, wrong.empty() ? " ok" : wrong.c_str());
			}
			// An Etude that stands inside a land when its lands have no crossing of it (INSIDE : the herbarium, where the Racines and the
			// Pinceaux touch by a ford of the miasm) : somewhere in every world accepted where its two lands are
			for (const auto& inside : plan ? EtudesInside() : std::vector<EtudeInside>{}) {
				const auto a = LandOfKey(inside.a), c = LandOfKey(inside.b);
				if (a < 0 || c < 0 || !IsLand(LandOf(a)) || !IsLand(LandOf(c))) {
					continue;
				}
				const auto& crossings = b.plan().crossings;
				if (std::none_of(crossings.begin(), crossings.end(), [&](const Crossing& x) { return EtudeOf(x) == inside.name; })) {
					failures++;
					std::printf("%lld %s : placed nowhere (inside %s)\n", seed, inside.name.c_str(), inside.land.c_str());
				}
			}
		}
		std::printf("etudes %d : %d wrong\n", etudes, failures);
		return failures == 0 && etudes > 0 ? 0 : 1;
	}
}

// "a,b,c" : a, b, c
static std::vector<std::string> Split(const std::string& text, const char by) {
	auto out = std::vector<std::string>{};
	auto in = std::istringstream{ text };
	for (auto part = std::string{}; std::getline(in, part, by);) {
		if (!part.empty()) {
			out.push_back(part);
		}
	}
	return out;
}

// The packs laid as the game lays them : those that come with it, then those of SAD_PACKS (none given : those that come with it alone, never
// the packs.txt of a copy of the game ; ctest sad_route_novalley... name theirs)
static void LayPacks() {
	setenv("SAD_PACKS", "", 0);
	auto errors = std::vector<std::string>{};
	packs::Use(errors);
	// (The world of a pick : the land packs apart, as the game lays the world of a save, packs::UseWorld ; "check" asks for it)
	if (const auto* apart = std::getenv("SAD_WORLD_APART"); apart != nullptr && *apart != '\0') {
		packs::UseWorld(Split(apart, ','), errors);
	}
	for (const auto& error : errors) {
		std::fprintf(stderr, "%s\n", error.c_str());
	}
}

int main(int argc, char** argv) {
	const auto mode = std::string{ argc > 1 ? argv[1] : "" };
	// (SAD_PACKS : their world, laid over the data as the game lays them : their biomes move the lands, the places ; from the folder of the game)
	LayPacks();
	// (The rules of the Etudes, their pairs, the lands : their scripts, Data/World, from the folder of the game ; the packs laid first)
	worldgen::UseScriptHooks();
	worldgen::UseBiomes("./Data/World/biomes.ini");
	if (!Layout().isles.empty()) {
		Reach = 1500;
		Side = 2 * Reach / Step + 1;
	}
	if (mode == "seeds" && argc >= 4) {
		auto seeds = std::vector<std::int64_t>{};
		for (const auto& seed : Split(argv[2], ',')) {
			seeds.push_back(std::atoll(seed.c_str()));
		}
		return Checks(seeds, std::atoi(argv[3]), argc > 4 && std::string{ argv[4] } == "test");
	}
	if ((mode == "check" || mode == "test" || mode == "pick") && argc >= 4) {
		// The worlds by the land packs their seed picks (the Tomes : SaveSlots::Create ; Data/World/layout.miniska PER_WORLD) : each pick laid
		// as the game lays it (packs::UseWorld), its worlds checked ; "pick" : only what each seed picks
		const auto lands = packs::LandPacks(packs::Installed());
		const auto count = worldgen::LandsPerWorld();
		auto groups = std::map<std::vector<std::string>, std::vector<std::int64_t>>{};
		for (auto seed = std::atoll(argv[2]); seed <= std::atoll(argv[3]); seed++) {
			const auto picked = packs::Pick(packs::Installed(), seed, count);
			if (mode == "pick") {
				auto line = std::string{};
				for (const auto& id : lands) {
					line += " " + (std::find(picked.begin(), picked.end(), id) == picked.end() ? "-" + id : id);
				}
				std::printf("%lld :%s\n", static_cast<long long>(seed), line.c_str());
				continue;
			}
			auto apart = std::vector<std::string>{};
			for (const auto& id : lands) {
				if (std::find(picked.begin(), picked.end(), id) == picked.end()) {
					apart.push_back(id);
				}
			}
			groups[apart].push_back(seed);
		}
		if (mode == "pick") {
			std::printf("land packs %zu, %d a world\n", lands.size(), count);
			return 0;
		}
		const auto jobs = argc > 4 ? std::atoi(argv[4]) : static_cast<int>(std::max(1U, std::thread::hardware_concurrency()));
		if (groups.size() == 1 && groups.begin()->first.empty()) {
			return Checks(groups.begin()->second, jobs, mode == "test");
		}
		// (Each pick in a process of its own, laid before anything is read, as the game lays the world of a save : SAD_WORLD_APART)
		auto failed = 0;
		for (const auto& [apart, seeds] : groups) {
			auto ids = std::string{}, list = std::string{};
			for (const auto& id : apart) {
				ids += (ids.empty() ? "" : ",") + id;
			}
			for (const auto seed : seeds) {
				list += (list.empty() ? "" : ",") + std::to_string(seed);
			}
			std::printf("the worlds without %s (%zu)\n", ids.c_str(), seeds.size());
			std::fflush(stdout);
			const auto command = "SAD_WORLD_APART=" + ids + " '" + std::filesystem::read_symlink("/proc/self/exe").string() + "' seeds " + list + " " + std::to_string(jobs) + (mode == "test" ? " test" : "");
			failed += std::system(command.c_str()) != 0 ? 1 : 0;
		}
		return failed == 0 ? 0 : 1;
	}
	if (mode == "order") {
		// The lands numbered as a save numbers them (its order, World/Hooks/ScriptHooks UseLandOrder : the keys given, as its [World] lands) :
		// each land of the save keeps its number, those added after them ; printed, "kept" or "MOVED"
		const auto saved = std::vector<std::string>(argv + 2, argv + argc);
		worldgen::UseLandOrder(saved);
		const auto now = worldgen::LandOrder();
		auto kept = true;
		for (std::size_t k = 0; k < now.size(); k++) {
			std::printf("%zu %s\n", k, now[k].c_str());
		}
		for (std::size_t k = 0; k < saved.size(); k++) {
			kept = kept && k < now.size() && now[k] == saved[k];
		}
		std::printf("%s\n", kept ? "kept" : "MOVED");
		return kept ? 0 : 1;
	}
	if (mode == "lands") {
		// The lands gathered from their files (Data/World/lands/<key>.miniska) : printed ; --write : the base's Data/World/lands.miniska (its
		// own lands alone, no pack laid) and the one of the script tests, tests/layer/Data/World/lands.miniska (the packs that come with the
		// game laid : as the game reads it) ; --check : they are
		auto errors = std::vector<std::string>{};
		const auto gathered = worldgen::GatheredLands(errors);
		if (gathered.empty()) {
			std::fprintf(stderr, "nothing gathered (a pack with its own lands.miniska, or a mistake)\n");
			return 1;
		}
		const auto option = std::string{ argc > 2 ? argv[2] : "" };
		if (option != "--write" && option != "--check") {
			std::printf("%s", gathered.c_str());
			return 0;
		}
		// (The base alone : each pack that comes with the game left out, "-<its folder's name>")
		auto none = std::string{};
		{
			auto in = std::ifstream{ "Data/Packs/base.ini", std::ios::binary };
			for (auto line = std::string{}; std::getline(in, line);) {
				if (line.rfind("packs=", 0) != 0) {
					continue;
				}
				auto list = std::istringstream{ line.substr(6) };
				for (auto part = std::string{}; std::getline(list, part, ',');) {
					part.erase(0, part.find_first_not_of(" \t\r"));
					part.erase(part.find_last_not_of(" \t\r") + 1);
					if (!part.empty()) {
						none += (none.empty() ? "-" : ":-") + std::filesystem::path{ part }.filename().string();
					}
				}
			}
		}
		setenv("SAD_PACKS", none.c_str(), 1);
		packs::Use(errors);
		const auto alone = worldgen::GatheredLands(errors);
		const auto files = std::vector<std::pair<std::string, std::string>>{ { "Data/World/lands.miniska", alone }, { "tests/layer/Data/World/lands.miniska", gathered } };
		auto wrong = 0;
		for (const auto& [path, text] : files) {
			if (option == "--write") {
				std::filesystem::create_directories(std::filesystem::path{ path }.parent_path());
				std::ofstream{ path, std::ios::binary } << text;
				std::printf("%s written\n", path.c_str());
				continue;
			}
			auto file = std::ifstream{ path, std::ios::binary };
			const auto disk = std::string{ std::istreambuf_iterator<char>{ file }, std::istreambuf_iterator<char>{} };
			if (disk != text) {
				std::printf("%s is not the lands gathered from their files : tools/border-lab lands --write\n", path.c_str());
				wrong++;
			} else {
				std::printf("%s : the lands gathered from their files\n", path.c_str());
			}
		}
		return wrong > 0 ? 1 : 0;
	}
	if (mode == "hash" && argc >= 4) {
		const auto jobs = argc > 4 ? std::atoi(argv[4]) : static_cast<int>(std::max(1U, std::thread::hardware_concurrency()));
		return Fingerprints(std::atoll(argv[2]), std::atoll(argv[3]), jobs);
	}
	if (mode == "land" && argc >= 7) {
		// The land of each block of a window : # paper, = a crossing, . the valley, R F P M the lands, ~ beyond, w the moat of an island, f its ford (as walls.miniska prints them)
		auto world = worldgen::Infinite{ std::atoll(argv[2]) };
		const auto plan = Fit(world);
		const auto b = plan ? Borders{ *plan, world.seed() } : Borders{ world };
		const auto x0 = std::atoi(argv[3]), y0 = std::atoi(argv[4]), w = std::atoi(argv[5]), h = std::atoi(argv[6]);
		for (auto y = y0; y < y0 + h; y++) {
			auto line = std::string{};
			for (auto x = x0; x < x0 + w; x++) {
				const auto l = b.landAt(x, y);
				auto ford = false;
				const auto water = b.moatAt(x, y, ford) >= 1.;
				line += b.crossingAt(x, y) >= 0 ? '=' : l == PaperLand() ? '#' : water ? (ford ? 'f' : 'w') : l == Valley() ? '.' : l == Beyond() ? '~' : Name(l)[0];
			}
			std::printf("%s\n", line.c_str());
		}
		return 0;
	}
	if (mode == "terrain" && argc >= 7) {
		// The ground of each block of a window, the moats of the islands lowered as the game makes them : ~ water, , sand, . land, # paper
		// (the island's land in capitals : M), w f the moat and its ford where it is water, = a road, + the flat ground at the ends of a ford
		auto world = worldgen::Infinite{ std::atoll(argv[2]) };
		const auto plan = Fit(world);
		const auto b = plan ? Borders{ *plan, world.seed() } : Borders{ world };
		auto lowered = worldgen::Infinite{ world.seed() };
		lowered.setStart(b.plan().village);
		lowered.setLandMoat([&b](int x, int y, bool& ford) { return b.waterAt(x, y, ford); });
		lowered.setFordWay([&b](int x, int y) { return b.fordWay(x, y); }, b.fordEnds());
		const auto x0 = std::atoi(argv[3]), y0 = std::atoi(argv[4]), w = std::atoi(argv[5]), h = std::atoi(argv[6]);
		for (auto y = y0; y < y0 + h; y++) {
			auto line = std::string{};
			for (auto x = x0; x < x0 + w; x++) {
				const auto l = b.landAt(x, y);
				const auto height = lowered.height(x, y);
				auto ford = false;
				const auto moat = b.moatAt(x, y, ford) >= 1.;
				line += l == PaperLand() ? '#' : height < 0.40 ? (moat ? (ford ? 'f' : 'w') : '~') : lowered.onRoad(x, y) ? '=' : b.fordWay(x, y) ? '+' : height < 0.425 ? ',' : '.';
			}
			std::printf("%s\n", line.c_str());
		}
		return 0;
	}
	if (mode == "places" && argc >= 3) {
		// Where the dungeons are (World/Dungeon/Places) : the masterpiece of each land (its region, the land of its middle), then over the
		// regions around the start, those that have one, inside (the valley, the lands) or in the Beyond
		auto world = worldgen::Infinite{ std::atoll(argv[2]) };
		const auto plan = Fit(world);
		if (!plan) {
			std::printf("refused\n");
			return 1;
		}
		world.setStart(plan->village);
		const auto b = Borders{ *plan, world.seed() };
		const auto places = dungeon::Places{ world, &b };
		// (A faction a land, or the tower : the kind of the base faction it borrows, Data/World/factions)
		const auto kindOf = [](const int faction) { return dungeon::KindOf(faction == borders::Tower() ? borders::BaseTower : borders::Like(faction)); };
		for (const auto& [region, faction] : places.masterpieces()) {
			std::printf("masterpiece %s : region %d %d, its middle in %s\n", kindOf(faction).c_str(), region.first, region.second,
				Name(b.landAt(region.first * 320 + 160, region.second * 320 + 160)).c_str());
		}
		const auto home = worldgen::RegionOf(plan->start.first, plan->start.second);
		auto inside = 0, beyond = 0;
		for (auto ry = home.second - 6; ry <= home.second + 6; ry++) {
			for (auto rx = home.first - 6; rx <= home.first + 6; rx++) {
				const auto kind = places.at(world, rx, ry, { home.first, home.second });
				if (!kind) {
					continue;
				}
				const auto land = b.landAt(rx * 320 + 160, ry * 320 + 160);
				(land == Beyond() ? beyond : inside)++;
				if (land != Beyond()) {
					std::printf("inside : %s at region %d %d (%s)\n", kindOf(*kind).c_str(), rx, ry, Name(land).c_str());
				}
			}
		}
		std::printf("around the start (13 x 13 regions) : %d inside, %d in the Beyond, and the dungeon of the start\n", inside, beyond);
		for (auto ry = home.second - 4; ry <= home.second + 4; ry++) {
			for (auto rx = home.first - 4; rx <= home.first + 4; rx++) {
				if (const auto hole = places.hole(world, rx, ry)) {
					std::printf("blank hole at %d %d (region %d %d, %s)\n", hole->first, hole->second, rx, ry, Name(b.landAt(hole->first, hole->second)).c_str());
				}
			}
		}
		if (const auto& white = places.white()) {
			std::printf("white tower at %d %d (region %d %d)\n", white->first, white->second, places.whiteRegion()->first, places.whiteRegion()->second);
		} else {
			std::printf("no white tower\n");
		}
		if (const auto& lake = places.lake()) {
			std::printf("frozen lake at %d %d (region %d %d)\n", lake->middle.first, lake->middle.second, places.lakeRegion()->first, places.lakeRegion()->second);
		} else {
			std::printf("no frozen lake\n");
		}
		// The Blank islands around (their middle)
		const auto sx = worldgen::FloorDiv(plan->start.first, 320 * BlankSquare), sy = worldgen::FloorDiv(plan->start.second, 320 * BlankSquare);
		for (auto j = sy - 2; j <= sy + 2; j++) {
			for (auto i = sx - 2; i <= sx + 2; i++) {
				if (const auto c = b.blankIsland(i, j)) {
					std::printf("blank island at %d %d\n", c->first, c->second);
				}
			}
		}
		return 0;
	}
	if (mode == "frame" && argc >= 6) {
		// A block seen by the Etude of the crossing k : its frame (u along the way, t across), its land, its crossing, its part, the paper there
		auto world = worldgen::Infinite{ std::atoll(argv[2]) };
		const auto plan = Fit(world);
		auto b = plan ? Borders{ *plan, world.seed() } : Borders{ world };
		b.addIslands(world);
		const auto k = std::atoi(argv[3]), x = std::atoi(argv[4]), y = std::atoi(argv[5]);
		const auto [u, t] = b.crossingFrame(k, x + 0.5, y + 0.5);
		const auto part = b.etudePart(k, x, y);
		std::printf("(%d, %d) : u %.2f t %.2f, land %s, crossing %d, part %s, paper %.2f\n", x, y, u, t, Name(b.landAt(x, y)).c_str(), b.crossingAt(x, y),
			part == EtudePart::Band ? "band" : part == EtudePart::Landing ? "landing" : "out", b.paperAt(x + 0.5, y + 0.5, false));
		return 0;
	}
	if (mode == "etudes" && argc >= 4) {
		return Etudes(std::atoll(argv[2]), std::atoll(argv[3]));
	}
	if (mode == "sites" && argc >= 3) {
		// The dungeons of a world, by kind and by land : the region of the start (the tree), one region in each square of
		// dungeon::Square (the dungeon of its faction : FactionOf), a tower in each square of TowerSquare. A region counted when it has
		// land (5 of 25 of its points out of the sea) and its middle is not the paper : the game may still find no place in one
		// (dungeon::SiteOf, the region built)
		auto world = worldgen::Infinite{ std::atoll(argv[2]) };
		const auto plan = Fit(world);
		const auto b = plan ? Borders{ *plan, world.seed() } : Borders{ world };
		const auto start = b.plan().start;
		const auto home = std::pair<int, int>{ worldgen::FloorDiv(start.first, worldgen::Region), worldgen::FloorDiv(start.second, worldgen::Region) };
		constexpr auto Regions = worldgen::WorldChunks / worldgen::RegionChunks;
		// (A kind a faction, named by the kind of the base it borrows (Like), then the tower and the tree of the start ; a land each, then the
		// valley, the Beyond and the paper)
		const auto factions = LandCount();
		auto kinds = std::vector<std::string>{};
		for (auto f = 0; f < factions; f++) {
			kinds.push_back(dungeon::KindOf(Like(f)) + " (" + Name(LandOf(f)) + ")");
		}
		kinds.push_back(dungeon::KindOf(borders::BaseTower) + " (tower)");
		kinds.push_back(dungeon::KindOf(Like(borders::HomeLand())) + " (the start)");
		auto lands = std::vector<std::string>{};
		for (auto l = 0; l < factions + 3; l++) {
			lands.push_back(l < factions ? Name(LandOf(l)) : std::string{ l == factions ? "valley" : l == factions + 1 ? "beyond" : "paper" });
		}
		auto count = std::vector<std::vector<int>>(kinds.size(), std::vector<int>(lands.size(), 0));
		auto sea = std::vector<int>(kinds.size(), 0);
		for (auto ry = 0; ry < Regions; ry++) {
			for (auto rx = 0; rx < Regions; rx++) {
				const auto first = std::pair<int, int>{ rx, ry } == home;
				const auto chosen = !first && dungeon::Chosen(rx, ry, world.seed());
				const auto tower = !first && !chosen && dungeon::Tower(world, rx, ry, home);
				if (!first && !chosen && !tower) {
					continue;
				}
				const auto kind = static_cast<std::size_t>(first ? factions + 1 : tower ? factions : dungeon::FactionOf(rx, ry));
				auto land = 0;
				for (auto i = 0; i < 25; i++) {
					land += world.ocean(rx * worldgen::Region + 32 + 64 * (i % 5), ry * worldgen::Region + 32 + 64 * (i / 5)) == worldgen::Sea::None ? 1 : 0;
				}
				if (land < 5) {
					sea[kind]++;
					continue;
				}
				count[kind][static_cast<std::size_t>(b.landAt(rx * worldgen::Region + worldgen::Region / 2, ry * worldgen::Region + worldgen::Region / 2))]++;
			}
		}
		std::printf("seed %s : %d x %d regions, the start in region (%d, %d), valley radius %d, outer %d\n", argv[2], Regions, Regions, home.first, home.second, b.plan().valley, b.plan().outer);
		auto all = 0;
		for (std::size_t k = 0; k < kinds.size(); k++) {
			auto total = 0;
			auto line = std::string{};
			for (std::size_t l = 0; l < lands.size(); l++) {
				total += count[k][l];
				if (count[k][l] > 0) {
					line += " " + lands[l] + " " + std::to_string(count[k][l]);
				}
			}
			all += total;
			std::printf("%-20s %4d  (%s ) ; %d more at sea\n", kinds[k].c_str(), total, line.c_str(), sea[k]);
		}
		std::printf("all %d\n", all);
		return 0;
	}
	if (mode == "etudes-dump" && argc >= 4) {
		// Every block of every Etude of each world, in each of its states (the season -1 .. 3, its lever, done) : a line a block, "<seed> <k>
		// <x> <y> <season> <lever> <done> <cell>" (Borders::etudeCell) ; the same before and after a change of the rules of the Etudes
		for (auto seed = std::atoll(argv[2]); seed <= std::atoll(argv[3]); seed++) {
			auto world = worldgen::Infinite{ seed };
			const auto plan = Fit(world);
			if (!plan) {
				continue;
			}
			auto b = Borders{ *plan, world.seed() };
			b.addIslands(world);
			for (auto k = 0; k < static_cast<int>(b.plan().crossings.size()); k++) {
				const auto& c = b.plan().crossings[static_cast<std::size_t>(k)];
				if (EtudeOf(c).empty()) {
					continue;
				}
				for (auto y = c.at.second - 24; y <= c.at.second + 24; y++) {
					for (auto x = c.at.first - 24; x <= c.at.first + 24; x++) {
						for (auto season = -1; season < 4; season++) {
							for (auto flags = 0; flags < 4; flags++) {
								const auto cell = b.etudeCell(k, x, y, EtudeState{ season, (flags & 1) != 0, (flags & 2) != 0 });
								if (cell != Cells::Out) {
									std::printf("%lld %d %d %d %d %d %d %s\n", seed, k, x, y, season, flags & 1, flags >> 1, CellOf(cell).name.c_str());
								}
							}
						}
					}
				}
			}
		}
		return 0;
	}
	if (mode == "etude" && argc >= 8) {
		// The Etude of the crossing k (Borders::etudeCell), in a state (the season painted, -1 none ; its lever ; done) : . out, = a deck (its
		// landings, its crest), ~ water, _ a bed, o lilies, r rocks, # the ravine, v vines, t the thicket, , ashes ; the cave : k its rock,
		// m a mouth, c the curtain of leaves, x the chasm, i its ice, f its floor ; the gallery : a its raft, C a canvas ; the dam : w its wall ; in capitals : a block of
		// land in its band (an island the edge of the paper left)
		auto world = worldgen::Infinite{ std::atoll(argv[2]) };
		const auto plan = Fit(world);
		const auto b = plan ? Borders{ *plan, world.seed() } : Borders{ world };
		const auto k = std::atoi(argv[3]);
		const auto x0 = std::atoi(argv[4]), y0 = std::atoi(argv[5]), w = std::atoi(argv[6]), h = std::atoi(argv[7]);
		const auto state = EtudeState{ argc > 8 ? std::atoi(argv[8]) : -1, argc > 9 && std::atoi(argv[9]) != 0, argc > 10 && std::atoi(argv[10]) != 0 };
		// (A letter a cell : the base's, the first letter of the name of another)
		const auto letter = [](const EtudeCell cell) {
			static const auto letters = std::map<std::string, char>{ { "out", '.' }, { "water", '~' }, { "bed", '_' }, { "lily", 'o' }, { "rocks", 'r' }, { "deck", '=' },
				{ "ravine", '#' }, { "vines", 'v' }, { "thicket", 't' }, { "ashes", ',' }, { "rock", 'k' }, { "mouth", 'm' }, { "curtain", 'c' }, { "chasm", 'x' },
				{ "ice", 'i' }, { "cave_floor", 'f' }, { "raft", 'a' }, { "canvas", 'C' }, { "dam_wall", 'w' } };
			const auto& name = CellOf(cell).name;
			const auto found = letters.find(name);
			return found != letters.end() ? found->second : name.empty() ? '?' : name[0];
		};
		for (auto y = y0; y < y0 + h; y++) {
			auto line = std::string{};
			for (auto x = x0; x < x0 + w; x++) {
				const auto cell = b.etudeCell(k, x, y, state);
				const auto shown = letter(cell);
				line += cell != Cells::Out && b.etudePart(k, x, y) == EtudePart::Band && b.landAt(x, y) != PaperLand() ? static_cast<char>(std::toupper(shown)) : shown;
			}
			std::printf("%s\n", line.c_str());
		}
		return 0;
	}
	if (mode == "rings" && argc >= 6) {
		// The outer rings of the saves made before a pack (SAD_PACKS : the lands now) : the save's order and what its world placed (its ring
		// "around", its islands "<land>:<coast>"), the lands it did not place given a ring past it (Borders::growRings) ; for each world, the
		// places of the Beyond (the white tower, the frozen lake) where they were before it, the ring fitted : "ok", else why
		const auto first = std::atoll(argv[2]), last = std::atoll(argv[3]);
		const auto split = [](const std::string& text, const char by) {
			auto out = std::vector<std::string>{};
			auto in = std::istringstream{ text };
			for (auto item = std::string{}; std::getline(in, item, by);) {
				if (!item.empty()) {
					out.push_back(item);
				}
			}
			return out;
		};
		auto placed = worldgen::Placed{};
		placed.around = split(argv[5], ',');
		for (auto a = 6; a < argc; a++) {
			const auto pair = split(argv[a], ':');
			if (pair.size() == 2) {
				placed.isles.push_back(pair[0] + " " + pair[1]);
			}
		}
		worldgen::UseLandOrder(split(argv[4], ','), placed);
		const auto one = [&](const std::int64_t seed) -> std::string {
			auto world = worldgen::Infinite{ seed };
			const auto plan = Fit(world);
			if (!plan) {
				return std::string{ "seed " } + std::to_string(seed) + " : no plan";
			}
			// (Before : the borders of the plan as it is, its places all found now ; they keep a pointer to their borders)
			const auto kept = Borders{ *plan, seed };
			const auto before = dungeon::Places{ world, &kept };
			before.smalls(world);
			before.neutrals(world);
			before.peaks(world);
			auto b = Borders{ *plan, seed };
			auto refused = std::string{};
			const auto grown = b.growRings(world, [](int, int) { return false; }, 0, refused);
			auto why = std::string{};
			if (!grown || b.plan().rings.empty()) {
				why = "no ring : " + refused;
			} else {
				const auto after = dungeon::Places{ world, &b };
				if (before.white() != after.white()) {
					why += " the white tower moved";
				}
				if (before.lakeRegion() != after.lakeRegion()) {
					why += " the frozen lake moved";
				}
				// (The places of the lands of before : where they were)
				for (auto l = 0; l < LandCount(); l++) {
					const auto at = static_cast<std::size_t>(l);
					if (IsOuter(LandOf(l))) {
						continue;
					}
					const auto same = [](const auto& a, const auto& b) { return a.has_value() == b.has_value() && (!a || *a == *b); };
					for (std::size_t k = 0; k < 2; k++) {
						const auto& s0 = before.smalls(world)[at][k];
						const auto& s1 = after.smalls(world)[at][k];
						if (s0.has_value() != s1.has_value() || (s0 && s0->entrance != s1->entrance)) {
							why += " a small dungeon of land " + std::to_string(l) + " moved";
						}
					}
					for (std::size_t k = 0; k < dungeon::Places::Neutrals; k++) {
						if (!same(before.neutrals(world)[at][k], after.neutrals(world)[at][k])) {
							why += " a neutral structure of land " + std::to_string(l) + " moved";
						}
					}
					if (!same(before.peaks(world)[at], after.peaks(world)[at])) {
						why += " the peak of land " + std::to_string(l) + " moved";
					}
				}
				for (const auto& [region, land] : before.masterpieces()) {
					const auto found = after.masterpieces().find(region);
					if (found == after.masterpieces().end() || found->second != land) {
						why += " the masterpiece of land " + std::to_string(land) + " moved";
					}
				}
				// (Its route : every goal, the new lands' too, from the start of each faction)
				const auto r = route::Of(b.plan(), route::Rules{});
				for (auto f = 0; f < LandCount(); f++) {
					for (const auto& [id, lacks] : IsBlank(LandOf(f)) ? route::Walk{}.unreached : route::Solve(r, f).unreached) {
						why += " from land " + std::to_string(f) + ", " + id + " never (" + lacks + ")";
					}
				}
				// (The places of its lands : room for each, as for the lands of a plan fitted)
				if (const auto missing = dungeon::PlacesMissing(b.plan(), world); !missing.empty()) {
					why += " " + missing;
				}
			}
			const auto& ring = b.plan().rings.empty() ? Plan::Ring{} : b.plan().rings.back();
			char line[64];
			std::snprintf(line, sizeof line, " (ring from %d, at %.2f)", ring.inner, ring.rotation);
			// (SAD_RING_PNG, one world : its picture)
			if (const auto* png = std::getenv("SAD_RING_PNG"); png != nullptr && first == last) {
				Reach = b.reach() + 40;
				Side = 2 * Reach / Step + 1;
				Draw(world, b, Make(b, &world, true), png, -1);
			}
			return std::string{ "seed " } + std::to_string(seed) + " : " + (why.empty() ? std::string{ "ok" } : "WRONG" + why) + line;
		};
		// (A world a thread, printed in their order)
		auto lines = std::vector<std::string>(static_cast<std::size_t>(last - first + 1));
		auto next = std::atomic<std::int64_t>{ first };
		auto threads = std::vector<std::thread>{};
		const auto jobs = std::min<std::int64_t>(last - first + 1, std::max(1U, std::thread::hardware_concurrency()));
		for (auto t = 0; t < jobs; t++) {
			threads.emplace_back([&] {
				for (auto seed = next++; seed <= last; seed = next++) {
					lines[static_cast<std::size_t>(seed - first)] = one(seed);
				}
			});
		}
		for (auto& thread : threads) {
			thread.join();
		}
		auto failures = 0;
		for (const auto& line : lines) {
			std::printf("%s\n", line.c_str());
			failures += line.find("WRONG") != std::string::npos ? 1 : 0;
		}
		std::printf("%d wrong\n", failures);
		return failures == 0 ? 0 : 1;
	}
	if (mode == "world" && argc >= 4) {
		// A world as written (a folder : its plan, borders.txt, with its outer rings ; its lands numbered as lands.txt says, the frozen lab's) :
		// its crossings, its picture
		const auto folder = std::string{ argv[2] };
		auto keys = std::vector<std::string>{};
		auto order = std::ifstream{ folder + "/lands.txt" };
		for (auto key = std::string{}; order >> key;) {
			keys.push_back(key);
		}
		worldgen::UseWorldLands(keys, folder);
		const auto seed = worldgen::InfiniteSeed(folder + "/");
		auto in = std::ifstream{ folder + "/" + File };
		const auto plan = Load(in);
		if (!seed || !plan) {
			std::fprintf(stderr, "no world in %s\n", folder.c_str());
			return 2;
		}
		auto world = worldgen::Infinite{ *seed };
		world.setStart(plan->village);
		const auto b = Borders{ *plan, *seed };
		Reach = b.reach() + 40;
		Side = 2 * Reach / Step + 1;
		for (const auto& ring : b.plan().rings) {
			std::printf("ring from %d, %d wide, at %.2f, %.2f a land :", ring.inner, ring.width, ring.rotation, ring.span);
			for (const auto land : ring.lands) {
				std::printf(" %s", Name(land).c_str());
			}
			std::printf("\n");
		}
		for (const auto& c : b.plan().crossings) {
			std::printf("crossing %s - %s at (%d, %d) tints %d line %d\n", Name(c.a).c_str(), Name(c.b).c_str(), c.at.first, c.at.second, c.tints, c.line);
		}
		const auto g = Make(b, &world, true);
		Draw(world, b, g, argv[3], -1);
		return 0;
	}
	if ((mode == "draw" || mode == "leak") && argc >= 4) {
		auto world = worldgen::Infinite{ std::atoll(argv[2]) };
		const auto plan = Fit(world);
		const auto b = plan ? Borders{ world, plan->village } : Borders{ world };
		std::printf("start (%d, %d) moved %d valley %d outer %d rotation %.2f%s%s\n", b.plan().start.first, b.plan().start.second, plan ? plan->moved : -1, b.plan().valley, b.plan().outer,
			b.plan().rotation, b.plan().refused.empty() ? "" : " refused : ", b.plan().refused.c_str());
		for (const auto& c : b.plan().crossings) {
			std::printf("crossing %s - %s at (%d, %d) tints %d%s\n", Name(c.a).c_str(), Name(c.b).c_str(), c.at.first, c.at.second, c.tints, c.road ? " road" : "");
		}
		for (const auto& f : b.plan().fords) {
			std::printf("ford %s - %s at (%d, %d)%s\n", Name(f.a).c_str(), Name(f.b).c_str(), f.at.first, f.at.second, f.road ? " road" : "");
		}
		const auto g = Make(b, &world, true);
		Draw(world, b, g, argv[3], mode == "leak" ? 0 : (argc > 4 ? std::atoi(argv[4]) : -1));
		return 0;
	}
	std::fprintf(stderr, "sad_border_lab draw <seed> <out.png> [tints] | check <first> <last> [jobs] | leak <seed> <out.png> | test <first> <last>\n");
	return 2;
}
