// tools/biome-lab : the biomes of the infinite world as data (Data/World/biomes.ini, Generation/Biomes.h), without the game. The packs of
// SAD_PACKS laid over the data as the game lays them (from the folder of the game).
//   sad_biome_lab draw <seed> [blocks] [step] [out.png] : a picture of the kinds of biomes around the start (blocks wide, a pixel every
//       step blocks ; the sea blue, the base's kinds their colours, a pack's kinds others), the share of each kind ; 1 s
//   sad_biome_lab test : the file read (its mistakes said with their line), the base's kinds as drawn, the table of the climate ; a pack's
//       biome (tests/packs/sample : heath) found in worlds, the base's kinds kept (ctest sad_biomes)
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <memory>
#include <set>
#include <sstream>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
#include "Base/IO/Assets.h"
#include "Core/Utils/Png.h"
#include "Game/Gameplay/World/Generation/Biomes.h"
#include "Game/Gameplay/World/Borders/Borders.h"
#include "Game/Gameplay/World/Generation/Files.h"
#include "Game/Gameplay/World/Generation/Infinite.h"
#include "Game/Packs/Packs.h"

namespace {
	using namespace worldgen;
	int Failures = 0;

	void Expect(bool ok, const std::string& what) {
		if (!ok) {
			std::printf("FAILED : %s\n", what.c_str());
			Failures++;
		}
	}

	std::string ErrorOf(const std::string& text) {
		try {
			Biomes::Parse(text);
		} catch (const std::exception& e) {
			return e.what();
		}
		return "";
	}

	std::array<std::uint8_t, 3> Colour(const Biomes& kinds, Kind k) {
		static const std::array<std::array<std::uint8_t, 3>, 4> looks{ { { 110, 170, 80 }, { 200, 120, 50 }, { 235, 240, 245 }, { 225, 200, 120 } } };
		static const std::array<std::array<std::uint8_t, 3>, 8> others{ { { 150, 80, 170 }, { 40, 160, 160 }, { 220, 90, 140 }, { 90, 90, 200 },
			{ 170, 170, 40 }, { 120, 60, 40 }, { 60, 120, 60 }, { 200, 60, 60 } } };
		const auto& b = kinds[k];
		if (b.name == BiomeName(b.look)) {
			return looks[static_cast<std::size_t>(b.look)];
		}
		return others[static_cast<std::size_t>(k) % others.size()];
	}

	int Draw(std::int64_t seed, int blocks, int step, const std::string& out, const std::pair<int, int>* at) {
		const auto& kinds = BiomeKinds();
		// The world as the game makes it : its borders (fitted once, kept in build/tmp/biome-lab for these packs), its start, the variants of
		// the biomes in their lands
		auto plain = Infinite{ seed };
		auto packs = std::string{ std::getenv("SAD_PACKS") != nullptr ? std::getenv("SAD_PACKS") : "" };
		std::replace_if(packs.begin(), packs.end(), [](char c) { return !std::isalnum(static_cast<unsigned char>(c)); }, '_');
		const auto folder = "build/tmp/biome-lab/" + std::to_string(seed) + "_" + packs;
		std::filesystem::create_directories(folder);
		const auto plan = borders::LoadOrFit(folder, plain);
		auto world = Infinite{ seed };
		auto edges = std::unique_ptr<borders::Borders>{};
		if (plan) {
			world.setStart(plan->village);
			edges = std::make_unique<borders::Borders>(*plan, seed);
			world.setLands([&edges](int x, int y) {
				const auto land = edges->landAt(x, y);
				return land == borders::Land::Paper ? -1 : static_cast<int>(land);
			});
		}
		// (Around the start of the game, or a block given)
		const auto cx = at != nullptr ? at->first : plan ? plan->start.first : worldgen::Center;
		const auto cy = at != nullptr ? at->second : plan ? plan->start.second : worldgen::Center;
		const auto n = blocks / step;
		auto image = ska::png::RgbImage{ n, n };
		auto count = std::map<std::string, int>{};
		// (The nearest block of each kind to the start : where to warp to see it)
		auto nearest = std::map<std::string, std::pair<long long, std::pair<int, int>>>{};
		auto land = 0;
		for (auto y = 0; y < n; y++) {
			for (auto x = 0; x < n; x++) {
				const auto bx = cx - blocks / 2 + x * step;
				const auto by = cy - blocks / 2 + y * step;
				auto* p = image.at(x, y);
				if (world.ocean(bx, by) != Sea::None) {
					p[0] = 40, p[1] = 80, p[2] = 150;
					continue;
				}
				// (The paper between the lands : grey)
				if (edges != nullptr && edges->landAt(bx, by) == borders::Land::Paper) {
					p[0] = p[1] = p[2] = 150;
					continue;
				}
				const auto k = world.biome(bx, by);
				const auto c = Colour(kinds, k);
				p[0] = c[0], p[1] = c[1], p[2] = c[2];
				count[kinds[k].name]++;
				const auto d = static_cast<long long>(bx - cx) * (bx - cx) + static_cast<long long>(by - cy) * (by - cy);
				if (nearest.count(kinds[k].name) == 0 || d < nearest[kinds[k].name].first) {
					nearest[kinds[k].name] = { d, { bx, by } };
				}
				land++;
			}
		}
		// (The start : a black cross)
		for (auto d = -3; d <= 3; d++) {
			for (const auto& [x, y] : { std::pair<int, int>{ n / 2 + d, n / 2 }, { n / 2, n / 2 + d } }) {
				auto* p = image.at(x, y);
				p[0] = p[1] = p[2] = 0;
			}
		}
		ska::png::WriteFile(out, ska::png::EncodePng(image));
		std::printf("%s : %d x %d blocks around (%d, %d) (the paper grey), a pixel every %d\n", out.c_str(), blocks, blocks, cx, cy, step);
		for (auto k = 0; k < kinds.size(); k++) {
			const auto& b = kinds[static_cast<Kind>(k)];
			const auto c = count[b.name];
			const auto at = nearest.count(b.name) > 0 ? nearest[b.name].second : std::pair<int, int>{ -1, -1 };
			std::printf("  %-10s look %-7s%s %5.1f %% of the land, the nearest at %d %d (w_%d_%d %d %d)\n", b.name.c_str(), BiomeName(b.look), b.tiles.empty() ? "" : (" (its own : " + b.tiles + ")").c_str(), land > 0 ? 100.0 * c / land : 0.0,
				at.first, at.second, at.first / Chunk, at.second / Chunk, at.first % Chunk, at.second % Chunk);
		}
		return 0;
	}

	void Test() {
		// The mistakes, with their line
		Expect(ErrorOf("[Biome a]\nlook=meadow\nfroest=1\n").find("biomes.ini:3 : unknown key \"froest\"") != std::string::npos, "an unknown key");
		Expect(ErrorOf("[Biome a]\nlook=jungle\n").find("biomes.ini:2") != std::string::npos, "a look that is not drawn");
		Expect(ErrorOf("[Biome a]\nclimate=t>0.5 x<3\n").find("biomes.ini:2") != std::string::npos, "a climate mistyped");
		Expect(ErrorOf("look=meadow\n").find("biomes.ini:1") != std::string::npos, "a key before any biome");
		Expect(ErrorOf("; nothing\n").find("no biome") != std::string::npos, "no biome");
		Expect(ErrorOf("[Biome a]\nlook=meadow\ntiles=x\n[Biome b]\nlook=snow\ntiles=x\n").find("drawn as two biomes") != std::string::npos, "a look of a pack drawn as two biomes");
		auto many = std::string{};
		for (auto k = 0; k <= MaxLooks - BiomeCount; k++) {
			many += "[Biome b" + std::to_string(k) + "]\ntiles=t" + std::to_string(k) + "\n";
		}
		Expect(ErrorOf(many).find("looks of their own") != std::string::npos, "more looks of packs than the corners hold");
		// The variants of the lands : of= first, with land=, of a biome before it, one a biome and a land
		Expect(ErrorOf("[Biome a]\n[Biome b]\nland=racines\nof=a\n").find("biomes.ini:4 : of= is the first key") != std::string::npos, "of= after another key");
		Expect(ErrorOf("[Biome a]\n[Biome b]\nof=a\n").find("go together") != std::string::npos, "of= without land=");
		Expect(ErrorOf("[Biome a]\n[Biome b]\nof=z\nland=racines\n").find("biomes.ini:3") != std::string::npos, "of= a biome that is not there");
		Expect(ErrorOf("[Biome a]\n[Biome b]\nof=a\nland=atlantis\n").find("biomes.ini:4") != std::string::npos, "a land that is not");
		Expect(ErrorOf("[Biome a]\n[Biome b]\nof=a\nland=forges\n[Biome c]\nof=a\nland=forges\n").find("already the variant") != std::string::npos, "two variants of a biome in a land");
		{
			const auto v = Biomes::Parse("[Biome a]\nlook=desert\nlift=0.05\nstart=1\n[Biome b]\nof=a\nland=forges\nroofs=roofg\n");
			const auto& b = v[1];
			Expect(b.look == Biome::Desert && b.lift == 0.05 && b.never && !b.start && b.roofs == std::vector<std::string>{ "roofg" } && b.name == "b",
				"a variant : the keys of its biome, its own over them, never in the climate");
			Expect(v.variant(0, 2) == 1 && v.variant(0, 1) == 0 && v.variant(0, -1) == 0 && v.variant(1, 2) == 1, "the variant of a biome in its land only");
			Expect(v.climate(0.5, 0.5) == 0, "a variant not in the table of the climate");
		}
		// The base : its kinds the drawn biomes, in their order ; its table of the climate
		const auto& base = BiomeKinds();
		Expect(base.size() == BiomeCount, "the base has the four drawn biomes");
		for (auto b = 0; b < BiomeCount && b < base.size(); b++) {
			const auto& kind = base[static_cast<Kind>(b)];
			Expect(kind.name == BiomeName(static_cast<Biome>(b)) && kind.look == static_cast<Biome>(b), "the kind " + std::to_string(b) + " is the drawn biome " + BiomeName(static_cast<Biome>(b)));
		}
		Expect(base[base.climate(0.9, 0.9)].name == "desert", "hot : desert");
		Expect(base[base.climate(0.5, 0.6)].name == "autumn", "wet : autumn");
		Expect(base[base.climate(0.1, 0.1)].name == "meadow", "else : meadow");
		Expect(base[base.climate(0.78, 0.2)].name == "meadow", "t>0.78 : above, not at");
		Expect(base.looks().empty(), "the base : no look of a pack");
		for (auto b = 0; b < base.size(); b++) {
			Expect(base[static_cast<Kind>(b)].drawn == static_cast<Look>(base[static_cast<Kind>(b)].look), "the base's kinds drawn as their biome");
		}
		// A pack's biome over the base : the base's kinds kept, its own after them, met in worlds
#ifndef _WIN32
		setenv("SAD_PACKS", "tests/packs/sample", 1);
#endif
		auto errors = std::vector<std::string>{};
		packs::Use(errors);
		UseBiomes("./Data/World/biomes.ini");
		const auto& over = BiomeKinds();
		Expect(errors.empty(), "the sample pack laid");
		Expect(over.size() > BiomeCount && over.find("heath") >= BiomeCount, "the sample pack's heath, after the base's kinds");
		for (auto b = 0; b < BiomeCount && b < over.size(); b++) {
			Expect(over[static_cast<Kind>(b)].name == BiomeName(static_cast<Biome>(b)), "the base's kinds kept under a pack");
		}
		const auto heath = over.find("heath");
		// Its own look : the fifth, its painted tiles over the meadow's ; what it does not paint (the villages), the meadow's
		Expect(heath >= 0 && over[static_cast<Kind>(heath)].drawn == BiomeCount && over.looks().size() == 2 && over.looks()[0].name == "heath" && over.looks()[1].name == "racines"
			&& over.looks()[0].like == Biome::Meadow, "the heath drawn in its own look, the first of the packs, like a meadow");
		const auto atlas = LoadAtlas("./Resources/Worldgen");
		auto painted = std::set<std::string>{};
		{
			auto index = ska::Assets::stream("./Resources/Worldgen/looks/heath.txt");
			auto line = std::string{};
			while (std::getline(index, line)) {
				painted.insert(line.substr(line.find(' ') + 1));
			}
		}
		auto tiles = ska::Assets::stream("./Resources/Worldgen/tiles.txt");
		auto line = std::string{};
		auto own = 0, kept = 0, ground = 0;
		while (std::getline(tiles, line)) {
			auto words = std::istringstream{ line };
			auto skip = std::string{};
			words >> skip >> skip >> skip >> skip;
			const auto key = line.substr(static_cast<std::size_t>(words.tellg()) + 1);
			const auto same = atlas->frames(key, BiomeCount) == atlas->frames(key, static_cast<Look>(Biome::Meadow));
			if (key.rfind("('ground', 'grass', None", 0) == 0) {
				ground += same ? 0 : 1;
			} else if (painted.count(key) > 0) {
				own += same ? 0 : 1;
			} else if (key.rfind("('ground'", 0) != 0 && key.rfind("('bank'", 0) != 0) {
				kept += same ? 1 : -1000;
			}
		}
		std::printf("  the heath's look : %d tiles painted, %d grounds composed, %d drawn as the meadow\n", own, ground, kept);
		Expect(own > 100, "the heath's painted tiles its own (" + std::to_string(own) + ")");
		Expect(ground > 0, "its grass composed from its own ground");
		Expect(kept > 0, "the tiles it does not paint, the meadow's (" + std::to_string(kept) + ")");
		auto met = 0;
		for (auto seed = 1; seed <= 4; seed++) {
			auto world = Infinite{ seed };
			auto found = false;
			for (auto y = worldgen::Center - 1500; y < worldgen::Center + 1500 && !found; y += 24) {
				for (auto x = worldgen::Center - 1500; x < worldgen::Center + 1500 && !found; x += 24) {
					found = world.biome(x, y) == heath;
				}
			}
			met += found ? 1 : 0;
		}
		Expect(met >= 2, "the heath met in worlds (" + std::to_string(met) + " of 4)");
		// Its meadows of the Racines : in that land only (a land of the game's borders : here the west half), the rest of the world as it was
		const auto racines = over.find("meadow_racines");
		Expect(racines >= 0 && over.variant(static_cast<Kind>(Biome::Meadow), 1) == racines, "the sample pack's meadows of the Racines");
		{
			auto plain = Infinite{ 7 };
			auto lands = Infinite{ 7 };
			lands.setLands([](int x, int) { return x < worldgen::Center ? 1 : 4; });
			auto inside = 0, outside = 0, wrong = 0;
			for (auto y = worldgen::Center - 1200; y < worldgen::Center + 1200; y += 16) {
				for (auto x = worldgen::Center - 1200; x < worldgen::Center + 1200; x += 16) {
					if (std::abs(x - worldgen::Center) < 64) {
						continue;
					}
					const auto a = plain.biome(x, y);
					const auto b = lands.biome(x, y);
					const auto expected = x < worldgen::Center ? over.variant(a, 1) : a;
					wrong += b == expected ? 0 : 1;
					inside += x < worldgen::Center && b == racines ? 1 : 0;
					outside += x >= worldgen::Center && b == racines ? 1 : 0;
				}
			}
			Expect(wrong == 0 && inside > 0 && outside == 0, "the variant in its land only (" + std::to_string(inside) + " blocks, " + std::to_string(wrong) + " wrong)");
		}
	}
}

int main(int argc, char** argv) {
	const auto mode = argc > 1 ? std::string{ argv[1] } : std::string{};
	if (mode == "test") {
		Test();
		std::printf(Failures == 0 ? "biomes : ok\n" : "biomes : %d failed\n", Failures);
		return Failures == 0 ? 0 : 1;
	}
	if (mode == "draw" && argc > 2) {
		auto errors = std::vector<std::string>{};
		packs::Use(errors);
		for (const auto& error : errors) {
			std::fprintf(stderr, "%s\n", error.c_str());
		}
		const auto at = std::pair<int, int>{ argc > 7 ? std::atoi(argv[6]) : 0, argc > 7 ? std::atoi(argv[7]) : 0 };
		return Draw(std::atoll(argv[2]), argc > 3 ? std::atoi(argv[3]) : 4096, argc > 4 ? std::atoi(argv[4]) : 8, argc > 5 ? argv[5] : "build/tmp/biomes.png", argc > 7 ? &at : nullptr);
	}
	std::fprintf(stderr, "sad_biome_lab draw <seed> [blocks] [step] [out.png] [x y] | test\n");
	return 2;
}
