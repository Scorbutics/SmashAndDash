// tools/ghost-lab : the rooms of the haunted cave (World/Dungeon/Ghosts), without the game
//   draw <seed> <ghosts> [top]           the room (come in by its top door : top), then its shortest way played, step by step
//   seeds <first> <last> <ghosts> [min max]   each seed : solved from both its doors or not, the longer way ; the ones between min and max
//   test <first> <last> <ghosts>         exit 1 when fewer than 3 in 4 of those rooms are solved, or a solution replayed does not clear it
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <string>
#include "Game/Gameplay/World/Dungeon/Ghosts.h"

namespace {
	const char* Name(const ghosts::Action& a) {
		static char text[32];
		const char* kinds[] = { "step", "turn", "wait" };
		std::snprintf(text, sizeof text, "%s %d %d", kinds[a.kind], a.d.x, a.d.y);
		return text;
	}

	// The way replayed from the door : it clears the room, never touched
	bool Replays(const ghosts::Room& room, const std::vector<ghosts::Action>& way) {
		auto state = ghosts::Start(room);
		for (const auto& a : way) {
			if (ghosts::Act(room, state, a) == ghosts::Event::Touched) {
				return false;
			}
		}
		return ghosts::Cleared(state);
	}
}

int main(int argc, char** argv) {
	const auto mode = std::string{ argc > 1 ? argv[1] : "" };
	if (mode == "draw" && argc >= 4) {
		const auto room = ghosts::Entered(ghosts::Make(static_cast<std::uint32_t>(std::atoll(argv[2])), std::atoi(argv[3])), argc > 4 && std::string{ argv[4] } == "top");
		std::printf("%s\n", ghosts::Draw(room).c_str());
		const auto way = ghosts::Solve(room);
		if (!way) {
			std::printf("no way\n");
			return 1;
		}
		auto state = ghosts::Start(room);
		for (const auto& a : *way) {
			const auto event = ghosts::Act(room, state, a);
			std::printf("%s%s\n", Name(a), event == ghosts::Event::Painted ? "  : painted" : event == ghosts::Event::Cleared ? "  : cleared" : "");
		}
		std::printf("\n%s%zu actions\n", ghosts::Draw(room, &state).c_str(), way->size());
		return 0;
	}
	if ((mode == "seeds" || mode == "test") && argc >= 5) {
		const auto first = std::atoi(argv[2]), last = std::atoi(argv[3]), count = std::atoi(argv[4]);
		const auto low = argc > 5 ? std::atoi(argv[5]) : 0, high = argc > 6 ? std::atoi(argv[6]) : 1 << 30;
		auto solved = 0, total = 0, kept = 0, broken = 0;
		const auto begin = std::chrono::steady_clock::now();
		for (auto seed = first; seed <= last; seed++) {
			const auto room = ghosts::Make(static_cast<std::uint32_t>(seed), count);
			// (Come in by either door : a room of the haunted cave is crossed both ways)
			const auto up = ghosts::Entered(room, true);
			const auto way = ghosts::Solve(room);
			const auto back = way ? ghosts::Solve(up) : std::nullopt;
			total++;
			if (way && back) {
				solved++;
				broken += Replays(room, *way) && Replays(up, *back) ? 0 : 1;
				const auto n = static_cast<int>(std::max(way->size(), back->size()));
				if (n >= low && n <= high) {
					kept++;
					if (mode == "seeds") std::printf("%d %d\n", seed, n);
				}
			} else if (mode == "seeds") {
				std::printf("%d none\n", seed);
			}
		}
		const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count();
		std::printf("%d of %d solved, %d kept, %d replays broken, %lld ms\n", solved, total, kept, broken, static_cast<long long>(ms));
		return mode == "test" && (broken > 0 || solved * 4 < total * 3) ? 1 : 0;
	}
	std::fprintf(stderr, "ghost-lab draw <seed> <ghosts> | seeds <first> <last> <ghosts> [min max] | test <first> <last> <ghosts>\n");
	return 2;
}
