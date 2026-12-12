#include "Cave.h"
#include <array>

namespace {
	std::string S(const int v) { return std::to_string(v); }
}

// (tools/ghost-lab seeds 1 60 2 18 34 : solved from both doors, 18 to 34 actions)
const std::vector<std::uint32_t> dungeon::CaveRoomSeeds = { 5, 7, 10, 11, 13, 14, 15, 16, 17, 18, 19, 21, 23, 24, 25, 28, 30, 31, 32, 33, 34, 36, 37, 38, 39, 41, 42,
	43, 44, 45, 47, 48, 50, 52, 55, 57, 58 };
// (tools/ghost-lab seeds 1 120 3 20 60 : 3 ghosts, solved from both doors within its bound, 20 actions at least : 8 of 120)
const std::vector<std::uint32_t> dungeon::CaveHeartSeeds = { 18, 39, 53, 54, 83, 100, 104, 119 };

dungeon::Floor dungeon::GhostFloor(const std::uint32_t seed, const int count, const std::string& name, const std::string& bottom, const std::string& top, const int level,
	const bool heart, const std::vector<std::string>& more) {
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
	// Its doors : the edges beside the blocks the trainer comes in on
	for (const auto& [door, text] : { std::pair{ ghosts::Block{ room.bottom.x, room.height - 1 }, bottom }, std::pair{ ghosts::Block{ room.top.x, 0 }, top } }) {
		if (text.empty()) {
			continue;
		}
		floor.middle[static_cast<std::size_t>(door.y * room.width + door.x)] = Tile::None;
		floor.base[static_cast<std::size_t>(door.y * room.width + door.x)] = Tile::Mat;
		event(door.x, door.y, 2, text);
	}
	event(room.bottom.x, room.bottom.y, 0, "Levels/cave_room.miniska, room, " + S(static_cast<int>(seed)) + ", " + S(count) + ", 0, 0, " + S(level) + ", " + (heart ? "1" : "0"));
	for (const auto& line : more) {
		floor.events.push_back(line);
	}
	FinishWalls(floor);
	return floor;
}

std::string dungeon::CaveRoom(const int k, const int n) {
	return "w_hantee_" + S(k) + "_" + S(n);
}

namespace {
	// Its rooms : their seeds, their ghosts
	std::array<std::uint32_t, dungeon::CaveRooms> Seeds(const int k, const std::uint64_t seed) {
		const auto pick = [&](const std::vector<std::uint32_t>& seeds, const int n) { return seeds[static_cast<std::size_t>((seed + static_cast<std::uint64_t>(k) * 7 + static_cast<std::uint64_t>(n) * 13) % seeds.size())]; };
		return { pick(dungeon::CaveRoomSeeds, 0), pick(dungeon::CaveHeartSeeds, 1), pick(dungeon::CaveRoomSeeds, 2) };
	}
	constexpr std::array<int, dungeon::CaveRooms> Counts = { dungeon::RoomGhosts, dungeon::HeartGhosts, dungeon::RoomGhosts };

	std::string At(const std::string& name, const std::uint32_t seed, const int n, const bool top) {
		const auto room = ghosts::Make(seed, Counts[static_cast<std::size_t>(n)]);
		const auto at = top ? room.top : room.bottom;
		return name + ", " + S(at.x) + ", " + S(at.y);
	}
	std::string Inside(const int k, const std::array<std::uint32_t, dungeon::CaveRooms>& seeds, const int n, const bool top) {
		return At(dungeon::CaveRoom(k, n), seeds[static_cast<std::size_t>(n)], n, top);
	}
	// (A house : its rooms drawn from its door)
	int HouseKey(const int x, const int y) {
		return static_cast<int>((static_cast<unsigned>(x) * 31u + static_cast<unsigned>(y) * 17u) % 65521u);
	}
}

std::string dungeon::HouseRoom(const int x, const int y, const int n) {
	return "w_hantee_" + S(x) + "_" + S(y) + "_" + S(n);
}

std::string dungeon::HouseEntry(const int x, const int y, const std::uint64_t seed) {
	return At(HouseRoom(x, y, 0), Seeds(HouseKey(x, y), seed)[0], 0, false);
}

std::vector<dungeon::Floor> dungeon::HauntedHouse(const int x, const int y, const std::uint64_t seed, const int level, const Mouth& front, const std::string& stroke,
	const int tint) {
	const auto seeds = Seeds(HouseKey(x, y), seed);
	const auto inside = [&](const int n, const bool top) { return At(HouseRoom(x, y, n), seeds[static_cast<std::size_t>(n)], n, top); };
	const auto home = [&](const int door) {
		return "Levels/cave_door.miniska, home, " + S(door) + ", " + front.map + ", " + S(front.x) + ", " + S(front.y) + ", " + stroke + ", " + S(tint);
	};
	const auto through = [&](const int door, const std::string& to) { return "Levels/cave_door.miniska, through, " + S(door) + ", " + to; };
	auto floors = std::vector<Floor>{};
	for (auto n = 0; n < CaveRooms; n++) {
		const auto bottom = n == 0 ? home(0) : through(0, inside(n - 1, true));
		const auto top = n == CaveRooms - 1 ? home(1) : through(1, inside(n + 1, false));
		floors.push_back(GhostFloor(seeds[static_cast<std::size_t>(n)], Counts[static_cast<std::size_t>(n)], HouseRoom(x, y, n), bottom, top, level, n == 1));
	}
	return floors;
}

std::string dungeon::CaveEntry(const int k, const std::uint64_t seed, const int side) {
	return side == 0 ? Inside(k, Seeds(k, seed), 0, false) : Inside(k, Seeds(k, seed), CaveRooms - 1, true);
}

std::vector<dungeon::Floor> dungeon::HauntedCave(const int k, const std::uint64_t seed, const int level, const Mouth& high, const Mouth& low, const int tints,
	const std::string& stroke) {
	const auto seeds = Seeds(k, seed);
	const auto counts = Counts;
	const auto inside = [&](const int n, const bool top) { return Inside(k, seeds, n, top); };
	// (Its doors : Levels/cave_door.miniska, the far one closed until the room is cleared ; 0 the bottom one, 1 the top one)
	const auto out = [&](const int door, const int side, const Mouth& m) {
		return "Levels/cave_door.miniska, out, " + S(door) + ", " + S(k) + ", " + S(side) + ", " + m.map + ", " + S(m.x) + ", " + S(m.y) + ", " + stroke;
	};
	const auto through = [&](const int door, const std::string& to) { return "Levels/cave_door.miniska, through, " + S(door) + ", " + to; };
	auto floors = std::vector<Floor>{};
	for (auto n = 0; n < CaveRooms; n++) {
		// (Below : towards the higher land of the crossing ; above : towards the lower one)
		const auto bottom = n == 0 ? out(0, 0, high) : through(0, inside(n - 1, true));
		const auto top = n == CaveRooms - 1 ? out(1, 1, low) : through(1, inside(n + 1, false));
		auto more = std::vector<std::string>{};
		if (n == 1) {
			// Its stone : on its bottom wall, 2 blocks left of its door (talked to from the block above it : always floor, nothing starts
			// there, ghosts::Make keeps its rocks, outlines and ghosts further from the doors ; not beside the door, walked onto to use it)
			const auto room = ghosts::Make(seeds[1], counts[1]);
			more.push_back(S(room.bottom.x - 2) + " " + S(room.height - 1) + " 0 Levels/crossing.miniska, place, " + S(k) + ", 2, " + S(room.bottom.x - 2) + ", " + S(room.height - 1) + ", " + S(tints));
		}
		floors.push_back(GhostFloor(seeds[static_cast<std::size_t>(n)], counts[static_cast<std::size_t>(n)], CaveRoom(k, n), bottom, top, level, n == 1, more));
	}
	return floors;
}
