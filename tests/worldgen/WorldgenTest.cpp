// The world generator (src/src/Game/Gameplay/World/Generation) : its golden files (tests/worldgen/golden.txt and
// infinite.txt : regression snapshots, made by Goldens.cpp) and a few rules of its own. After a change of the
// generator, or of what it reads, "build/bin/sad_worldgen_test --write" (from the root of the repository) writes the
// files again : their diff says which stages moved.
#define DOCTEST_CONFIG_IMPLEMENT
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <optional>
#include <string>
#include <vector>
#include "doctest.h"
#include "Goldens.h"
#include "Game/Gameplay/World/Generation/Chipset.h"
#include "Game/Gameplay/World/Generation/Infinite.h"
#include "Game/Gameplay/World/Generation/Layers.h"
#include "Game/Gameplay/World/Generation/Region.h"

namespace {
	const char* const FiniteFile = "tests/worldgen/golden.txt";
	const char* const InfiniteFile = "tests/worldgen/infinite.txt";

	bool Write(const char* path, const std::vector<std::string>& lines) {
		auto file = std::ofstream{ path, std::ios::binary };
		for (const auto& line : lines) {
			file << line << '\n';
		}
		file.close();
		std::printf("%s : %zu lines%s\n", path, lines.size(), file ? "" : " NOT WRITTEN");
		return static_cast<bool>(file);
	}

	void Compare(const char* path, const std::vector<std::string>& made) {
		auto file = std::ifstream{ path };
		REQUIRE(file.good());
		auto expected = std::vector<std::string>{};
		for (auto line = std::string{}; std::getline(file, line);) {
			expected.push_back(line);
		}
		auto wrong = 0;
		for (auto i = 0u; i < std::max(made.size(), expected.size()) && wrong < 10; i++) {
			const auto now = i < made.size() ? made[i] : std::string{ "(nothing)" };
			const auto golden = i < expected.size() ? expected[i] : std::string{ "(nothing)" };
			if (now != golden) {
				wrong++;
				FAIL_CHECK(path << " line " << i + 1 << "\n  golden : " << golden << "\n  now    : " << now);
			}
		}
		CHECK(made.size() == expected.size());
	}
}

int main(int argc, char** argv) {
	if (argc == 2 && std::strcmp(argv[1], "--write") == 0) {
		const auto finite = Write(FiniteFile, goldens::Finite());
		return Write(InfiniteFile, goldens::Infinite()) && finite ? 0 : 1;
	}
	return doctest::Context{ argc, argv }.run();
}

// A lair is a clearing on dry ground : its guardian never one that lives only in the water (the rule of WorldState::waterOnly : its
// first type Eau, not "lives=both" ; Data/Monsters)
TEST_CASE("the guardians of the lairs live out of the water") {
	const auto waterOnly = [](int monster) {
		auto file = std::ifstream{ "Data/Monsters/" + std::to_string(monster) + ".ini" };
		REQUIRE_MESSAGE(file.good(), "Data/Monsters/" << monster << ".ini (run from the repository root)");
		auto water = false;
		auto both = false;
		for (auto line = std::string{}; std::getline(file, line);) {
			water = water || line.rfind("type1=Eau", 0) == 0;
			both = both || line.rfind("lives=both", 0) == 0;
		}
		return water && !both;
	};
	for (const auto* table : { &worldgen::LairChampions(), &worldgen::LairBosses() }) {
		for (const auto& [biome, monsters] : *table) {
			for (const auto monster : monsters) {
				CHECK_MESSAGE(!waterOnly(monster), "the lairs of " << biome << " : " << monster << " lives only in the water");
			}
		}
	}
}

TEST_CASE("the finite world is the golden one") {
	Compare(FiniteFile, goldens::Finite());
}

TEST_CASE("the infinite world is the golden one") {
	Compare(InfiniteFile, goldens::Infinite());
}

// A region is the same whatever is built around it : every value of the infinite world a pure function of the block
TEST_CASE("the terrain of a region alone is the terrain of the same blocks inside a bigger window") {
	auto world = worldgen::Infinite{ 7 };
	const auto start = world.start();
	const auto center = world.village(start.first, start.second)->v.center;
	const auto at = worldgen::RegionOf(center.first, center.second);
	const auto x0 = at.first * worldgen::Region, y0 = at.second * worldgen::Region;
	const auto alone = world.area(x0, y0, x0 + worldgen::Region, y0 + worldgen::Region);
	// (Another world, other caches, the region off the middle of the window)
	const auto big = worldgen::Infinite{ 7 }.area(x0 - 97, y0 - 41, x0 + worldgen::Region + 133, y0 + worldgen::Region + 58);
	auto different = 0;
	for (auto y = y0; y < y0 + worldgen::Region; y++) {
		for (auto x = x0; x < x0 + worldgen::Region; x++) {
			different += alone.at(x, y).ground != big.at(x, y).ground || alone.at(x, y).level != big.at(x, y).level;
		}
	}
	CHECK(different == 0);
	auto stairs = std::vector<worldgen::Block>{};
	for (const auto& [x, y] : big.stairs) {
		if (x >= x0 && x < x0 + worldgen::Region && y >= y0 && y < y0 + worldgen::Region) {
			stairs.push_back({ x, y });
		}
	}
	CHECK(!alone.stairs.empty());
	CHECK(stairs == alone.stairs);
}

TEST_CASE("a region built in a wider window writes the same files") {
	const auto files = goldens::StartRegionFiles(7, worldgen::BuildMargin);
	CHECK(!files.empty());
	CHECK(goldens::StartRegionFiles(7, worldgen::BuildMargin + worldgen::Chunk) == files);
}

TEST_CASE("a peak of the Beyond : its zone up to 10 levels higher at its summit, less down its slopes ; a land's peak : its zone the same") {
	auto plain = worldgen::Infinite{ 7 };
	auto hard = worldgen::Infinite{ 7 };
	auto land = worldgen::Infinite{ 7 };
	const auto top = worldgen::Block{ 11320, 9880 };
	hard.setPeaks([top](int, int) { return std::optional<worldgen::Infinite::Peak>{ worldgen::Infinite::Peak{ top, 8, 24, 10 } }; });
	land.setPeaks([top](int, int) { return std::optional<worldgen::Infinite::Peak>{ worldgen::Infinite::Peak{ top, 5, 14, 0 } }; });
	const auto cx = top.first / worldgen::Chunk, cy = top.second / worldgen::Chunk;
	CHECK(hard.zoneLevel(cx, cy) >= plain.zoneLevel(cx, cy) + 8);
	CHECK(land.zoneLevel(cx, cy) == plain.zoneLevel(cx, cy));
	// (Down its slopes : less ; out of its rings : nothing)
	const auto slope = hard.zoneLevel(cx + 3, cy) - plain.zoneLevel(cx + 3, cy);
	CHECK(slope > 0);
	CHECK(slope < hard.zoneLevel(cx, cy) - plain.zoneLevel(cx, cy));
	CHECK(hard.zoneLevel(cx + 6, cy) == plain.zoneLevel(cx + 6, cy));
}

TEST_CASE("the png writer writes what the png reader reads") {
	auto image = worldgen::RgbImage{ 37, 21 };
	for (auto i = 0u; i < image.rgb.size(); i++) {
		image.rgb[i] = static_cast<std::uint8_t>((i * 7 / 9) % 256 ^ (i % 5 == 0 ? 0 : 3));
	}
	CHECK(worldgen::DecodePng(worldgen::EncodePng(image)).rgb == image.rgb);
	const auto atlas = worldgen::ReadPng("Resources/Worldgen/tiles.png");
	CHECK(worldgen::DecodePng(worldgen::EncodePng(atlas)).rgb == atlas.rgb);
}

TEST_CASE("the png reader reads the atlas of the tiles") {
	const auto image = worldgen::ReadPng("Resources/Worldgen/tiles.png");
	CHECK(image.width == worldgen::BiomeCount * 4 * worldgen::Voxels);
	CHECK(image.height % worldgen::Voxels == 0);
	// The first tile (the water, frame 0, meadow) : no colour key in it
	const auto* p = image.at(0, 0);
	CHECK(!(p[0] == 190 && p[1] == 151 && p[2] == 255));
}
