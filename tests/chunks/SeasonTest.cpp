#include <doctest.h>
#include <cmath>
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

TEST_CASE("[Season] a border : from one to the other, wavy, the same seen from both sides") {
	auto left = All(Season::Summer), right = All(Season::Winter);
	left[2] = left[5] = left[8] = Season::Winter;
	right[0] = right[3] = right[6] = Season::Summer;
	for (auto y = 20; y < 300; y += 7) {
		auto before = 0.F;
		for (auto x = 280; x <= 360; x++) {
			const auto a = MixAt(left, static_cast<float>(x), static_cast<float>(y), 9600. + x, 9600. + y);
			const auto b = MixAt(right, static_cast<float>(x - 320), static_cast<float>(y), 9600. + x, 9600. + y);
			CHECK(a[0] + a[1] + a[2] + a[3] == doctest::Approx(1.));
			CHECK(a[3] == doctest::Approx(b[3]).epsilon(0.001));
			// (No step : a line would show)
			CHECK(std::abs(a[3] - before) < 0.16F);
			before = a[3];
		}
		CHECK(before > 0.99F);
	}
	CHECK(MixAt(left, 200.F, 160.F, 9800., 9760.)[3] == 0.F);
	// The corners two chunks share have the same colours
	const auto a = SeasonsOf(left, 7, 3, 9600 + 280, 9600 + 120), b = SeasonsOf(left, 7, 4, 9600 + 280, 9600 + 160);
	const auto winter = [](const ChunkSeasons& s, int x, int y) { return s.base == Season::Winter ? 255 - s.over.at(0).weights.at(static_cast<std::size_t>(y * 41 + x)) : s.over.at(0).weights.at(static_cast<std::size_t>(y * 41 + x)); };
	for (auto x = 0; x <= 40; x++) {
		CHECK(std::abs(winter(a, x, 40) - winter(b, x, 0)) <= 1);
	}
	CHECK(SeasonsOf(All(Season::Autumn), 7, 3, 9880, 9720).over.empty());
	CHECK(SeasonsOf(left, 3, 3, 9720, 9720).over.empty());
}

TEST_CASE("[Season] the colours") {
	auto summer = Make();
	Paint(summer.image[Chipset], Season::Summer);
	CHECK(summer.image[Chipset].rgb == Make().image[Chipset].rgb);

	auto autumn = Make();
	Paint(autumn.image[Chipset], Season::Autumn);
	CHECK(At(autumn, 8, 2)[0] > At(autumn, 8, 2)[1]);       // the grass is golden
	CHECK(At(autumn, 0, 0) == At(summer, 0, 0));             // the water, the roof, the path stay
	CHECK(At(autumn, 8, 3) == At(summer, 8, 3));
	CHECK(At(autumn, 9, 3) == At(summer, 9, 3));

	auto winter = Make();
	Paint(winter.image[Chipset], Season::Winter);
	CHECK(At(winter, 8, 2)[2] > 215);                        // snow
	CHECK(At(winter, 8, 3)[0] < 150);                        // the blue roof is not ice
	// The colour key stays the colour key
	const auto* key = winter.image[Chipset].at(0, 0);
	CHECK((key[0] == 190 && key[1] == 151 && key[2] == 255));
}

TEST_CASE("[Season] the ice, block by block") {
	auto corr = worldgen::RgbImage{ 30, 64 };
	for (auto y = 0; y < 64; y++) {
		for (auto x = 0; x < 30; x++) {
			corr.at(x, y)[0] = static_cast<std::uint8_t>(x);
			corr.at(x, y)[1] = static_cast<std::uint8_t>(y);
			corr.at(x, y)[2] = 9;
		}
	}
	auto images = Images{};
	images.image[Chipset] = worldgen::RgbImage{ 30 * 48, 8 * 48, 79, 159, 208 };
	images.image[Collisions] = worldgen::RgbImage{ 30, 8, 0, 0, 0 };
	images.image[Mask] = worldgen::RgbImage{ 120, 32, 255, 255, 255 };
	images.image[Properties] = worldgen::RgbImage{ 30, 8, 1, 1, 1 };
	images.image[Ground] = worldgen::RgbImage{ 4, 1, 1, 4, 9 };  // water
	images.image[Ground].at(0, 0)[0] = 8;                        // land
	CHECK(Freeze(images, corr, [](int x, int) { return x < 2; }) == 1);
	CHECK(images.image[Ground].at(0, 0)[0] == 8);
	CHECK(images.image[Ground].at(1, 0)[1] == 8);                // the ice, in the row added
	CHECK(images.image[Ground].at(1, 0)[0] == 2);                // the water east of it
	CHECK(images.image[Ground].at(2, 0)[1] == 4);
	CHECK(images.image[Collisions].at(2, 8)[0] == 255);          // walked on
	CHECK(images.image[Mask].at(8, 32)[0] == 0);
	CHECK(images.image[Chipset].at(24, 8 * 48 + 24)[0] > 170);   // ice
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
}

TEST_CASE("a chipset repainted ahead and changed since : as painted whole") {
	auto read = worldgen::RgbImage{ 6 * 48, 9 * 48 };
	for (auto i = std::size_t{ 0 }; i < read.rgb.size(); i++) {
		read.rgb[i] = static_cast<std::uint8_t>(i * 37 + i / 911);
	}
	for (const auto season : { Season::Spring, Season::Autumn, Season::Winter }) {
		auto ahead = read;
		Paint(ahead, season);
		// A cell changed (a water cell, one of the ground), a row of cells added, a row kept as drawn
		auto changed = read;
		changed.at(3, 5)[0] ^= 0x55;
		changed.at(4 * 48 + 7, 8 * 48 + 2)[2] ^= 0x3C;
		changed.height += 48;
		for (auto i = 0; i < 6 * 48 * 48 * 3; i++) {
			changed.rgb.push_back(static_cast<std::uint8_t>(i * 11));
		}
		auto whole = changed;
		Paint(whole, season, 2, 3);
		auto from = changed;
		PaintFrom(from, read, ahead, season, 2, 3);
		CHECK(from.rgb == whole.rgb);
		CHECK(whole.rgb != changed.rgb);
	}
}

TEST_CASE("[Season] the valley of the start has the four seasons : the spring at its village, the others around it") {
	for (auto seed = 1; seed <= 40; seed++) {
		CHECK(Main(ValleyMix(10160, 10315, seed, 10160.5, 10315.5)) == Season::Spring);
		auto count = std::array<int, SeasonCount>{};
		auto all = 0;
		// (The smallest valley : 146 blocks at its closest, Borders)
		for (auto dy = -146; dy <= 146; dy += 2) {
			for (auto dx = -146; dx <= 146; dx += 2) {
				if (std::hypot(dx, dy) >= 146.) {
					continue;
				}
				const auto mix = ValleyMix(10160, 10315, seed, 10160. + dx, 10315. + dy);
				auto sum = 0.F;
				for (const auto much : mix) {
					CHECK(much >= -0.001F);
					sum += much;
				}
				CHECK(std::abs(sum - 1.F) < 0.001F);
				count[static_cast<std::size_t>(Main(mix))]++;
				all++;
			}
		}
		for (const auto n : count) {
			CHECK(n * 100 / all >= 12);
		}
	}
}
