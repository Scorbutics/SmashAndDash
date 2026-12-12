// tools/biome-lab : the biomes of the infinite world as data (Data/World/biomes.ini, Generation/Biomes.h), without the game. The packs of
// SAD_PACKS laid over the data as the game lays them (from the folder of the game).
//   sad_biome_lab draw <seed> [blocks] [step] [out.png] : a picture of the kinds of biomes around the start (blocks wide, a pixel every
//       step blocks ; the sea blue, the base's kinds their colours, a pack's kinds others), the share of each kind ; 1 s
//   sad_biome_lab hooks <seed> [rx ry] : the hooks of the regions of the packs (Data/World/regions, Generation/Hooks.h) : what they ask in the
//       regions around the start (1 s) ; with a region, built and written as the game does (3 s) : the events they placed, where to warp
//   sad_biome_lab test : the file read (its mistakes said with their line), the base's kinds as drawn, the table of the climate ; a pack's
//       biome (tests/packs/sample : heath) found in worlds, the base's kinds kept (ctest sad_biomes)
#include <algorithm>
#include <chrono>
#include <cmath>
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
#include "Game/Packs/Served.h"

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
				return land == borders::PaperLand() ? -1 : static_cast<int>(land);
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
				if (edges != nullptr && edges->landAt(bx, by) == borders::PaperLand()) {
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
			return land == borders::PaperLand() ? -1 : static_cast<int>(land);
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
					r.land = LandName(static_cast<int>(middle));
					// (The fords of the moats, as the writer tells them : InfiniteWriter)
					for (const auto& f : edges.ringFords()) {
						r.fords.push_back(LandName(static_cast<int>(f.land)) + " " + std::to_string(f.index) + " " + std::to_string(f.in.first - rx * Region) + " "
							+ std::to_string(f.in.second - ry * Region) + " " + std::to_string(f.out.first - rx * Region) + " " + std::to_string(f.out.second - ry * Region));
					}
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
			// (A ford of each land in the middle : the hooks that answer one, the heart of a moat)
			for (auto land = 0; land < borders::LandCount(); land++) {
				for (auto which = 0; which < 3; which++) {
					r.fords.push_back(LandName(land) + " " + std::to_string(which) + " 160 160 150 150");
				}
			}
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
					// (The doors of the haunted houses too : World::haunts, into their rooms w_hantee_)
					if (!rest.empty() && (scripts.count(rest.substr(0, rest.find(','))) > 0 || rest.find("w_hantee_") != std::string::npos)) {
						found++;
						std::printf("  %s %d %d (world %d %d) : %s\n", name.c_str(), x, y, cx * Chunk + x, cy * Chunk + y, rest.c_str());
					}
				}
			}
		}
		std::printf("%d events of the hooks in the region %d %d (warp : tools/agent/warp.miniska <map> <x> <y+1>, a new game with these packs and seed)\n", found, region->first, region->second);
		return 0;
	}

	// The ruins the hooks ask for (the remains of the Marées : packs/marees/Data/World/regions/remains.miniska, World::placeRemains) in the regions rx0 .. rx1,
	// ry0 .. ry1, built as the game does : each ruin, its
	// flagstones, a block in front of it to warp to (a new game with this seed)
	int Remains(std::int64_t seed, int rx0, int ry0, int rx1, int ry1) {
		UseScriptHooks();
		const auto out = LabFolder(seed) + "/remains";
		std::filesystem::remove_all(out);
		std::filesystem::create_directories(out);
		auto writer = InfiniteWriter{ seed, out, out };
		writer.prepare();
		auto ruins = 0;
		for (auto ry = ry0; ry <= ry1; ry++) {
			for (auto rx = rx0; rx <= rx1; rx++) {
				const auto& world = writer.regionWorld(rx, ry);
				const auto keyOf = [&world](TileId tile) { return tile == NoTile || IsAnimated(tile) ? std::string{} : world.tiles().key(tile); };
				auto stones = 0;
				// (Its picture, 2 px a block : the flagstones grey, the ruins brown, the water blue, the walls dark : build/tmp/remains_<rx>_<ry>.png)
				auto image = ska::png::RgbImage{ Region * 2, Region * 2 };
				for (auto y = ry * Region; y < (ry + 1) * Region; y++) {
					for (auto x = rx * Region; x < (rx + 1) * Region; x++) {
						const auto base = keyOf(world.tile(Layer::Base, x, y));
						// (A flagstone of any paving : its key "('<paving>', ...")
						const auto paved = base.size() > 2 && PavingDrawn(base.substr(2, base.find('\'', 2) == std::string::npos ? 0 : base.find('\'', 2) - 2));
						stones += paved ? 1 : 0;
						auto colour = std::array<int, 3>{ 110, 170, 120 };
						if (!world.walk(x, y)) colour = { 70, 100, 80 };
						if (world.tile(Layer::Base, x, y) == AnimatedTile(Animated::Water)) colour = { 80, 140, 220 };
						if (paved) colour = { 225, 220, 205 };
						// (a ruin : a drawn remain, or a structure of the packs named *_ruin_*)
						const auto ruinKey = [](const std::string& k) { return k.find("'remain_") != std::string::npos || k.find("_ruin_") != std::string::npos; };
						if (ruinKey(keyOf(world.tile(Layer::Top, x, y))) || ruinKey(keyOf(world.tile(Layer::Middle, x, y)))) colour = { 150, 90, 50 };
						for (auto py = 0; py < 2; py++) {
							for (auto px = 0; px < 2; px++) {
								auto* p = image.at((x - rx * Region) * 2 + px, (y - ry * Region) * 2 + py);
								for (auto k = 0; k < 3; k++) {
									p[k] = static_cast<std::uint8_t>(colour[static_cast<std::size_t>(k)]);
								}
							}
						}
						const auto top = keyOf(world.tile(Layer::Top, x, y));
						if (ruinKey(top) && top.find(", 0, 0)") != std::string::npos) {
							ruins++;
							const auto cx = FloorDiv(x, Chunk), cy = FloorDiv(y, Chunk);
							std::printf("  %s at %d %d : warp w_%d_%d %d %d\n", top.c_str(), x, y, cx, cy, x - cx * Chunk, y - cy * Chunk + 3);
						}
					}
				}
				if (stones > 0) {
					const auto picture = "build/tmp/remains_" + std::to_string(rx) + "_" + std::to_string(ry) + ".png";
					ska::png::WriteFile(picture, ska::png::EncodePng(image));
					std::printf("region %d %d : %d flagstones (%s)\n", rx, ry, stones, picture.c_str());
				}
			}
		}
		std::printf("%d ruins\n", ruins);
		return 0;
	}

	void Test() {
		// (The packs as the game lays them : the base and the packs that come with it, the Racines)
		{
			auto errors = std::vector<std::string>{};
			packs::Use(errors);
			Expect(errors.empty(), "the packs that come with the game laid");
			UseBiomes("./Data/World/biomes.ini");
		}
		// (The villages and the cities planned by their scripts, the lands read from their data, as in the game)
		UseScriptPlans();
		{
			auto errors = std::vector<std::string>{};
			packs::Serve("Data/World/lands.miniska", GatheredLands(errors));
			Expect(ReadLandSetup().empty() && errors.empty(), "the lands read from their data");
		}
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
		// The base : its kinds the drawn biomes, in their order, then the variants of its lands (their own looks : the Racines, the Marées) ; its
		// table of the climate
		const auto& base = BiomeKinds();
		const auto baseStructures = base.structures().size();
		Expect(base.size() >= BiomeCount, "the base has the four drawn biomes first");
		for (auto b = BiomeCount; b < base.size(); b++) {
			Expect(base[static_cast<Kind>(b)].of >= 0, "the base's kinds after the drawn biomes are variants of the lands (" + base[static_cast<Kind>(b)].name + ")");
		}
		for (auto b = 0; b < BiomeCount && b < base.size(); b++) {
			const auto& kind = base[static_cast<Kind>(b)];
			Expect(kind.name == BiomeName(static_cast<Biome>(b)) && kind.look == static_cast<Biome>(b), "the kind " + std::to_string(b) + " is the drawn biome " + BiomeName(static_cast<Biome>(b)));
		}
		Expect(base[base.climate(0.9, 0.9)].name == "desert", "hot : desert");
		Expect(base[base.climate(0.5, 0.6)].name == "autumn", "wet : autumn");
		Expect(base[base.climate(0.1, 0.1)].name == "meadow", "else : meadow");
		Expect(base[base.climate(0.78, 0.2)].name == "meadow", "t>0.78 : above, not at");
		const auto lookNames = [](const Biomes& kinds) {
			auto names = std::vector<std::string>{};
			for (const auto& look : kinds.looks()) {
				names.push_back(look.name);
			}
			return names;
		};
		Expect(lookNames(base) == std::vector<std::string>{ "pinceaux", "racines", "marees", "marees", "forges" }, "the base : the looks of its lands (packs/pinceaux, packs/racines, packs/marees, packs/forges : the Marees tinted, twice)");
		{
			const auto marees = base.find("meadow_marees");
			Expect(marees >= 0 && base[static_cast<Kind>(marees)].drawnTo == base[static_cast<Kind>(marees)].drawn + 1
				&& base.looks()[2].hue == 136.0 && base.looks()[3].hue == 166.0, "a tint : its two hues, two looks of the same tiles");
			auto low = 1.0, high = 0.0;
			for (auto y = 0; y < 2000; y += 7) {
				for (auto x = 0; x < 2000; x += 7) {
					low = std::min(low, TintShare(x, y));
					high = std::max(high, TintShare(x, y));
				}
			}
			Expect(low == 0.0 && high == 1.0, "the share of a tint reaches both of its hues");
		}
		for (auto b = 0; b < BiomeCount; b++) {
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
		// Its own look, after the base's, its painted tiles over the meadow's ; what it does not paint (the villages), the meadow's ; its Racines
		// over the base's (the same look, its own colours)
		const auto heathLook = heath >= 0 ? over[static_cast<Kind>(heath)].drawn : BiomeCount;
		Expect(heath >= 0 && lookNames(over) == std::vector<std::string>{ "pinceaux", "racines", "marees", "marees", "forges", "heath" } && heathLook == BiomeCount + 5
			&& over.looks()[5].like == Biome::Meadow, "the heath drawn in its own look, after the base's, like a meadow");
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
			const auto same = atlas->frames(key, heathLook) == atlas->frames(key, static_cast<Look>(Biome::Meadow));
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
		Expect(over.structures().size() == baseStructures + 2 && over.structures().count("hall") > 0 && over.structures().at("hall").room == "hall"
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
					// (the biome of the climate in its land : a village lays its own around it, and the villages of a land may be its own)
					const auto a = plain.baseBiome(x, y);
					const auto b = lands.baseBiome(x, y);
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
			Expect(error("12 30 flat Levels/x.miniska").find("free, open, ruin, haunt or path") != std::string::npos, "a need unknown");
			// A ruin : its paving, radius, mark and stamps
			const auto ruin = ParseHookPlace("h", "40 50 ruin paving=ancient radius=4.2 mark=0,1 remain_arch@-1,-1 remain_column_True@2,-2", Region);
			Expect(ruin.ruin && ruin.ruin->paving == "ancient" && ruin.ruin->radius == 4.2 && ruin.ruin->mark == std::pair{ 0, 1 } && ruin.ruin->stamps.size() == 2
				&& ruin.ruin->stamps[1].first == "remain_column_True" && ruin.ruin->stamps[1].second == std::pair{ 2, -2 }, "a ruin read");
			Expect(error("40 50 ruin paving=marble radius=4 remain_arch@0,0").find("no paving marble") != std::string::npos, "a paving not drawn");
			Expect(error("40 50 ruin paving=ancient radius=4").find("a stamp at least") != std::string::npos, "a ruin without a stamp");
			Expect(error("40 50 ruin paving=ancient remain_arch@0,20").find("within") != std::string::npos, "a stamp too far");
			// A path : its paving, its width, its line from its block through its points
			const auto path = ParseHookPlace("h", "40 50 path paving=ancient width=2 60,70 90,72", Region);
			Expect(path.ruin && path.ruin->paving == "ancient" && path.ruin->width == 2. && path.ruin->stamps.empty() && path.ruin->path.size() == 3
				&& path.ruin->path[0] == std::pair{ 40, 50 } && path.ruin->path[2] == std::pair{ 90, 72 }, "a path read");
			Expect(error("40 50 path paving=ancient width=2").find("a point at least") != std::string::npos, "a path without a point");
			Expect(error("40 50 path paving=ancient width=2 400,10").find("a point") != std::string::npos, "a path out of the region");
			Expect(error("40 50 ruin paving=ancient radius=9 remain_arch@0,0").find("radius") != std::string::npos, "a plaza too wide");
			Expect(error("12 320 free Levels/x.miniska").find("in the region") != std::string::npos, "a block out of the region");
			Expect(error("12 30 free hello").find("no event") != std::string::npos, "no event");
		}
		{
			UseScriptHooks();
			auto hooks = MakeRegionHooks();
			Expect(hooks != nullptr && hooks->names() == std::vector<std::string>{ "cairns", "haunted", "miasm_heart", "remains", "ruins_forges", "ruins_pinceaux", "ruins_racines", "vents_forges" }, "the sample pack's hook of the regions, the base's");
			if (hooks != nullptr) {
				auto r = HookRegion{};
				r.rx = 30;
				r.ry = 31;
				r.seed = 7;
				r.land = "valley";
				r.kinds.assign(RegionChunks * RegionChunks, "meadow");
				Expect(hooks->place(r).empty(), "no cairn without heath");
				// The heart of the miasm of the Pinceaux : past their ford from the valley (its number 0), in the region of that block only
				r.fords = { "pinceaux 1 100 100 90 110", "racines 0 100 100 90 110" };
				// (Their ford 1 : their haunted house, deep in from it ; its door at its block, a structure with a door, what it gives)
				const auto house = hooks->place(r);
				Expect(house.size() == 1 && house[0].hook == "haunted" && house[0].need == "haunt" && house[0].x == 117 && house[0].y == 83 && house[0].ruin
					&& house[0].ruin->haunted && house[0].ruin->stroke == "demeure_pinceaux" && house[0].ruin->tint == 2 && house[0].ruin->tiles == "demeure" && !house[0].ruin->stamps.empty()
					&& house[0].ruin->stamps[0] == std::pair<std::string, std::pair<int, int>>{ "pinceaux_demeure", { -2, -5 } }, "no heart but past the ford 0 of the Pinceaux, their haunted house past their ford 1");
				for (const auto* wrong : { "5 5 haunt paving=- pinceaux_demeure@0,0", "5 5 haunt stroke=a,b paving=- pinceaux_demeure@0,0",
						 "5 5 haunt stroke=x tint=4 paving=- pinceaux_demeure@0,0", "5 5 haunt stroke=x tiles=../a paving=- pinceaux_demeure@0,0" }) {
					auto refused = false;
					try {
						ParseHookPlace("test", wrong, Region);
					} catch (const std::runtime_error&) {
						refused = true;
					}
					Expect(refused, std::string{ "a haunted house refused : " } + wrong);
				}
				const auto plain = ParseHookPlace("test", "5 5 haunt stroke=x paving=- pinceaux_demeure@0,0", Region);
				Expect(plain.ruin->tint == -1 && plain.ruin->tiles == "hantee", "a haunted house that teaches no tint, in the cave's tiles");
				r.fords = { "pinceaux 0 100 100 80 120" };
				const auto heart = hooks->place(r);
				Expect(heart.size() == 1 && heart[0].x == 105 && heart[0].y == 95 && heart[0].line == "Levels/miasm.miniska, place, $x, $y, $zone, pinceaux", "the heart past the ford");
				r.fords = { "pinceaux 0 1 1 13 13" };
				Expect(hooks->place(r).empty(), "its heart in the region before");
				r.fords.clear();
				r.kinds[10] = "heath";
				r.kinds[20] = "heath";
				const auto places = hooks->place(r);
				Expect(places.size() == 1 && places[0].x == 2 * Chunk + Chunk / 2 && places[0].y == Chunk + Chunk / 2 && places[0].need == "free"
					&& places[0].line == "Levels/sample/cairn.miniska, place, $x, $y, $zone", "a cairn in the first chunk of heath");
				// The base's remains of the Marées : ruins in about a third of their chunks, none elsewhere ; each read (Hooks.h)
				r.kinds.assign(RegionChunks * RegionChunks, "meadow_marees");
				const auto ruins = hooks->place(r);
				// (and the old roads between them : paths)
				const auto all = std::all_of(ruins.begin(), ruins.end(), [](const HookPlace& p) { return p.ruin && p.ruin->paving == "ancient" && (p.ruin->stamps.empty() != p.ruin->path.empty()); });
				const auto paths = std::count_if(ruins.begin(), ruins.end(), [](const HookPlace& p) { return p.ruin && !p.ruin->path.empty(); });
				const auto count = static_cast<long>(ruins.size()) - paths;
				Expect(count > 10 && count < 35 && paths > 3 && paths <= count && all, "the remains of the Marées : " + std::to_string(count) + " ruins, " + std::to_string(paths)
					+ " paths in a region of the land");
				// The base's ruins of the Racines : structures of the packs ([Structure root_ruin_*]) on their plazas, the roads between them
				r.kinds.assign(RegionChunks * RegionChunks, "meadow_racines");
				const auto racines = hooks->place(r);
				const auto structures = std::all_of(racines.begin(), racines.end(), [](const HookPlace& p) {
					return p.ruin && (p.ruin->path.size() > 0 || std::all_of(p.ruin->stamps.begin(), p.ruin->stamps.end(), [](const auto& s) {
						return s.first.rfind("root_ruin_", 0) == 0 && BiomeKinds().structures().count(s.first) > 0; }));
				});
				const auto standing = std::count_if(racines.begin(), racines.end(), [](const HookPlace& p) { return p.ruin && p.ruin->path.empty(); });
				Expect(standing > 6 && standing < 30 && structures, "the ruins of the Racines : " + std::to_string(standing) + " ruins of their structures in a region of the land");
				// The base's ruins of the Forges : the same, their structures [Structure forge_ruin_*]
				r.kinds.assign(RegionChunks * RegionChunks, "desert_forges");
				const auto forges = hooks->place(r);
				const auto theirs = std::all_of(forges.begin(), forges.end(), [](const HookPlace& p) {
					return p.ruin && (p.ruin->path.size() > 0 || std::all_of(p.ruin->stamps.begin(), p.ruin->stamps.end(), [](const auto& s) {
						return s.first.rfind("forge_ruin_", 0) == 0 && BiomeKinds().structures().count(s.first) > 0; }));
				});
				const auto standingForges = std::count_if(forges.begin(), forges.end(), [](const HookPlace& p) { return p.ruin && p.ruin->path.empty(); });
				Expect(standingForges > 4 && standingForges < 25 && theirs, "the ruins of the Forges : " + std::to_string(standingForges) + " ruins of their structures in a region of the land");
				// The fumaroles of the Forges : around the pit of the region (Region.pit), out of its reach ; none without a pit
				r.kinds.assign(RegionChunks * RegionChunks, "meadow");
				Expect(hooks->place(r).empty(), "no fumarole without a pit");
				r.pit = { 150, 160, 7 };
				const auto vents = hooks->place(r);
				const auto around = std::all_of(vents.begin(), vents.end(), [](const HookPlace& p) {
					const auto d = std::hypot(p.x - 150., p.y - 160.);
					return p.ruin && p.ruin->paving == "-" && p.ruin->stamps.size() == 1 && p.ruin->stamps[0].first == "forge_vent" && d >= 8. && d <= 12.;
				});
				Expect(vents.size() >= 2 && vents.size() <= 5 && around, "the fumaroles of the Forges : " + std::to_string(vents.size()) + " around the pit, out of it");
				r.pit.clear();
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
	// The capitals of the lands (biomes.ini city=, [City <name>]) : where, their plan drawn (build/tmp/city_<land>.png, 8 pixels a block)
	// The villages of a biome planned by its script (biomes.ini village=, Data/World/villages) without the world : "count" of them, their time,
	// their buildings, the faults ; the first drawn (build/tmp/village_<biome>.png, 8 px a block)
	int Villages(const std::string& biome, int count) {
		UseScriptPlans();
		const auto kind = BiomeKinds().find(biome);
		if (kind < 0) {
			std::printf("no biome %s\n", biome.c_str());
			return 1;
		}
		auto buildings = 0u;
		auto bare = 0;
		auto sizes = 0., widest = 0.;
		auto first = Village{};
		const auto start = std::chrono::steady_clock::now();
		for (auto i = 0; i < count; i++) {
			auto v = PlanVillage(VillageSite{ BiomeKinds()[static_cast<Kind>(kind)].village, 10000 + i * 144, 10000, 1000 + i, i == 0, static_cast<Kind>(kind), "" });
			buildings += static_cast<unsigned>(v.buildings.size());
			bare += v.buildings.empty() ? 1 : 0;
			// (Its farthest block from its middle, as the borders see a village ; world.village's verbs reach 32 blocks each way at most)
			auto size = 0.;
			for (const auto* set : { &v.footprint, &v.cells }) {
				for (const auto& [x, y] : *set) {
					size = std::max(size, std::hypot(x - v.center.first, y - v.center.second));
				}
			}
			sizes += size;
			widest = std::max(widest, size);
			if (i == 0) {
				first = std::move(v);
			}
		}
		const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
		auto failed = 0;
		for (const auto& error : VillageErrors()) {
			std::printf("FAILED : %s\n", error.c_str());
			failed++;
		}
		std::printf("%s (%s) : %d villages, %.2f ms each, %.1f buildings each, %d without any\n", biome.c_str(), VillageScript(BiomeKinds()[static_cast<Kind>(kind)].village).c_str(),
			count, ms / count, static_cast<double>(buildings) / count, bare);
		std::printf("    farthest block : %.1f on average, %.1f at most\n", sizes / count, widest);
		// (The first : . a road, # a building, d its door, * flowers, y a yard, ~ the pond, o its ring)
		constexpr auto R = 33, Px = 8;
		auto image = ska::png::RgbImage{ (2 * R + 1) * Px, (2 * R + 1) * Px };
		for (auto y = -R; y <= R; y++) {
			for (auto x = -R; x <= R; x++) {
				const auto b = Block{ first.center.first + x, first.center.second + y };
				auto colour = std::array<int, 3>{ 110, 170, 120 };
				if (first.road.count(b)) colour = { 215, 205, 180 };
				if (first.flowers.count(b)) colour = { 230, 120, 170 };
				if (first.yard.count(b)) colour = { 235, 215, 150 };
				if (first.pond.count(b)) colour = { 80, 140, 220 };
				if (first.pondRing.count(b)) colour = { 180, 180, 190 };
				for (const auto& bd : first.buildings) {
					if (bd.x0 <= b.first && b.first < bd.x0 + bd.w && bd.y0 <= b.second && b.second < bd.y0 + bd.h) {
						colour = b == Block{ bd.x0 + bd.door, bd.y0 + bd.doorRow } ? std::array<int, 3>{ 255, 255, 255 } : bd.kind == "center" ? std::array<int, 3>{ 200, 80, 80 } : std::array<int, 3>{ 120, 90, 160 };
					}
				}
				for (auto py = 0; py < Px; py++) {
					for (auto px = 0; px < Px; px++) {
						auto* p = image.at((x + R) * Px + px, (y + R) * Px + py);
						for (auto k = 0; k < 3; k++) {
							p[k] = static_cast<std::uint8_t>(x == 0 && y == 0 ? 0 : colour[static_cast<std::size_t>(k)]);
						}
					}
				}
			}
		}
		const auto out = "build/tmp/village_" + biome + ".png";
		ska::png::WriteFile(out, ska::png::EncodePng(image));
		std::printf("    %s\n", out.c_str());
		return failed == 0 && bare == 0 ? 0 : 1;
	}

	int Ports(std::int64_t seed, const std::string& landName, int count) {
		// The villages of a land (the Marées : their old ports, packs/marees/Data/World/villages/port.miniska) in the world as the game makes it : where,
		// what they hold, each drawn over its ground (Village.ground : the sea, the sand, the land) ; build/tmp/port_<n>.png
		UseScriptHooks();
		const auto folder = LabFolder(seed) + "/ports";
		std::filesystem::remove_all(folder);
		std::filesystem::create_directories(folder);
		auto writer = InfiniteWriter{ seed, folder, folder };
		writer.prepare();
		auto& world = writer.infinite();
		const auto* edges = writer.edges();
		auto land = -1;
		for (auto l = 0; l < worldgen::LandCount; l++) {
			land = worldgen::LandName(l) == landName ? l : land;
		}
		const auto middle = edges != nullptr && land >= 0 ? edges->middleOf(static_cast<borders::Land>(land)) : std::nullopt;
		if (!middle) {
			std::printf("no land %s in the world %lld\n", landName.c_str(), static_cast<long long>(seed));
			return 1;
		}
		const auto ci = FloorDiv(middle->first, VillageCell), cj = FloorDiv(middle->second, VillageCell);
		auto drawn = 0, seen = 0;
		for (auto r = 0; r <= 5; r++) {
			for (auto j = cj - r; j <= cj + r; j++) {
				for (auto i = ci - r; i <= ci + r; i++) {
					if (std::max(std::abs(i - ci), std::abs(j - cj)) != r) {
						continue;
					}
					const auto* cv = world.village(i, j);
					if (cv == nullptr || static_cast<int>(edges->landAt(cv->v.center.first, cv->v.center.second)) != land) {
						continue;
					}
					const auto& v = cv->v;
					seen++;
					const auto [vx, vy] = v.center;
					std::printf("%s at %d %d (w_%d_%d %d %d) : %s, %zu buildings, %zu pieces, %s\n", v.name.c_str(), vx, vy, vx / worldgen::Chunk, vy / worldgen::Chunk,
						vx % worldgen::Chunk, vy % worldgen::Chunk, v.city ? "the city" : VillageScript(v.script).c_str(), v.buildings.size(), v.pieces.size(),
						BiomeKinds()[v.biome].name.c_str());
					if (v.city || drawn >= count) {
						continue;
					}
					for (const auto& b : v.buildings) {
						const auto dx = b.x0 + b.door, dy = b.y0 + b.h;
						std::printf("    the door of %s %s : the block before it %d %d (w_%d_%d %d %d)\n", b.kind.c_str(), b.structure.c_str(), dx, dy, dx / worldgen::Chunk,
							dy / worldgen::Chunk, dx % worldgen::Chunk, dy % worldgen::Chunk);
					}
					// (. land ~ water = deep , sand ; the village : its roads, its yards, its buildings, their doors white, its pieces brown)
					constexpr auto R = 40, Px = 6;
					auto image = ska::png::RgbImage{ (2 * R + 1) * Px, (2 * R + 1) * Px };
					for (auto y = -R; y <= R; y++) {
						for (auto x = -R; x <= R; x++) {
							const auto b = Block{ vx + x, vy + y };
							const auto g = world.groundAt(b.first, b.second);
							auto colour = g == "deep" ? std::array<int, 3>{ 40, 80, 150 } : g == "water" ? std::array<int, 3>{ 90, 160, 220 } : g == "sand" ? std::array<int, 3>{ 230, 210, 150 } : std::array<int, 3>{ 110, 170, 120 };
							if (v.road.count(b)) colour = { 215, 205, 180 };
							if (v.yard.count(b)) colour = { 235, 215, 150 };
							for (const auto& bd : v.buildings) {
								if (bd.x0 <= b.first && b.first < bd.x0 + bd.w && bd.y0 <= b.second && b.second < bd.y0 + bd.h) {
									colour = b == Block{ bd.x0 + bd.door, bd.y0 + bd.doorRow } ? std::array<int, 3>{ 255, 255, 255 } : bd.kind == "center" ? std::array<int, 3>{ 200, 80, 80 } : std::array<int, 3>{ 230, 140, 70 };
								}
							}
							for (const auto& pc : v.pieces) {
								if (pc.x0 <= b.first && b.first < pc.x0 + 2 && pc.y0 <= b.second && b.second < pc.y0 + 2) {
									colour = { 120, 80, 50 };
								}
							}
							for (auto py = 0; py < Px; py++) {
								for (auto px = 0; px < Px; px++) {
									auto* p = image.at((x + R) * Px + px, (y + R) * Px + py);
									for (auto k = 0; k < 3; k++) {
										p[k] = static_cast<std::uint8_t>(x == 0 && y == 0 ? 0 : colour[static_cast<std::size_t>(k)]);
									}
								}
							}
						}
					}
					const auto out = "build/tmp/port_" + std::to_string(drawn) + ".png";
					ska::png::WriteFile(out, ska::png::EncodePng(image));
					std::printf("    %s\n", out.c_str());
					drawn++;
				}
			}
		}
		for (const auto& error : VillageErrors()) {
			std::printf("FAILED : %s\n", error.c_str());
			Failures++;
		}
		std::printf("%d villages of %s\n", seen, landName.c_str());
		return Failures == 0 && seen > 0 ? 0 : 1;
	}

	int Cities(std::int64_t seed) {
		// The world as the game makes it (its layout read by the scripts, its borders, its moats, its places : InfiniteWriter)
		UseScriptHooks();
		const auto folder = LabFolder(seed) + "/cities";
		std::filesystem::remove_all(folder);
		std::filesystem::create_directories(folder);
		auto writer = InfiniteWriter{ seed, folder, folder };
		writer.prepare();
		auto& world = writer.infinite();
		const auto* edges = writer.edges();
		if (edges == nullptr) {
			std::printf("no borders for the seed %lld : no lands, no capitals\n", static_cast<long long>(seed));
			return 1;
		}
		auto found = 0;
		for (auto land = 0; land < worldgen::LandCount; land++) {
			const auto middle = edges->middleOf(static_cast<borders::Land>(land));
			if (!middle) {
				continue;
			}
			const auto cell = world.capital(land);
			std::printf("%-9s middle %d %d : ", worldgen::LandName(land).c_str(), middle->first, middle->second);
			if (!cell) {
				std::printf("no capital (no village of a biome with city=)\n");
				continue;
			}
			const auto* v = world.village(cell->first, cell->second);
			if (v == nullptr || !v->v.city) {
				std::printf("the cell %d %d is no city\n", cell->first, cell->second);
				Failures++;
				continue;
			}
			found++;
			const auto& c = *v->v.city;
			auto kinds = std::map<std::string, int>{};
			for (const auto& b : c.buildings) {
				kinds[b.kind == "house" ? b.structure : b.kind + " " + b.structure]++;
			}
			const auto [gx, gy] = c.gate;
			std::printf("%s, the city %s %d x %d at %d %d, %zu buildings, %zu stairs, %zu pieces ; its gate %d %d (w_%d_%d %d %d)\n", v->v.name.c_str(), c.style.c_str(),
				c.width, c.height, c.x0, c.y0, c.buildings.size(), c.stairs.size(), c.pieces.size(), gx, gy, gx / worldgen::Chunk, gy / worldgen::Chunk,
				gx % worldgen::Chunk, gy % worldgen::Chunk);
			for (const auto& [name, n] : kinds) {
				std::printf("    %3d %s\n", n, name.c_str());
			}
			// (the doors of its centre, its shop, its temple : the block before them, where to warp)
			for (const auto& b : c.buildings) {
				if (b.kind != "house" || b.y0 == c.buildings.front().y0) {
					const auto dx = b.x0 + b.door, dy = b.y0 + b.h;
					std::printf("    the door of %s %s : %d %d (w_%d_%d %d %d)\n", b.kind.c_str(), b.structure.c_str(), dx, dy - 1, dx / worldgen::Chunk, dy / worldgen::Chunk,
						dx % worldgen::Chunk, dy % worldgen::Chunk);
				}
			}
			// Its plan : a colour a cell, darker down its terraces ; the buildings by their structure, their doors white
			constexpr auto Px = 8;
			auto image = ska::png::RgbImage{ c.width * Px, c.height * Px };
			for (auto y = 0; y < c.height; y++) {
				for (auto x = 0; x < c.width; x++) {
					const auto bx = c.x0 + x, by = c.y0 + y;
					auto colour = std::array<int, 3>{ 110, 170, 120 };
					switch (c.cell(bx, by)) {
					case CityCell::Street: colour = { 215, 205, 180 }; break;
					case CityCell::Plaza: colour = { 240, 230, 200 }; break;
					case CityCell::Stairs: colour = { 250, 160, 60 }; break;
					case CityCell::Wall: colour = { 120, 120, 130 }; break;
					case CityCell::Hedge: colour = { 40, 110, 60 }; break;
					case CityCell::Building: colour = { 90, 140, 200 }; break;
					default: break;
					}
					const auto shade = 0.7 + 0.1 * c.level(bx, by);
					for (auto j = 0; j < Px; j++) {
						for (auto i = 0; i < Px; i++) {
							auto* p = image.at(x * Px + i, y * Px + j);
							const auto line = i == 0 || j == 0;
							for (auto k = 0; k < 3; k++) {
								p[k] = static_cast<std::uint8_t>(std::clamp(static_cast<int>(colour[static_cast<std::size_t>(k)] * shade) - (line ? 20 : 0), 0, 255));
							}
						}
					}
				}
			}
			for (const auto& b : c.buildings) {
				const auto h = std::hash<std::string>{}(b.structure);
				const auto colour = std::array<int, 3>{ static_cast<int>(60 + h % 150), static_cast<int>(60 + (h / 150) % 150), static_cast<int>(60 + (h / 22500) % 150) };
				for (auto y = (b.y0 - c.y0) * Px + 1; y < (b.y0 - c.y0 + b.h) * Px - 1; y++) {
					for (auto x = (b.x0 - c.x0) * Px + 1; x < (b.x0 - c.x0 + b.w) * Px - 1; x++) {
						const auto door = x / Px == b.x0 - c.x0 + b.door && y / Px == b.y0 - c.y0 + b.h - 1;
						auto* p = image.at(x, y);
						for (auto k = 0; k < 3; k++) {
							p[k] = static_cast<std::uint8_t>(door ? 255 : colour[static_cast<std::size_t>(k)] - (b.kind == "center" ? 50 : 0));
						}
					}
				}
			}
			// (As text, with SAD_CITY_TEXT=1 : . a street, : a plaza, s a stair, = a face, h a hedge, # a building, d a door, , a garden ; its level
			// beside each row)
			if (std::getenv("SAD_CITY_TEXT") != nullptr) {
				auto doors = std::set<std::pair<int, int>>{};
				for (const auto& b : c.buildings) {
					doors.insert({ b.x0 + b.door, b.y0 + b.h - 1 });
				}
				for (auto y = c.y0; y < c.y0 + c.height; y++) {
					auto row = std::string{ "    " };
					for (auto x = c.x0; x < c.x0 + c.width; x++) {
						static const char letters[] = { ' ', ',', '.', ':', 's', '=', '#', 'h' };
						row += doors.count({ x, y }) > 0 ? 'd' : letters[static_cast<int>(c.cell(x, y))];
					}
					std::printf("%s %d\n", row.c_str(), c.level(c.x0, y));
				}
			}
			const auto out = "build/tmp/city_" + worldgen::LandName(land) + ".png";
			ska::png::WriteFile(out, ska::png::EncodePng(image));
			std::printf("    %s\n", out.c_str());
		}
		for (const auto& error : CityErrors()) {
			std::printf("FAILED : %s\n", error.c_str());
			Failures++;
		}
		if (found == 0) {
			std::printf("no city\n");
			Failures++;
		}
		return Failures == 0 ? 0 : 1;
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
	if (mode == "remains" && argc > 4) {
		auto errors = std::vector<std::string>{};
		packs::Use(errors);
		for (const auto& error : errors) {
			std::fprintf(stderr, "%s\n", error.c_str());
		}
		const auto rx0 = std::atoi(argv[3]), ry0 = std::atoi(argv[4]);
		return Remains(std::atoll(argv[2]), rx0, ry0, argc > 6 ? std::atoi(argv[5]) : rx0, argc > 6 ? std::atoi(argv[6]) : ry0);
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
	if (mode == "village" && argc > 2) {
		auto errors = std::vector<std::string>{};
		packs::Use(errors);
		return Villages(argv[2], argc > 3 ? std::atoi(argv[3]) : 50);
	}
	if (mode == "ports" && argc >= 3) {
		auto errors = std::vector<std::string>{};
		packs::Use(errors);
		for (const auto& error : errors) {
			std::fprintf(stderr, "%s\n", error.c_str());
		}
		UseBiomes("./Data/World/biomes.ini");
		return Ports(std::atoll(argv[2]), argc > 3 ? argv[3] : "marees", argc > 4 ? std::atoi(argv[4]) : 4);
	}
	if (mode == "city" && argc > 2) {
		auto errors = std::vector<std::string>{};
		packs::Use(errors);
		for (const auto& error : errors) {
			std::fprintf(stderr, "%s\n", error.c_str());
		}
		UseBiomes("./Data/World/biomes.ini");
		return Cities(std::atoll(argv[2]));
	}
	std::fprintf(stderr, "sad_biome_lab draw <seed> [blocks] [step] [out.png] [x y] | hooks <seed> [rx ry] | city <seed> | village <biome> [count] | ports <seed> [land] [count] | test\n");
	return 2;
}
