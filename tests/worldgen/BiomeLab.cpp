// tools/biome-lab : the biomes of the infinite world as data (Data/World/biomes.ini, Generation/Biomes.h), without the game. The packs of
// SAD_PACKS laid over the data as the game lays them (from the folder of the game).
//   sad_biome_lab draw <seed> [blocks] [step] [out.png] : a picture of the kinds of biomes around the start (blocks wide, a pixel every
//       step blocks ; the sea blue, the base's kinds their colours, a pack's kinds others), the share of each kind ; 1 s
//   sad_biome_lab hooks <seed> [rx ry] : the hooks of the regions of the packs (Data/World/regions, Generation/Hooks.h) : what they ask in the
//       regions around the start (1 s) ; with a region, built and written as the game does (3 s) : the events they placed, where to warp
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
#include "Game/Gameplay/World/Generation/Chipset.h"
#include "Game/Gameplay/World/Generation/Infinite.h"
#include "Game/Gameplay/World/Generation/InfiniteFiles.h"
#include "Game/Gameplay/World/Hooks/ScriptHooks.h"
#include <fstream>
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
		}		// The villages of the structures of the packs in the window, the nearest first : the door of each structure (where to warp to see it)
		auto villages = std::vector<std::pair<long long, std::string>>{};
		for (auto j = FloorDiv(cy - blocks / 2, VillageCell); j <= FloorDiv(cy + blocks / 2, VillageCell); j++) {
			for (auto i = FloorDiv(cx - blocks / 2, VillageCell); i <= FloorDiv(cx + blocks / 2, VillageCell); i++) {
				const auto* v = world.village(i, j);
				if (v == nullptr) {
					continue;
				}
				auto line = std::string{};
				for (const auto& b : v->v.buildings) {
					if (!b.structure.empty()) {
						const auto dx = b.x0 + b.door, dy = b.y0 + b.doorRow + 1;
						line += " " + b.structure + (b.kind == "center" ? " (centre)" : "") + " " + std::to_string(dx) + " " + std::to_string(dy)
							+ " (w_" + std::to_string(dx / 40) + "_" + std::to_string(dy / 40) + " " + std::to_string(dx % 40) + " " + std::to_string(dy % 40) + ")";
					}
				}
				if (!line.empty()) {
					const auto d = static_cast<long long>(v->v.center.first - cx) * (v->v.center.first - cx) + static_cast<long long>(v->v.center.second - cy) * (v->v.center.second - cy);
					villages.emplace_back(d, kinds[v->v.biome].name + " village at " + std::to_string(v->v.center.first) + " " + std::to_string(v->v.center.second) + " :" + line);
				}
			}
		}
		std::sort(villages.begin(), villages.end());
		for (auto k = std::size_t{ 0 }; k < std::min<std::size_t>(villages.size(), 4); k++) {
			std::printf("  %s\n", villages[k].second.c_str());
		}

		return 0;
	}

	// The world of the lab : as the game makes it (its borders fitted once, kept in build/tmp/biome-lab for these packs)
	std::string LabFolder(std::int64_t seed) {
		auto packs = std::string{ std::getenv("SAD_PACKS") != nullptr ? std::getenv("SAD_PACKS") : "" };
		std::replace_if(packs.begin(), packs.end(), [](char c) { return !std::isalnum(static_cast<unsigned char>(c)); }, '_');
		return "build/tmp/biome-lab/" + std::to_string(seed) + "_" + packs;
	}

	int Hooks(std::int64_t seed, const std::pair<int, int>* region) {
		UseScriptHooks();
		auto hooks = MakeRegionHooks();
		if (hooks == nullptr) {
			std::printf("no hook of the regions (%s/*.miniska) in these packs\n", RegionHooksFolder().c_str());
			return 0;
		}
		for (const auto& name : hooks->names()) {
			std::printf("hook %s\n", name.c_str());
		}
		const auto folder = LabFolder(seed);
		std::filesystem::create_directories(folder);
		auto plain = Infinite{ seed };
		const auto plan = borders::LoadOrFit(folder, plain);
		if (!plan) {
			std::printf("no borders fit this world : no hook (the game's writer asks them in the lands)\n");
			return 1;
		}
		auto world = Infinite{ seed };
		world.setStart(plan->village);
		const auto edges = borders::Borders{ *plan, seed };
		world.setLands([&edges](int x, int y) {
			const auto land = edges.landAt(x, y);
			return land == borders::Land::Paper ? -1 : static_cast<int>(land);
		});
		if (region == nullptr) {
			// (What they ask, region by region around the start : the blocks asked, before the writer moves them to one that fits)
			const auto [sx, sy] = RegionOf(plan->start.first, plan->start.second);
			auto asked = 0;
			for (auto ry = sy - 3; ry <= sy + 3; ry++) {
				for (auto rx = sx - 3; rx <= sx + 3; rx++) {
					auto r = HookRegion{};
					r.rx = rx;
					r.ry = ry;
					r.seed = seed;
					const auto middle = edges.landAt(rx * Region + Region / 2, ry * Region + Region / 2);
					r.land = middle == borders::Land::Paper ? "paper" : LandNames[static_cast<std::size_t>(middle)];
					for (auto j = 0; j < RegionChunks; j++) {
						for (auto i = 0; i < RegionChunks; i++) {
							r.kinds.emplace_back(BiomeKinds()[world.biome((rx * RegionChunks + i) * Chunk + Chunk / 2, (ry * RegionChunks + j) * Chunk + Chunk / 2)].name);
						}
					}
					for (const auto& place : hooks->place(r)) {
						asked++;
						std::printf("  region %d %d (%s) : %s asks %d %d (%s) : %s\n", rx, ry, r.land.c_str(), place.hook.c_str(), rx * Region + place.x, ry * Region + place.y, place.need.c_str(), place.line.c_str());
					}
				}
			}
			for (const auto& error : hooks->errors()) {
				std::printf("ERROR %s\n", error.c_str());
				asked = -1;
			}
			std::printf("%d things asked in the 7 x 7 regions around the start (region %d %d) ; built : hooks %lld <rx> <ry>\n", asked < 0 ? 0 : asked, sx, sy, static_cast<long long>(seed));
			return asked < 0 ? 1 : 0;
		}
		// The region built and written as the game does : the events of the hooks' scripts in its chunks
		auto scripts = std::set<std::string>{};
		{
			auto r = HookRegion{};
			r.rx = region->first;
			r.ry = region->second;
			r.seed = seed;
			r.land = "valley";
			r.kinds.assign(RegionChunks * RegionChunks, "heath");
			for (auto k = 0; k < BiomeKinds().size(); k++) {
				r.kinds.assign(RegionChunks * RegionChunks, BiomeKinds()[static_cast<Kind>(k)].name);
				for (const auto& place : hooks->place(r)) {
					scripts.insert(place.line.substr(0, place.line.find(',')));
				}
			}
			hooks->errors();
		}
		const auto out = folder + "/world";
		std::filesystem::remove_all(out);
		auto writer = InfiniteWriter{ seed, out, out };
		writer.prepare();
		auto found = 0;
		for (auto j = 0; j < RegionChunks; j++) {
			for (auto i = 0; i < RegionChunks; i++) {
				const auto cx = region->first * RegionChunks + i, cy = region->second * RegionChunks + j;
				writer.write(cx, cy);
				const auto name = "w_" + std::to_string(cx) + "_" + std::to_string(cy);
				auto in = std::ifstream{ out + "/" + name + "/" + name + "E.txt" };
				for (auto line = std::string{}; std::getline(in, line);) {
					auto words = std::istringstream{ line };
					auto x = 0, y = 0, z = 0;
					auto rest = std::string{};
					words >> x >> y >> z;
					std::getline(words >> std::ws, rest);
					if (scripts.count(rest.substr(0, rest.find(','))) > 0) {
						found++;
						std::printf("  %s %d %d (world %d %d) : %s\n", name.c_str(), x, y, cx * Chunk + x, cy * Chunk + y, rest.c_str());
					}
				}
			}
		}
		std::printf("%d events of the hooks in the region %d %d (warp : tools/agent/warp.miniska <map> <x> <y+1>, a new game with these packs and seed)\n", found, region->first, region->second);
		return 0;
	}

	void Test() {
		// The mistakes, with their line
		Expect(ErrorOf("[Biome a]\nlook=meadow\nfroest=1\n").find("biomes.ini:3 : unknown key \"froest\"") != std::string::npos, "an unknown key");
		Expect(ErrorOf("[Biome a]\nlook=jungle\n").find("biomes.ini:2") != std::string::npos, "a look that is not drawn");
		Expect(ErrorOf("[Biome a]\nclimate=t>0.5 x<3\n").find("biomes.ini:2") != std::string::npos, "a climate mistyped");
		Expect(ErrorOf("look=meadow\n").find("biomes.ini:1") != std::string::npos, "a key before any biome");
		// The structures of the packs : their keys, the buildings of a biome that name them
		Expect(ErrorOf("[Biome a]\nlook=meadow\nbuildings=hall:1\n").find("no [Structure hall]") != std::string::npos, "a building with no structure");
		Expect(ErrorOf("[Structure hall]\nsize=5 5\ndoor=5\n[Biome a]\nlook=meadow\n").find("door=") != std::string::npos, "a door out of its structure");
		Expect(ErrorOf("[Structure hall]\nsize=5 1\ndoor=2\n[Biome a]\nlook=meadow\n").find("size=") != std::string::npos, "a structure with no wall");
		Expect(ErrorOf("[Structure hall]\nsize=5 5\ndoor=2\nroof=x\n").find("biomes.ini:4") != std::string::npos, "an unknown key of a structure");
		Expect(ErrorOf("[Structure hall]\nsize=5 5\ndoor=2\n[Biome a]\nlook=meadow\nbuildings=hall:0\n").find("weight") != std::string::npos, "a weight of 0");
		Expect(ErrorOf("[Structure hall]\nsize=5 5\ndoor=2\nroom=hall\n[Biome a]\nlook=meadow\nbuildings=hall:1, house:2\ncenter=hall\n").empty(), "a structure and its buildings");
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
		// Its structures : the halls among the houses of the heath, its moot-house their centre, their drawings in the atlas
		Expect(over.structures().size() == 2 && over.structures().count("hall") > 0 && over.structures().at("hall").room == "hall"
			&& over.structures().at("moot").w == 6 && over[static_cast<Kind>(heath)].center == "moot", "the sample pack's structures");
		{
			auto halls = 0, moots = 0, houses = 0, others = 0;
			for (auto seed = 1; seed <= 4; seed++) {
				auto world = Infinite{ seed };
				for (auto j = -6; j <= 6; j++) {
					for (auto i = -6; i <= 6; i++) {
						const auto* v = world.village(Center / VillageCell + i, Center / VillageCell + j);
						if (v == nullptr) {
							continue;
						}
						for (const auto& b : v->v.buildings) {
							const auto ofHeath = v->v.biome == heath;
							halls += b.structure == "hall" && ofHeath && b.kind == "house" && b.room == "hall" && b.w == 5 ? 1 : 0;
							moots += b.structure == "moot" && ofHeath && b.kind == "center" ? 1 : 0;
							houses += b.structure.empty() && ofHeath && b.kind == "house" ? 1 : 0;
							others += !b.structure.empty() && !ofHeath ? 1 : 0;
						}
					}
				}
			}
			std::printf("  the heath's villages : %d halls, %d moot-houses, %d houses\n", halls, moots, houses);
			Expect(halls > 0 && moots > 0 && houses > halls && others == 0, "the halls and the moot-houses in the villages of the heath only");
			const auto atlas = LoadAtlas("./Resources/Worldgen");
			Expect(atlas->has("('stamp', 'hall', 4, 4)") && atlas->base("('stamp', 'hall', 0, 0)") == 4 && atlas->mask("('stamp', 'moot', 3, 2)") == 0xFFFF
				&& atlas->frames("('stamp', 'moot', 5, 4)", 2).front().side == TileSize, "the structures' drawings in the atlas, in every look");
		}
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
		// The hooks of the regions (Generation/Hooks.h) : what one answers read, its mistakes said ; the sample pack's cairns in the regions with heath
		{
			const auto error = [](const std::string& text) {
				try {
					ParseHookPlace("h", text, Region);
				} catch (const std::exception& e) {
					return std::string{ e.what() };
				}
				return std::string{};
			};
			const auto place = ParseHookPlace("h", "12 30 open Levels/x.miniska, place, $x, $y, $zone", Region);
			Expect(place.x == 12 && place.y == 30 && place.need == "open" && place.line == "Levels/x.miniska, place, $x, $y, $zone", "a place read");
			Expect(HookEvent(place.line, 10012, 9030, 7, 1) == "Levels/x.miniska, place, 10012, 9030, 7", "its marks replaced");
			Expect(error("12 open Levels/x.miniska").find("is not") != std::string::npos, "a place without its block");
			Expect(error("12 30 flat Levels/x.miniska").find("free or open") != std::string::npos, "a need unknown");
			Expect(error("12 320 free Levels/x.miniska").find("in the region") != std::string::npos, "a block out of the region");
			Expect(error("12 30 free hello").find("no event") != std::string::npos, "no event");
		}
		{
			UseScriptHooks();
			auto hooks = MakeRegionHooks();
			Expect(hooks != nullptr && hooks->names() == std::vector<std::string>{ "cairns" }, "the sample pack's hook of the regions");
			if (hooks != nullptr) {
				auto r = HookRegion{};
				r.rx = 30;
				r.ry = 31;
				r.seed = 7;
				r.land = "valley";
				r.kinds.assign(RegionChunks * RegionChunks, "meadow");
				Expect(hooks->place(r).empty(), "no cairn without heath");
				r.kinds[10] = "heath";
				r.kinds[20] = "heath";
				const auto places = hooks->place(r);
				Expect(places.size() == 1 && places[0].x == 2 * Chunk + Chunk / 2 && places[0].y == Chunk + Chunk / 2 && places[0].need == "free"
					&& places[0].line == "Levels/sample/cairn.miniska, place, $x, $y, $zone", "a cairn in the first chunk of heath");
				const auto errors = hooks->errors();
				Expect(errors.empty(), "the sample's hook runs (" + (errors.empty() ? std::string{} : errors[0]) + ")");
			}
			// A hook that is not one : said, the others go on
			const auto folder = std::string{ "build/tmp/biome-lab/hooks" };
			std::filesystem::create_directories(folder);
			std::ofstream{ folder + "/a.miniska" } << "place = function(rx: int, ry: int): string[] do\n\treturn []: string\nend\n";
			std::ofstream{ folder + "/b.miniska" } << "place = function(rx: int, ry: int, seed: int, land: string, kinds: string[]): string[] do\n\treturn [\"1 2 free Levels/b.miniska, $x\", \"5 5 wide x\"]\nend\n";
			std::ofstream{ folder + "/c.miniska" } << "place = function(rx: int, ry: int, seed: int, land: string, kinds: string[]): string[] do\n\treturn [land + \" 2 free Levels/c.miniska\"]\nend\n";
			const auto kept = RegionHooksFolder();
			RegionHooksFolder() = folder;
			auto broken = MakeRegionHooks();
			RegionHooksFolder() = kept;
			auto r = HookRegion{};
			r.land = "racines";
			const auto places = broken->place(r);
			const auto errors = broken->errors();
			auto said = std::string{};
			for (const auto& e : errors) {
				said += e + " | ";
			}
			Expect(places.empty() && errors.size() == 3 && said.find("hook a : place is") != std::string::npos && said.find("hook b, region 0 0 : b : \"5 5 wide x\"") != std::string::npos
				&& said.find("hook c, region 0 0 : c : \"racines 2") != std::string::npos, "the hooks that fail said, nothing of them placed (" + said + ")");
			Expect(broken->place(r).empty() && broken->errors().size() == 2, "a hook that does not compile said once");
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
	if (mode == "hooks" && argc > 2) {
		auto errors = std::vector<std::string>{};
		packs::Use(errors);
		for (const auto& error : errors) {
			std::fprintf(stderr, "%s\n", error.c_str());
		}
		UseBiomes("./Data/World/biomes.ini");
		const auto region = std::pair<int, int>{ argc > 4 ? std::atoi(argv[3]) : 0, argc > 4 ? std::atoi(argv[4]) : 0 };
		return Hooks(std::atoll(argv[2]), argc > 4 ? &region : nullptr);
	}
	std::fprintf(stderr, "sad_biome_lab draw <seed> [blocks] [step] [out.png] [x y] | hooks <seed> [rx ry] | test\n");
	return 2;
}
