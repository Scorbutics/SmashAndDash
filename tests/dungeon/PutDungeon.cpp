// tools/dungeon-put : writes a dungeon (its floors, its landmark) in the world of a run, without generating a region.
// sad_dungeon_put <faction or a kind of a pack> <seed> <level> <id> <map> <x> <y> <corr.png> <folder> : its way out, the block <x> <y> of <map> (an id w_<kind>_petit_<n> : a small
// dungeon of a land, World/Dungeon/Layout GenerateSmall). The packs of SAD_PACKS laid over the data as the game lays them (from the
// folder of the game : its working directory)
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "Game/Gameplay/World/Dungeon/DungeonFiles.h"
#include "Game/Packs/Packs.h"
#include "Game/Gameplay/World/Hooks/ScriptHooks.h"

int main(int argc, char** argv) {
	if (argc != 10) {
		return 2;
	}
	auto errors = std::vector<std::string>{};
	packs::Use(errors);
	for (const auto& error : errors) {
		std::fprintf(stderr, "%s\n", error.c_str());
	}
	// (The lands : the packs' data, Data/World/lands.miniska)
	worldgen::UseScriptHooks();
	auto site = dungeon::Site{};
	// (A kind of a pack by its name : Data/Dungeons/<name>.ini, like=)
	const auto catalog = dungeon::LoadCatalog(SAD_DUNGEONS);
	const auto wanted = std::string{ argv[1] };
	if (!wanted.empty() && std::isdigit(static_cast<unsigned char>(wanted[0]))) {
		site.place.theme = catalog.of(std::atoi(argv[1]));
	} else {
		auto found = false;
		for (const auto& theme : catalog.variants) {
			if (theme.variant == wanted) {
				site.place.theme = theme;
				found = true;
			}
		}
		if (!found) {
			std::fprintf(stderr, "no kind %s (Data/Dungeons/%s.ini, like=)\n", argv[1], argv[1]);
			return 2;
		}
	}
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
