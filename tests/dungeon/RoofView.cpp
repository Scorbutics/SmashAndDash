// tools/roof-view : what is seen from the roof of a tower, as a picture, without the game.
// sad_roof_view <world folder/> <corr.png> <x> <y> <season> <out.png> : a walk is painted
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include "Game/Gameplay/World/Chunks/LandView.h"

int main(int argc, char** argv) {
	if (argc != 7) {
		return 2;
	}
	const auto x = std::stoi(argv[3]), y = std::stoi(argv[4]);
	auto painted = chunks::Painted{};
	for (auto k = 0; k < 100; k++) {
		painted.paint(x - 60 + k, y + 26 - k / 3 + (k / 20 % 2) * 5, 8.F);
	}
	painted.paint(x + 22, y - 12, 14.F);
	painted.update(5000);
	using Clock = std::chrono::steady_clock;
	const auto ms = [](const Clock::time_point& from) { return std::chrono::duration<double, std::milli>(Clock::now() - from).count(); };
	const auto begin = Clock::now();
	auto view = chunks::LandView{ argv[1], argv[2], { x, y }, static_cast<chunks::Season>(std::stoi(argv[5])) };
	auto steps = 0;
	auto worst = 0.;
	for (auto more = true; more; steps++) {
		const auto one = Clock::now();
		more = !view.step();
		worst = std::max(worst, ms(one));
	}
	const auto drawn = ms(begin);
	const auto together = Clock::now();
	const auto image = view.shown(painted);
	std::printf("%d x %d : %.0f ms, %d chunks (%d not written), the longest %.0f ms ; put together %.0f ms\n", image.width, image.height, drawn, steps, view.missing(), worst, ms(together));
	worldgen::WriteFile(argv[6], worldgen::EncodePng(image));
	return 0;
}
