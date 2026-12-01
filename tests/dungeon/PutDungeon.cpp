// tools/dungeon-put : writes a dungeon (its floors, its landmark) in the world of a run, without generating a region.
// sad_dungeon_put <faction> <seed> <level> <id> <map> <x> <y> <corr.png> <folder> : its way out, the block <x> <y> of <map>
#include <cstdio>
#include <cstdlib>
#include "Game/Gameplay/World/Dungeon/DungeonFiles.h"

int main(int argc, char** argv) {
	if (argc != 10) {
		return 2;
	}
	auto site = dungeon::Site{};
	site.place.theme = dungeon::LoadCatalog(SAD_DUNGEONS).of(std::atoi(argv[1]));
	site.place.level = std::atoi(argv[3]);
	site.place.id = argv[4];
	site.place.map = argv[5];
	site.place.x = std::atoi(argv[6]);
	site.place.y = std::atoi(argv[7]);
	site.layout = dungeon::Generate(site.place.theme, std::strtoull(argv[2], nullptr, 10));
	// (Where it would stand : the block of the world)
	auto cx = 0, cy = 0;
	std::sscanf(argv[5], "w_%d_%d", &cx, &cy);
	site.x = cx * 40 + site.place.x;
	site.y = cy * 40 + site.place.y - 1;
	dungeon::Write(site, worldgen::ReadPng(argv[8]), argv[9]);
	const auto [x, y] = dungeon::Start(site.layout);
	std::printf("%s_0 %d %d %d\n", site.place.id.c_str(), x, y, site.layout.floors);
	return 0;
}
