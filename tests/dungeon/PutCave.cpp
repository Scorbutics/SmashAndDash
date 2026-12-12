// tools/case cave : a room of ghosts of the haunted cave (World/Dungeon/Cave) written in the world of a run, without generating a region.
// sad_cave_put <seed> <ghosts> <name> <map> <x> <y> <corr.png> <folder> : its bottom door back to the block <x> <y> of <map> ; prints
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
	const auto floor = dungeon::GhostFloor(seed, count, argv[3], std::string{ "Levels/teleport.miniska, " } + argv[4] + ", " + argv[5] + ", " + argv[6], "", 10, false);
	if (!dungeon::WriteFloor(floor, "hantee", false, false, worldgen::ReadPng(argv[7]), argv[8])) {
		return 1;
	}
	const auto room = ghosts::Make(seed, count);
	std::printf("%s %d %d\n", argv[3], room.door.x, room.door.y);
	return 0;
}
