// tools/dungeon-sites : what stands around the entrances of the dungeons of a world, before the place is cleared and after
// sad_dungeon_sites <seed> <regions around the start> <resources>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <fstream>
#include <memory>
#include "Game/Gameplay/World/Dungeon/DungeonFiles.h"
#include "Game/Gameplay/World/Dungeon/Ford.h"
#include "Game/Gameplay/World/Dungeon/Moat.h"
#include "Game/Gameplay/World/Generation/Region.h"

int main(int argc, char** argv) {
	using namespace worldgen;
	if (argc != 4) {
		return 2;
	}
	auto infinite = Infinite{ std::atoll(argv[1]) };
	auto plain = Infinite{ std::atoll(argv[1]) };
	// (Its borders, as the game fits them : where its dungeons are, World/Dungeon/Places)
	const auto fitted = borders::Fit(plain);
	auto edges = std::unique_ptr<borders::Borders>{};
	if (fitted) {
		infinite.setStart(fitted->village);
		plain.setStart(fitted->village);
		edges = std::make_unique<borders::Borders>(*fitted, plain.seed());
	}
	const auto places = dungeon::Places{ plain, edges.get() };
	infinite.setMoats([&plain, &places](int rx, int ry) { return dungeon::MoatOf(plain, places, rx, ry); });
	const auto root = std::string{ argv[3] } + "/Worldgen";
	auto shapesFile = std::ifstream{ root + "/shapes.txt" };
	const auto shapes = Shapes::Parse(shapesFile);
	const auto templates = LoadRoomTemplates(root + "/rooms");
	const auto [vi, vj] = infinite.start();
	const auto center = infinite.village(vi, vj)->v.center;
	const auto [hx, hy] = RegionOf(center.first, center.second);
	const auto around = std::atoi(argv[2]);
	for (auto ry = hy - around; ry <= hy + around; ry++) {
		for (auto rx = hx - around; rx <= hx + around; rx++) {
			auto plan = RegionBuilder{ infinite, rx, ry };
			auto world = plan.build(shapes, templates);
			const auto site = dungeon::SiteOf(dungeon::LoadCatalog(SAD_DUNGEONS), infinite, *world, places, rx, ry, { center.first, center.second }, infinite.moatOf(rx, ry),
				// (As the game : away from the paper, InfiniteFiles AwayFromPaper)
				[&edges](int x, int y) { return edges == nullptr || edges->paperAt(x + 0.5, y + 0.5) < -6.; });
			if (!site) {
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
