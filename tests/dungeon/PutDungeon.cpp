// tools/dungeon-put : writes a dungeon (its floors, its landmark) in the world of a run, without generating a region.
// sad_dungeon_put <faction> <seed> <level> <id> <map> <x> <y> <corr.png> <folder> : its way out, the block <x> <y> of <map> (an id w_<kind>_petit_<n> : a small
// dungeon of a land, World/Dungeon/Layout GenerateSmall). The packs of SAD_PACKS laid over the data as the game lays them (from the
// folder of the game : its working directory)
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "Game/Gameplay/World/Dungeon/DungeonFiles.h"
#include "Game/Packs/Packs.h"

int main(int argc, char** argv) {
	if (argc != 10) {
		return 2;
	}
	auto errors = std::vector<std::string>{};
	packs::Use(errors);
	for (const auto& error : errors) {
		std::fprintf(stderr, "%s\n", error.c_str());
	}
	auto site = dungeon::Site{};
	site.place.theme = dungeon::LoadCatalog(SAD_DUNGEONS).of(std::atoi(argv[1]));
	site.place.level = std::atoi(argv[3]);
	site.place.id = argv[4];
	site.place.map = argv[5];
	site.place.x = std::atoi(argv[6]);
	site.place.y = std::atoi(argv[7]);
	// (A small dungeon of a land, by its name : w_<kind>_petit_<n> ; as the first one of the Racines, its guardian the pruning hook)
	if (site.place.id.find("_petit_") != std::string::npos) {
		site.place.small = 2;
		site.layout = dungeon::GenerateSmall(site.place.theme, std::strtoull(argv[2], nullptr, 10));
	} else {
		site.layout = dungeon::Generate(site.place.theme, std::strtoull(argv[2], nullptr, 10));
	}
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
