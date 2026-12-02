// tools/lake-lab : the cave under the frozen lake (World/Dungeon/Lake), without the game
//   draw <seed> [season]          its floors in that season (all four : none given), its way of fewest changes from each season it is come in with
//   seeds <first> <last>          each seed : the changes it asks for from spring, summer, autumn ; the time
//   test <first> <last>           exit 1 when a plan is not solved at least 3 changes from each season, or its blocks do not agree with its plan
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "Game/Gameplay/World/Dungeon/Lake.h"

namespace {
	const char* Names[] = { "spring", "summer", "autumn", "winter" };

	std::string Seasons(const lake::Way& way) {
		auto out = std::string{};
		for (const auto s : way.seasons) out += std::string{ out.empty() ? "" : " " } + Names[s];
		return out.empty() ? "(none)" : out;
	}
}

int main(int argc, char** argv) {
	const auto mode = std::string{ argc > 1 ? argv[1] : "" };
	if (mode == "draw" && argc >= 3) {
		const auto plan = lake::Make(static_cast<std::uint64_t>(std::atoll(argv[2])));
		for (auto s = 0; s < lake::Seasons; s++) {
			if (argc > 3 && std::atoi(argv[3]) != s) continue;
			for (auto f = 0; f < lake::Floors; f++) {
				std::printf("floor %d, %s\n%s\n", f, Names[s], lake::Text(plan, f, s).c_str());
			}
		}
		for (const auto start : { lake::Spring, lake::Summer, lake::Autumn }) {
			const auto way = lake::Solve(plan, start);
			std::printf("come in %s : %s ; blocks %d\n", Names[start], way ? Seasons(*way).c_str() : "never", lake::SolveBlocks(plan, start));
		}
		return 0;
	}
	if ((mode == "seeds" || mode == "test") && argc >= 4) {
		const auto first = std::atoll(argv[2]), last = std::atoll(argv[3]);
		auto bad = 0;
		const auto begin = std::chrono::steady_clock::now();
		for (auto seed = first; seed <= last; seed++) {
			const auto plan = lake::Make(static_cast<std::uint64_t>(seed));
			auto line = std::to_string(seed);
			for (const auto start : { lake::Spring, lake::Summer, lake::Autumn }) {
				const auto way = lake::Solve(plan, start);
				const auto blocks = lake::SolveBlocks(plan, start);
				const auto changes = way ? static_cast<int>(way->seasons.size()) : -1;
				line += " " + std::to_string(changes);
				if (changes < 3 || blocks != changes) {
					bad++;
					line += "(blocks " + std::to_string(blocks) + ")";
				}
			}
			if (mode == "seeds") std::printf("%s\n", line.c_str());
		}
		const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count();
		std::printf("%lld plans, %d wrong, %lld ms\n", last - first + 1, bad, static_cast<long long>(ms));
		return mode == "test" && bad > 0 ? 1 : 0;
	}
	std::fprintf(stderr, "lake-lab draw <seed> [season] | seeds <first> <last> | test <first> <last>\n");
	return 2;
}
