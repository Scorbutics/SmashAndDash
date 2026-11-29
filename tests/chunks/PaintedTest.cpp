#include <doctest.h>
#include <sstream>
#include "Game/Gameplay/World/Chunks/Painted.h"

using chunks::Painted;

TEST_CASE("[Painted] the world gains its colours where the player goes") {
	auto world = Painted{};
	CHECK(world.empty());
	CHECK(world.at(10000.F, 9900.F) == 0.F);
	CHECK(world.paint(10000, 9900, 5.5F) > 10);
	CHECK(world.paint(10000, 9900, 5.5F) == 0);
	CHECK(world.painted(10000, 9900));
	CHECK(world.painted(10004, 9900));
	CHECK(!world.painted(10008, 9900));
	// Little by little
	CHECK(world.at(10001.F, 9901.F) == 0.F);
	world.update(Painted::FadeTime / 2);
	CHECK(world.at(10001.F, 9901.F) == doctest::Approx(0.5));
	world.update(Painted::FadeTime);
	CHECK(world.still());
	CHECK(world.at(10001.F, 9901.F) == doctest::Approx(1.));
	// Smooth at the edge
	auto edge = 0;
	for (auto x = 10000.F; x < 10012.F; x += 0.25F) {
		const auto a = world.at(x, 9901.F);
		CHECK(world.at(x + 0.25F, 9901.F) <= a + 0.001F);
		edge += a > 0.F && a < 1.F ? 1 : 0;
	}
	CHECK(edge >= 5);
}

TEST_CASE("[Painted] a region, its share, across the origin too") {
	auto world = Painted{};
	CHECK(world.percent(9920, 9600, 320, 320) == 0);
	world.paintAll(9920, 9600, 320, 160);
	CHECK(world.percent(9920, 9600, 320, 320) == 50);
	CHECK(world.still());
	CHECK(!world.painted(9919, 9600));
	CHECK(!world.painted(10240, 9600));
	CHECK(world.paint(0, 0, 4.F) > 0);
	CHECK(world.painted(-2, -2));
}

TEST_CASE("[Painted] saved and loaded") {
	auto world = Painted{};
	world.paint(10000, 9900, 9.F);
	world.paintAll(9920, 9600, 40, 40);
	CHECK(world.dirty());
	auto file = std::stringstream{};
	world.save(file);
	CHECK(!world.dirty());
	auto again = Painted{};
	again.load(file);
	for (auto y = 9596; y < 9920; y++) {
		for (auto x = 9916; x < 10016; x++) {
			REQUIRE(again.painted(x, y) == world.painted(x, y));
		}
	}
	// A file cut in the middle of a line
	auto cut = std::stringstream{ "5 5 *\n6 5 00ff" };
	again.load(cut);
	CHECK(again.painted(5 * 40, 5 * 40));
	CHECK(!again.painted(6 * 40, 5 * 40));
}
