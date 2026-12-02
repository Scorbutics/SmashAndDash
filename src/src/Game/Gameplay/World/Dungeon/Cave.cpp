#include "Cave.h"

namespace {
	std::string S(const int v) { return std::to_string(v); }
}

dungeon::Floor dungeon::GhostFloor(const std::uint32_t seed, const int count, const std::string& name, const std::string& outMap, const int outX, const int outY, const bool outlines) {
	const auto room = ghosts::Make(seed, count);
	auto floor = Floor{};
	floor.name = name;
	floor.width = room.width;
	floor.height = room.height;
	floor.base.assign(static_cast<std::size_t>(room.width * room.height), Tile::Floor);
	floor.middle.assign(floor.base.size(), Tile::None);
	for (auto y = 0; y < room.height; y++) {
		for (auto x = 0; x < room.width; x++) {
			if (room.wallAt(x, y)) {
				floor.middle[static_cast<std::size_t>(y * room.width + x)] = Tile::WallTop;
			}
		}
	}
	const auto event = [&floor](const int x, const int y, const int trigger, const std::string& text) {
		floor.events.push_back(S(x) + " " + S(y) + " " + S(trigger) + " " + text);
	};
	// Its door : the edge below the block the trainer comes in on
	const auto door = ghosts::Block{ room.door.x, room.height - 1 };
	floor.middle[static_cast<std::size_t>(door.y * room.width + door.x)] = Tile::None;
	floor.base[static_cast<std::size_t>(door.y * room.width + door.x)] = Tile::Mat;
	event(door.x, door.y, 2, "Levels/teleport.miniska, " + outMap + ", " + S(outX) + ", " + S(outY));
	event(room.door.x, room.door.y, 0, "Levels/cave_room.miniska, room, " + S(static_cast<int>(seed)) + ", " + S(count) + ", 0, 0, " + (outlines ? "1" : "0"));
	FinishWalls(floor);
	return floor;
}
