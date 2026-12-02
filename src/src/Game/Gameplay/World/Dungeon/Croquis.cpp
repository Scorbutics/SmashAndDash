#include "Croquis.h"
#include <cstdlib>
#include <tuple>
#include "../Generation/Noise.h"
#include "../Generation/Region.h"

namespace {
	std::string S(const int v) { return std::to_string(v); }

	// The room, by rows : "#" a wall, "." the floor, "~" a gap of bare paper (the floor under it), a letter a bridge sketched over a gap (A
	// its first : 0), "D" the door. The way : A to the pot (its island, a dead end), then C and B to the canvas
	const char* const Plan[dungeon::CroquisHeight] = {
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
		"################",
	};
}

dungeon::Floor dungeon::CroquisRoom(const std::string& outMap, const int outX, const int outY) {
	auto floor = Floor{};
	floor.name = CroquisId;
	floor.width = CroquisWidth;
	floor.height = CroquisHeight;
	floor.base.assign(static_cast<std::size_t>(CroquisWidth * CroquisHeight), Tile::Floor);
	floor.middle.assign(floor.base.size(), Tile::None);
	const auto event = [&floor](const int x, const int y, const int trigger, const std::string& text) {
		floor.events.push_back(S(x) + " " + S(y) + " " + S(trigger) + " " + text);
	};
	const auto script = std::string{ "Levels/croquis_room.miniska, " };
	for (auto y = 0; y < CroquisHeight; y++) {
		for (auto x = 0; x < CroquisWidth; x++) {
			const auto c = Plan[y][x];
			const auto k = static_cast<std::size_t>(y * CroquisWidth + x);
			if (c == '#') {
				floor.middle[k] = Tile::WallTop;
			} else if (c == '~') {
				event(x, y, 0, script + "gap, " + S(x) + ", " + S(y));
			} else if (c >= 'A' && c <= 'Z' && c != 'D') {
				event(x, y, 0, script + "bridge, " + S(c - 'A') + ", " + S(x) + ", " + S(y));
			} else if (c == 'D') {
				floor.base[k] = Tile::Mat;
				event(x, y, 2, "Levels/teleport.miniska, " + outMap + ", " + S(outX) + ", " + S(outY));
			}
		}
	}
	// What stands there (Levels/croquis_room.miniska) : the easels of the bridges (on the side the room is entered from), the pot of paint
	// (on the island the bridge A leads to), the canvas to finish (beyond the bridges B and C)
	event(7, 10, 0, script + "easel, 0, 7, 10");
	event(9, 8, 0, script + "easel, 2, 9, 8");
	event(9, 4, 0, script + "easel, 1, 9, 4");
	event(2, 9, 0, script + "pot, 2, 9");
	event(13, 3, 0, script + "canvas, 13, 3");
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

std::string dungeon::CroquisEntrance(const worldgen::Block& site, const int cx, const int cy) {
	using namespace worldgen;
	if (FloorDiv(site.first, Chunk) != cx || FloorDiv(site.second, Chunk) != cy) {
		return "";
	}
	return S(site.first - cx * Chunk) + " " + S(site.second - cy * Chunk) + " 0 Levels/croquis.miniska, entrance, " + S(site.first) + ", " + S(site.second);
}
