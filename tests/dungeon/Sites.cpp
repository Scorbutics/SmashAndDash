// tools/dungeon-sites : what stands around the entrances of the dungeons of a world, before the place is cleared and after
// sad_dungeon_sites <seed> <regions around the start> <resources>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <fstream>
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
	infinite.setMoats([&plain](int rx, int ry) { return dungeon::MoatOf(plain, rx, ry); });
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
			const auto site = dungeon::SiteOf(dungeon::LoadCatalog(SAD_DUNGEONS), infinite, *world, rx, ry, { center.first, center.second }, infinite.moatOf(rx, ry));
			if (!site || infinite.moatOf(rx, ry)) {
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
