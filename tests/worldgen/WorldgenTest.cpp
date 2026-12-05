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

TEST_CASE("the finite world is the golden one") {
	Compare(FiniteFile, goldens::Finite());
}

TEST_CASE("the infinite world is the golden one") {
	Compare(InfiniteFile, goldens::Infinite());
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
