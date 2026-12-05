#pragma once
#include <cstdio>
#include <optional>
#include <string>
#include <utility>

// The names of the maps of a world (standard C++ : the game, the generator, the labs). The chunks outdoors, "w_<cx>_<cy>"
// (read back by chunks::Parse, Chunks/ChunkGrid.h) ; the rooms, named by their door in blocks of the world,
// "w_room_<x>_<y>" ; the dungeons, by their kind and their region, "w_<kind>_<rx>_<ry>" (their floors : "_<floor>" after)
namespace mapnames {
	inline std::string Chunk(int cx, int cy) { return "w_" + std::to_string(cx) + "_" + std::to_string(cy); }

	inline std::string Room(int x, int y) { return "w_room_" + std::to_string(x) + "_" + std::to_string(y); }
	// A room of any world (a world before the infinite one numbers them : "w_room_<i>")
	inline bool IsRoom(const std::string& map) { return map.rfind("w_room_", 0) == 0; }
	// The door of a room named by it ; none : another map
	inline std::optional<std::pair<int, int>> RoomDoor(const std::string& map) {
		auto x = 0, y = 0, end = 0;
		if (std::sscanf(map.c_str(), "w_room_%d_%d%n", &x, &y, &end) == 2 && end == static_cast<int>(map.size())) {
			return std::make_pair(x, y);
		}
		return std::nullopt;
	}

	inline std::string Dungeon(const std::string& kind, int rx, int ry) { return "w_" + kind + "_" + std::to_string(rx) + "_" + std::to_string(ry); }
	// A map of a dungeon of this kind
	inline bool IsDungeon(const std::string& map, const std::string& kind) { return map.rfind("w_" + kind + "_", 0) == 0; }
}
