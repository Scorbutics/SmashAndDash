#include "Croquis.h"
#include <array>
#include <algorithm>
#include <cstdlib>
#include <tuple>
#include "../Borders/Lands.h"
#include "../Generation/Noise.h"
#include "../Generation/Region.h"

namespace {
	std::string S(const int v) { return std::to_string(v); }
	using worldgen::Block;

	// The plans (tools/croquis/solve.py : their one way, their dead ends)
	const std::array<dungeon::CroquisPlan, dungeon::CroquisCount>& Plans() {
		static const auto plans = std::array<dungeon::CroquisPlan, dungeon::CroquisCount>{
			// The valley, "la passerelle" : A to the pot (its island, a dead end), then C and B to the canvas
			dungeon::CroquisPlan{ {
				"################",
				"################",
				"#....~~...~~...#",
				"#....~~...BB...#",
				"#....~~...~~...#",
				"#....~~...~~...#",
				"#....~~~C~~~~~~#",
				"#....~~~C~~~~~~#",
				"#....~~........#",
				"#....AA........#",
				"#....~~........#",
				"#....~~.D......#",
				"################" }, "ABC", { { 7, 10 }, { 9, 4 }, { 9, 8 } }, { { 2, 9, 2 } }, { 13, 3 }, 1, -1 },
			// The Pinceaux : the far pot first (the detour), then the double bridge C F to the canvas ; they teach the summer (the Marees)
			dungeon::CroquisPlan{ {
				"################",
				"#....~~...~~~~.#",
				"#....~~...CF...#",
				"#....~~...~~~~.#",
				"#....~~...~~~~.#",
				"#~A~~~~~B~~~~~~#",
				"#~A~~~~~B~~~~~~#",
				"#..............#",
				"#..............#",
				"#~~~~~~E~~~~~~~#",
				"#~~~~~~E~~~~~~~#",
				"#..............#",
				"#######D########" }, "EABCF", { { 8, 11 }, { 3, 7 }, { 9, 7 }, { 9, 3 }, { 9, 1 } }, { { 2, 2, 2 } }, { 14, 4 }, 3, 1 },
			// The Racines : the island X a decoy, the pot of the middle pays B and C ; they teach the winter (the Forges)
			dungeon::CroquisPlan{ {
				"################",
				"#.....~~~~.....#",
				"#.....CCCC.....#",
				"#.....~~~~.....#",
				"#.....~~~~.....#",
				"#~~~~~~~~~~~~B~#",
				"#~~~~~~~~~~~~B~#",
				"#.....~~~......#",
				"#.....XXX......#",
				"#.....~~~......#",
				"#~~~~~~~~~~A~~~#",
				"#..............#",
				"########D#######" }, "AXBC", { { 12, 11 }, { 9, 7 }, { 14, 7 }, { 11, 3 } }, { { 10, 9, 2 } }, { 2, 2 }, 1, 3 },
			// The Forges : the short way (K, G) too dear, the long way by the pot (Q, P) ; they teach the autumn (the Pinceaux)
			dungeon::CroquisPlan{ {
				"################",
				"#......~.......#",
				"#......G.......#",
				"#......~.......#",
				"#~~P~~~~~~~K~~~#",
				"#~~P~~~~~~~K~~~#",
				"#.....~~~......#",
				"#.....QQQ......#",
				"#.....~~~......#",
				"#~~~~~~~~~~E~~~#",
				"#..............#",
				"#..............#",
				"########D#######" }, "EQPKG", { { 12, 10 }, { 9, 6 }, { 4, 6 }, { 12, 6 }, { 8, 1 } }, { { 2, 7, 1 } }, { 2, 1 }, 2, 2 },
			// The Marees : the small pot, then the big one behind B, then F and H to the canvas ; they teach the spring (the Racines)
			dungeon::CroquisPlan{ {
				"################",
				"#.....~~...~...#",
				"#.....~~...H...#",
				"#.....~~...~...#",
				"#~~B~~~~~F~~~~~#",
				"#~~B~~~~~F~~~~~#",
				"#..............#",
				"#..............#",
				"#..............#",
				"#~~~~~~A~~~~~~~#",
				"#..............#",
				"#..............#",
				"#######D########" }, "ABFH", { { 8, 10 }, { 4, 6 }, { 10, 6 }, { 9, 1 } }, { { 2, 7, 1 }, { 2, 2, 2 } }, { 13, 2 }, 1, 0 },
		};
		return plans;
	}
}

std::string dungeon::CroquisMap(const int id) {
	return id == 0 ? std::string{ "w_croquis" } : "w_croquis_" + S(id);
}

dungeon::CroquisPlan dungeon::CroquisPlanOf(const int id) {
	if (id == 0) {
		return Plans()[0];
	}
	// (A land : the room of the base faction it borrows from, the tint of the next land around the valley)
	const auto land = id - 1;
	auto plan = Plans()[static_cast<std::size_t>(1 + borders::Like(land))];
	plan.teaches = CroquisTeaches(land);
	return plan;
}

int dungeon::CroquisTeaches(const int land) {
	const auto n = borders::RingCount();
	for (auto k = 0; k < n; k++) {
		if (static_cast<int>(borders::Around(k)) == land) {
			return borders::SeasonOf(borders::Around((k + 1) % n));
		}
	}
	// (An island : its own season, the one the ring may not give)
	return borders::SeasonOf(borders::LandOf(land));
}

dungeon::Floor dungeon::CroquisRoom(const int id, const std::string& outMap, const int outX, const int outY) {
	const auto& plan = CroquisPlanOf(id);
	auto floor = Floor{};
	floor.name = CroquisMap(id);
	floor.width = CroquisWidth;
	floor.height = CroquisHeight;
	floor.base.assign(static_cast<std::size_t>(CroquisWidth * CroquisHeight), Tile::Floor);
	floor.middle.assign(floor.base.size(), Tile::None);
	const auto event = [&floor](const int x, const int y, const int trigger, const std::string& text) {
		floor.events.push_back(S(x) + " " + S(y) + " " + S(trigger) + " " + text);
	};
	const auto script = std::string{ "Levels/croquis_room.miniska, " };
	const auto room = S(id) + ", ";
	for (auto y = 0; y < CroquisHeight; y++) {
		for (auto x = 0; x < CroquisWidth; x++) {
			const auto c = plan.rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
			const auto k = static_cast<std::size_t>(y * CroquisWidth + x);
			if (c == '#') {
				floor.middle[k] = Tile::WallTop;
			} else if (c == '~') {
				event(x, y, 0, script + "gap, " + S(x) + ", " + S(y));
			} else if (c == 'D') {
				floor.base[k] = Tile::Mat;
				event(x, y, 2, "Levels/teleport.miniska, " + outMap + ", " + S(outX) + ", " + S(outY));
			} else if (const auto bridge = plan.bridges.find(c); bridge != std::string::npos) {
				event(x, y, 0, script + "bridge, " + room + S(static_cast<int>(bridge)) + ", " + S(x) + ", " + S(y));
			}
		}
	}
	// What stands there (Levels/croquis_room.miniska) : the easels of the bridges (on the side the room is entered from), the pots, the
	// canvas to finish
	for (auto k = 0u; k < plan.easels.size(); k++) {
		const auto [x, y] = plan.easels[k];
		event(x, y, 0, script + "easel, " + room + S(static_cast<int>(k)) + ", " + S(x) + ", " + S(y));
	}
	for (auto n = 0u; n < plan.pots.size(); n++) {
		const auto [x, y, refill] = plan.pots[n];
		event(x, y, 0, script + "pot, " + room + S(static_cast<int>(n)) + ", " + S(x) + ", " + S(y) + ", " + S(refill));
	}
	event(plan.canvas.first, plan.canvas.second, 0, script + "canvas, " + room + S(plan.canvas.first) + ", " + S(plan.canvas.second));
	FinishWalls(floor);
	return floor;
}

std::optional<worldgen::Block> dungeon::CroquisSite(const worldgen::World& world, const std::int64_t seed, const int rx, const int ry, const std::pair<int, int> start, const std::function<bool(int, int)>& open) {
	using namespace worldgen;
	auto best = std::optional<std::tuple<double, int, int>>{};
	for (auto y = ry * Region + 8; y < (ry + 1) * Region - 8; y++) {
		for (auto x = rx * Region + 8; x < (rx + 1) * Region - 8; x++) {
			const auto d = std::max(std::abs(x - start.first), std::abs(y - start.second));
			// (A short walk from the village : seen from it, out of it)
			if (d < 45 || d > 90) {
				continue;
			}
			const auto key = std::make_tuple(H01(x, y, seed + 830), y, x);
			if (best && !(key < *best)) {
				continue;
			}
			auto ok = !open || open(x, y);
			for (auto j = -2; j <= 2 && ok; j++) {
				for (auto i = -2; i <= 2 && ok; i++) {
					ok = world.walk(x + i, y + j) && world.taken().count({ x + i, y + j }) == 0;
				}
			}
			if (ok) {
				best = key;
			}
		}
	}
	if (!best) {
		return std::nullopt;
	}
	return Block{ std::get<2>(*best), std::get<1>(*best) };
}

std::optional<worldgen::Block> dungeon::CroquisSiteNear(const worldgen::World& world, const std::int64_t seed, const int rx, const int ry, const std::pair<int, int> near,
	const std::function<bool(int, int)>& accept) {
	using namespace worldgen;
	auto best = std::optional<std::tuple<double, int, int>>{};
	for (auto y = ry * Region + 8; y < (ry + 1) * Region - 8; y++) {
		for (auto x = rx * Region + 8; x < (rx + 1) * Region - 8; x++) {
			const auto d = std::max(std::abs(x - near.first), std::abs(y - near.second));
			// (In sight of where the valley comes in : the nearest open ground past its landing, its dice between those as near ; it was a
			// random spot 20 to 70 blocks away, off the screen, behind the cliffs : nobody found it)
			if (d < 8 || d > 30) {
				continue;
			}
			const auto key = std::make_tuple(static_cast<double>(d) + H01(x, y, seed + 831), y, x);
			if (best && !(key < *best)) {
				continue;
			}
			auto ok = !accept || accept(x, y);
			for (auto j = -2; j <= 2 && ok; j++) {
				for (auto i = -2; i <= 2 && ok; i++) {
					ok = world.walk(x + i, y + j) && world.taken().count({ x + i, y + j }) == 0;
				}
			}
			if (ok) {
				best = key;
			}
		}
	}
	if (!best) {
		return std::nullopt;
	}
	return Block{ std::get<2>(*best), std::get<1>(*best) };
}

std::string dungeon::CroquisEntrance(const int id, const worldgen::Block& site, const int cx, const int cy) {
	using namespace worldgen;
	if (FloorDiv(site.first, Chunk) != cx || FloorDiv(site.second, Chunk) != cy) {
		return "";
	}
	return S(site.first - cx * Chunk) + " " + S(site.second - cy * Chunk) + " 0 " + CroquisEvent(id, site.first, site.second);
}

std::string dungeon::CroquisEvent(const int id, const int x, const int y) {
	using namespace worldgen;
	// (entrance, <x>, <y>, <id>, <strokes>, <bridges>, <pots>, <door x>, <door y>, <what it teaches>)
	const auto& plan = CroquisPlanOf(id);
	// (Where the trainer comes in : the floor beside its door, above it else on a side ; not on a thing that stands there)
	auto door = Block{ 0, 0 };
	for (auto y = 0; y < CroquisHeight; y++) {
		if (const auto x = plan.rows[static_cast<std::size_t>(y)].find('D'); x != std::string::npos) {
			door = { static_cast<int>(x), y };
		}
	}
	const auto taken = [&plan](const Block& b) {
		auto pots = false;
		for (const auto& [x, y, refill] : plan.pots) pots = pots || Block{ x, y } == b;
		return pots || b == plan.canvas || std::find(plan.easels.begin(), plan.easels.end(), b) != plan.easels.end();
	};
	for (const auto& [dx, dy] : { Block{ 0, -1 }, Block{ -1, 0 }, Block{ 1, 0 } }) {
		const auto b = Block{ door.first + dx, door.second + dy };
		if (plan.rows[static_cast<std::size_t>(b.second)][static_cast<std::size_t>(b.first)] == '.' && !taken(b)) {
			door = b;
			break;
		}
	}
	return "Levels/croquis.miniska, entrance, " + S(x) + ", " + S(y) + ", " + S(id) + ", "
		+ S(plan.strokes) + ", " + S(static_cast<int>(plan.bridges.size())) + ", " + S(static_cast<int>(plan.pots.size())) + ", " + S(door.first) + ", " + S(door.second) + ", " + S(plan.teaches);
}
