#include <doctest.h>
#include <set>
#include "Game/Gameplay/World/Chunks/Season.h"

using namespace chunks;

namespace {
	std::array<Season, 9> All(Season s) { auto a = std::array<Season, 9>{}; a.fill(s); return a; }
	Images Make() {
		auto images = Images{};
		images.image[Chipset] = worldgen::RgbImage{ 12 * 48, 8 * 48, 190, 151, 255 };
		images.image[Collisions] = worldgen::RgbImage{ 12, 8, 0, 0, 0 };
		images.image[Mask] = worldgen::RgbImage{ 48, 32, 255, 255, 255 };
		const auto put = [&](int column, int row, int r, int g, int b) { auto* p = images.image[Chipset].at(column * 48 + 5, row * 48 + 5); p[0] = static_cast<std::uint8_t>(r); p[1] = static_cast<std::uint8_t>(g); p[2] = static_cast<std::uint8_t>(b); };
		put(8, 2, 134, 194, 44);   // grass
		put(0, 0, 79, 159, 208);   // water
		put(8, 3, 90, 134, 200);   // a blue roof
		put(9, 3, 224, 176, 102);  // a path
		return images;
	}
	std::array<int, 3> At(Images& images, int column, int row) { const auto* p = images.image[Chipset].at(column * 48 + 5, row * 48 + 5); return { p[0], p[1], p[2] }; }
}

TEST_CASE("[Season] a region has its own, the first one is the spring") {
	auto seen = std::set<Season>{};
	for (auto x = 20; x < 40; x++) {
		for (auto y = 20; y < 40; y++) {
			seen.insert(NaturalSeason(x, y, 7, 31, 30));
			CHECK(NaturalSeason(x, y, 7, 31, 30) == NaturalSeason(x, y, 7, 31, 30));
		}
	}
	CHECK(seen.size() == 4);
	CHECK(NaturalSeason(31, 30, 7, 31, 30) == Season::Spring);
}

TEST_CASE("[Season] the mix of a chunk") {
	auto around = All(Season::Summer);
	around[5] = Season::Winter; // the region on the right
	for (auto lx = 0; lx < 8; lx++) {
		for (auto ly = 0; ly < 8; ly++) {
			const auto mix = MixOf(around, lx, ly);
			CHECK(mix[0] + mix[1] + mix[2] + mix[3] == doctest::Approx(1.));
			CHECK(!Frozen(mix));
		}
	}
	CHECK(MixOf(around, 3, 3)[3] == 0.F);
	CHECK(MixOf(around, 7, 3)[3] == doctest::Approx(0.3));
	// Seen from the other side of the border
	auto other = All(Season::Winter);
	other[3] = Season::Summer;
	CHECK(MixOf(other, 0, 3)[3] == doctest::Approx(0.7));
	CHECK(Frozen(MixOf(other, 0, 3)));
}

TEST_CASE("[Season] the colours, the ice") {
	auto summer = Make();
	Apply(summer, MixOf(All(Season::Summer), 3, 3));
	CHECK(summer.image[Chipset].rgb == Make().image[Chipset].rgb);

	auto autumn = Make();
	Apply(autumn, MixOf(All(Season::Autumn), 3, 3));
	CHECK(At(autumn, 8, 2)[0] > At(autumn, 8, 2)[1]);       // the grass is golden
	CHECK(At(autumn, 0, 0) == At(summer, 0, 0));             // the water, the roof, the path stay
	CHECK(At(autumn, 8, 3) == At(summer, 8, 3));
	CHECK(At(autumn, 9, 3) == At(summer, 9, 3));
	CHECK(autumn.image[Collisions].at(0, 0)[0] == 0);

	auto winter = Make();
	Apply(winter, MixOf(All(Season::Winter), 3, 3));
	CHECK(At(winter, 8, 2)[2] > 215);                        // snow
	CHECK(At(winter, 0, 0)[0] > 170);                        // ice
	CHECK(At(winter, 8, 3)[0] < 150);                        // the blue roof is not ice
	CHECK(winter.image[Collisions].at(0, 0)[0] == 255);      // walked on
	CHECK(winter.image[Collisions].at(8, 2)[0] == 0);        // a wall stays a wall
	CHECK(winter.image[Mask].at(0, 0)[0] == 0);
	CHECK(winter.image[Mask].at(8 * 4, 2 * 4)[0] == 255);
	// The colour key stays the colour key
	const auto* key = winter.image[Chipset].at(0, 0);
	CHECK((key[0] == 190 && key[1] == 151 && key[2] == 255));
}

TEST_CASE("[Season] the summer dries the shallow water") {
	auto corr = worldgen::RgbImage{ 30, 64 };
	for (auto y = 0; y < 64; y++) {
		for (auto x = 0; x < 30; x++) {
			corr.at(x, y)[0] = static_cast<std::uint8_t>(x);
			corr.at(x, y)[1] = static_cast<std::uint8_t>(y);
			corr.at(x, y)[2] = 9;
		}
	}
	auto images = Images{};
	images.image[Chipset] = worldgen::RgbImage{ 30 * 48, 8 * 48, 5, 5, 5 };
	images.image[Collisions] = worldgen::RgbImage{ 30, 8, 0, 0, 0 };
	images.image[Mask] = worldgen::RgbImage{ 120, 32, 255, 255, 255 };
	images.image[Properties] = worldgen::RgbImage{ 30, 8, 1, 1, 1 };
	images.image[Ground] = worldgen::RgbImage{ 4, 1, 1, 4, 9 };  // water
	images.image[Ground].at(0, 0)[0] = 8;                        // land
	auto wet = images;
	const auto depth = [](int x, int) { return x >= 2 ? Depth::Deep : Depth::Shallow; };
	CHECK(Dry(images, corr, depth) == 1);
	CHECK(images.image[Ground].at(0, 0)[0] == 8);                // the land stays
	CHECK(images.image[Ground].at(1, 0)[1] == 8);                // the bed, in the row added
	CHECK(images.image[Ground].at(1, 0)[0] == 2);                // the deep water east of it
	CHECK(images.image[Ground].at(2, 0)[1] == 4);                // the deep water stays
	CHECK(images.image[Chipset].height == 9 * 48);
	CHECK(images.image[Collisions].at(2, 8)[0] == 255);
	CHECK(images.image[Mask].at(8, 32)[0] == 0);
	CHECK(images.image[Properties].at(2, 8)[0] == BedProperty);
	CHECK(images.image[Properties].at(16, 8)[0] == BedProperty + BurrowProperty);
	CHECK(Dry(wet, corr, [](int, int) { return Depth::Deep; }) == 0);
	CHECK(wet.image[Chipset].height == 8 * 48);
	CHECK(Dried(MixOf(All(Season::Summer), 0, 0)));
	CHECK(!Dried(MixOf(All(Season::Spring), 0, 0)));
}
