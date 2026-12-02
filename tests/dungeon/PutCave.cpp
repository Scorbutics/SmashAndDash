// tools/case cave : a room of ghosts of the haunted cave (World/Dungeon/Cave) written in the world of a run, without generating a region.
// sad_cave_put <seed> <ghosts> <name> <map> <x> <y> <corr.png> <folder> [outlines 1|0] : its door back to the block <x> <y> of <map> ; prints
// its name and the block the trainer comes in on
#include <cstdio>
#include <cstdlib>
#include "Game/Gameplay/World/Dungeon/Cave.h"
#include "Game/Gameplay/World/Dungeon/DungeonFiles.h"
#include "Game/Gameplay/World/Generation/Png.h"

int main(int argc, char** argv) {
	if (argc < 9) {
		return 2;
	}
	const auto seed = static_cast<std::uint32_t>(std::atoll(argv[1]));
	const auto count = std::atoi(argv[2]);
	const auto floor = dungeon::GhostFloor(seed, count, argv[3], argv[4], std::atoi(argv[5]), std::atoi(argv[6]), argc < 10 || std::atoi(argv[9]) != 0);
	if (!dungeon::WriteFloor(floor, "grotte", false, false, worldgen::ReadPng(argv[7]), argv[8])) {
		return 1;
	}
	const auto room = ghosts::Make(seed, count);
	std::printf("%s %d %d\n", argv[3], room.door.x, room.door.y);
	return 0;
}
