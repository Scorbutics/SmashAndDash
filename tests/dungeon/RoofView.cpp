// tools/roof-view : what is seen from the roof of a tower, as pictures, without the game.
// sad_roof_view <seed> <x> <y> <painted.txt or -> <out.png> [player|all|none]
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include "Game/Gameplay/World/Chunks/Panorama.h"

int main(int argc, char** argv) {
	if (argc < 6) {
		return 2;
	}
	auto plan = worldgen::Infinite{ std::stoll(argv[1]) };
	auto painted = chunks::Painted{};
	const auto x = std::stoi(argv[2]), y = std::stoi(argv[3]);
	if (std::string{ argv[4] } != "-") {
		auto in = std::ifstream{ argv[4] };
		painted.load(in);
	} else {
		// (A walk : what a player would have painted)
		for (auto k = 0; k < 420; k++) {
			painted.paint(x - 150 + k * 2 / 3, y + 110 - k / 3 + (k / 40 % 2) * 14, 13.F);
		}
		painted.paint(x - 60, y - 40, 55.F);
		painted.update(5000);
	}
	const auto what = std::string{ argc > 6 ? argv[6] : "player" };
	using Clock = std::chrono::steady_clock;
	const auto ms = [](const Clock::time_point& from) { return std::chrono::duration<double, std::milli>(Clock::now() - from).count(); };
	const auto begin = Clock::now();
	auto view = chunks::Panorama{ plan, { x, y } };
	auto steps = 0;
	auto worst = 0.;
	for (auto more = true; more; steps++) {
		const auto one = Clock::now();
		more = !view.step();
		worst = std::max(worst, ms(one));
	}
	const auto drawn = ms(begin);
	const auto together = Clock::now();
	const auto image = what == "all" ? view.colours() : what == "none" ? view.sketch() : view.shown(painted);
	std::printf("%d x %d : %.0f ms in %d steps, the longest %.1f ms ; put together %.0f ms\n", image.width, image.height, drawn, steps, worst, ms(together));
	worldgen::WriteFile(argv[5], worldgen::EncodePng(image));
	return 0;
}
