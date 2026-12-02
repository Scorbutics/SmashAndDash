// tools/case lake : the cave under the frozen lake (World/Dungeon/LakeCave) written in the world of a run, without generating a region.
// sad_lake_put <seed of the world> <level> <map> <x> <y> <rx> <ry> <corr.png> <folder> : its way out to the block <x> <y> of <map>, its season the one of
// the region (rx, ry) ; prints the block the trainer comes in on (the map of spring : w_lac_0_0 <x> <y>), then its way of fewest changes
// from spring : "stone <floor> <x> <y> <season>" (walked beside the stone, the season set), "stairs <floor> <x> <y>", "goal <x> <y>"
#include <cstdio>
#include <cstdlib>
#include "Game/Gameplay/World/Dungeon/DungeonFiles.h"
#include "Game/Gameplay/World/Dungeon/LakeCave.h"
#include "Game/Gameplay/World/Generation/Png.h"

int main(int argc, char** argv) {
	if (argc < 10) {
		return 2;
	}
	const auto plan = dungeon::LakePlan(static_cast<std::uint64_t>(std::atoll(argv[1])));
	const auto mouth = dungeon::Mouth{ argv[3], std::atoi(argv[4]), std::atoi(argv[5]) };
	const auto corr = worldgen::ReadPng(argv[8]);
	for (const auto& floor : dungeon::LakeFloors(plan, std::atoi(argv[2]), mouth, std::atoi(argv[6]), std::atoi(argv[7]))) {
		dungeon::WriteFloor(floor, "lac", false, false, corr, argv[9]);
	}
	std::printf("%s\n", dungeon::LakeEntry(plan, lake::Spring).c_str());
	for (const auto& step : lake::WayBlocks(plan, lake::Spring)) {
		std::printf("%s\n", step.c_str());
	}
	return 0;
}
