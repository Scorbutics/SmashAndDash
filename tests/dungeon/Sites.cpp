// tools/dungeon-sites : what stands around the entrances of the dungeons of a world, before the place is cleared and after ; the world as the
// game makes it (its borders fitted, the variants of the biomes in their lands, the way on foot to a cave, the moats, the peaks, the lake),
// the packs of SAD_PACKS laid over the data as the game lays them (from the folder of the game)
// sad_dungeon_sites <seed> <regions around the start> <resources> [rx ry : that region only]
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include "Base/IO/Assets.h"
#include "Game/Gameplay/World/Dungeon/DungeonFiles.h"
#include "Game/Gameplay/World/Hooks/ScriptHooks.h"
#include "Game/Gameplay/World/Dungeon/Ford.h"
#include "Game/Gameplay/World/Dungeon/Moat.h"
#include "Game/Gameplay/World/Generation/Biomes.h"
#include "Game/Gameplay/World/Generation/Region.h"
#include "Game/Packs/Packs.h"

int main(int argc, char** argv) {
	using namespace worldgen;
	if (argc != 4 && argc != 6) {
		return 2;
	}
	auto errors = std::vector<std::string>{};
	packs::Use(errors);
	for (const auto& error : errors) {
		std::fprintf(stderr, "%s\n", error.c_str());
	}
	// (The lands, the Etudes : the packs' data, Data/World)
	UseScriptHooks();
	UseBiomes("./Data/World/biomes.ini");
	const auto seed = std::atoll(argv[1]);
	auto infinite = Infinite{ seed };
	auto plain = Infinite{ seed };
	// (Its borders, as the game fits them (kept in build/tmp/dungeon-sites for these packs) : where its dungeons are, World/Dungeon/Places)
	auto packs = std::string{ std::getenv("SAD_PACKS") != nullptr ? std::getenv("SAD_PACKS") : "" };
	std::replace_if(packs.begin(), packs.end(), [](char c) { return !std::isalnum(static_cast<unsigned char>(c)); }, '_');
	const auto folder = "build/tmp/dungeon-sites/" + std::to_string(seed) + "_" + packs;
	std::filesystem::create_directories(folder);
	const auto fitted = borders::LoadOrFit(folder, plain);
	auto edges = std::unique_ptr<borders::Borders>{};
	if (fitted) {
		infinite.setStart(fitted->village);
		plain.setStart(fitted->village);
		edges = std::make_unique<borders::Borders>(*fitted, plain.seed());
		if (BiomeKinds().hasVariants()) {
			infinite.setLands([&edges](int x, int y) {
				const auto land = edges->landAt(x, y);
				return land == borders::PaperLand() ? -1 : static_cast<int>(land);
			});
		}
	}
	const auto places = dungeon::Places{ plain, edges.get() };
	const auto ford = dungeon::FindFord(plain, places).value_or(dungeon::Ford{});
	infinite.setFord(ford.sand);
	infinite.setMoats([&plain, &places](int rx, int ry) { return dungeon::MoatOf(plain, places, rx, ry); });
	infinite.setPeaks([&plain, &places](int rx, int ry) { return places.peakOf(plain, rx, ry); });
	infinite.setLake(places.lake());
	const auto catalog = dungeon::LoadCatalog("./Data/Dungeons");
	const auto root = std::string{ argv[3] } + "/Worldgen";
	auto shapesFile = ska::Assets::stream(root + "/shapes.txt");
	const auto shapes = Shapes::Parse(shapesFile);
	const auto templates = LoadRoomTemplates(root + "/rooms");
	const auto [vi, vj] = infinite.start();
	const auto center = infinite.village(vi, vj)->v.center;
	const auto [hx, hy] = RegionOf(center.first, center.second);
	const auto around = std::atoi(argv[2]);
	std::printf("the start : block %d %d, region %d %d\n", center.first, center.second, hx, hy);
	const auto only = argc == 6;
	for (auto ry = only ? std::atoi(argv[5]) : hy - around; ry <= (only ? std::atoi(argv[5]) : hy + around); ry++) {
		for (auto rx = only ? std::atoi(argv[4]) : hx - around; rx <= (only ? std::atoi(argv[4]) : hx + around); rx++) {
			auto plan = RegionBuilder{ infinite, rx, ry };
			auto world = plan.build(shapes, templates);
			// (Near what : as the game, InfiniteFiles : the island of its moat, the white tower, the end of the way on foot to a cave)
			const auto moat = infinite.moatOf(rx, ry);
			const auto white = places.whiteRegion() == std::pair<int, int>{ rx, ry };
			const auto near = white ? places.white() : moat ? moat : ford.water > 0 && ford.region == std::pair<int, int>{ rx, ry } ? std::optional{ ford.end } : std::nullopt;
			const auto site = dungeon::SiteOf(catalog, infinite, *world, places, rx, ry, { center.first, center.second }, near,
				// (As the game : away from the paper, InfiniteFiles AwayFromPaper)
				[&edges](int x, int y) { return edges == nullptr || edges->paperAt(x + 0.5, y + 0.5) < -6.; });
			if (!site) {
				const auto kind = places.at(infinite, rx, ry, { hx, hy });
				if (kind) {
					std::printf("region %d %d : no site for its dungeon (kind %d%s)\n", rx, ry, *kind, near ? ", near a block given" : "");
				}
				continue;
			}
			// (Its levels : its entrance, its champion and its boss as they are fought, their grade added : Floors RoomLevel, ChampionLevel, BossLevel)
			auto champion = 0;
			for (auto i = 0; i < static_cast<int>(site->layout.rooms.size()); i++) {
				champion = site->layout.rooms[static_cast<std::size_t>(i)].kind == dungeon::RoomKind::Champion ? dungeon::ChampionLevel(site->layout, site->place, i) + 8 : champion;
			}
			std::printf("%s : level %d, %d floors, its champion fought at %d, its boss at %d\n", site->place.id.c_str(), site->place.level, site->layout.floors, champion, dungeon::BossLevel(site->layout, site->place) + 10);
			if (infinite.moatOf(rx, ry)) {
				std::printf("%s at %d %d : on the island of its moat\n", site->place.id.c_str(), site->x, site->y);
				continue;
			}
			const auto blocks = dungeon::Surroundings(*site);
			const auto count = [&blocks](const World& w) {
				auto n = 0;
				for (const auto& [x, y] : blocks) {
					n += w.walk(x, y) ? 0 : 1;
				}
				return n;
			};
			const auto before = count(*world);
			plan.setClear(blocks);
			const auto from = std::chrono::steady_clock::now();
			world = plan.build(shapes, templates);
			const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - from).count();
			std::printf("%s at %d %d : %d of %zu blocked, cleared %d, %lld ms\n", site->place.id.c_str(), site->x, site->y, before, blocks.size(), count(*world), static_cast<long long>(ms));
			std::fflush(stdout);
		}
	}
	return 0;
}
