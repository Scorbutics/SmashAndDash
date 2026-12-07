#include <doctest.h>
#include <algorithm>
#include <string>
#include <vector>
#include "Game/Gameplay/World/Chunks/Journey.h"

using chunks::MapGround;

namespace {
	bool same(const std::uint8_t* pixel, const std::uint8_t* colour, const int tolerance) {
		for (auto c = 0; c < 3; c++) {
			if (pixel[c] + tolerance < colour[c] || pixel[c] > colour[c] + tolerance) {
				return false;
			}
		}
		return true;
	}
}

TEST_CASE("[Journey] only what is painted, inked at its edge, the player in the middle") {
	auto world = chunks::Painted{};
	// A painted square east of the player ; the sea at its east half
	world.paintAll(10020, 9980, 40, 40);
	auto asked = 0;
	const auto ground = [&asked](const int x, int) { asked++; return x >= 10040 ? MapGround::Sea : MapGround::Meadow; };
	const auto view = chunks::JourneyView{ 10000, 10000, 60, 40, 2 };
	const auto image = chunks::Journey(world, view, ground);
	REQUIRE(image.width == 60);
	REQUIRE(image.height == 40);
	// The ground is asked for the painted pixels only : nothing unseen is drawn
	CHECK(asked == 20 * 20);
	// Pixel (x, y) is the block (9940 + 2x, 9960 + 2y)
	CHECK(same(image.at(5, 5), chunks::Parchment, 5));
	const auto* meadow = image.at(45, 20);
	CHECK(meadow[1] > meadow[2] + 40);
	const auto* sea = image.at(55, 20);
	CHECK(sea[2] > sea[0] + 50);
	// The ink just outside the painted square (block 10018 : pixel 39)
	CHECK(image.at(39, 20)[0] + 80 < chunks::Parchment[0]);
	CHECK(image.at(37, 20)[0] + 10 > chunks::Parchment[0]);
	// The shore : the land darker against the sea
	CHECK(image.at(49, 20)[1] < meadow[1] - 30);
	// The seal
	CHECK(same(image.at(30, 20), chunks::Seal, 0));
}

TEST_CASE("[Journey] the grain is the world's : the same block, the same pixel, wherever the player stands") {
	auto world = chunks::Painted{};
	world.paintAll(9900, 9900, 200, 200);
	const auto ground = [](int, int) { return MapGround::Woods; };
	const auto a = chunks::Journey(world, { 10000, 10000, 40, 40, 2 }, ground);
	const auto b = chunks::Journey(world, { 10010, 10000, 40, 40, 2 }, ground);
	// (Block 9970 : pixel 5 of a, pixel 0 of b)
	for (auto c = 0; c < 3; c++) {
		CHECK(a.at(5, 3)[c] == b.at(0, 3)[c]);
	}
}

TEST_CASE("[Journey] far away, a narrow way stays whole") {
	auto world = chunks::Painted{};
	// A way 2 blocks wide, along 200 blocks
	world.paintAll(10000, 10101, 200, 2);
	const auto image = chunks::Journey(world, { 10100, 10000, 40, 40, 8 }, [](int, int) { return MapGround::Meadow; });
	// (Block 10101 : row (10101 - 9840) / 8 = 32 ; the blocks 10000 .. 10199 : pixels 7 .. 31)
	for (auto px = 8; px < 31; px++) {
		CHECK(image.at(px, 32)[1] > image.at(px, 32)[2] + 40);
	}
}

TEST_CASE("[Journey] its marks : only the places found, the lands painted there") {
	auto world = chunks::Painted{};
	// Painted : a square around the player, a way east to a place found ; another place in the picture, never neared
	world.paintAll(9980, 9980, 40, 40);
	world.paintAll(10020, 10000, 50, 2);
	const auto view = chunks::JourneyView{ 10000, 10000, 80, 60, 2 };
	auto spots = std::vector<chunks::JourneySpot>{
		{ "place found", 10071, 10001, {} },
		{ "place unseen", 9930, 10040, {} },
		{ "out of the picture", 10200, 10000, {} },
		// (Seen from another block : the stone of a crossing, its middle on the paper)
		{ "etude 1 2", 9960, 9960, { { 9990, 9990 } } },
	};
	// The west half (x < 10000) a land, the east another
	const auto landAt = [](int x, int) { return x < 10000 ? 4 : 1; };
	const auto marks = chunks::JourneyMarks(world, view, spots, landAt);
	auto has = [&](const std::string& what) {
		return std::find_if(marks.begin(), marks.end(), [&](const chunks::JourneyMark& m) { return m.what == what; }) != marks.end();
	};
	CHECK(has("place found"));
	CHECK_FALSE(has("place unseen"));
	CHECK_FALSE(has("out of the picture"));
	CHECK(has("etude 1 2"));
	CHECK(has("land 4"));
	CHECK(has("land 1"));
	for (const auto& m : marks) {
		if (m.what == "place found") {
			// (Block 10071 : pixel (10071 - 9920) / 2 = 75, row (10001 - 9940) / 2 = 30)
			CHECK(m.px == 75);
			CHECK(m.py == 30);
		}
	}
}
