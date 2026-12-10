// tools/frozen-lab : is the past of a world frozen ? The regions a save has written must never change, whatever packs are installed
// after them (the design "lands as packs" : the world grows ring by ring, what is written stays). Without the game :
//   write <folder> <seed> <dx,dy>...   the regions so many regions from the region of the start written (the chunks, as the game writes
//                                      them : InfiniteWriter), with the packs of SAD_PACKS ; a folder that has a world goes on with it
//   record <folder>                    each file of the world now, its hash, and the regions written : <folder>/frozen.txt
//   again <folder> <out>               the regions recorded written again in <out>, from the plan of the save (borders.txt) and the packs
//                                      of now : each file recorded the same on disk, and the same written again ; what differs, by region
// The order of the lands of the world kept beside it as a save keeps it (<folder>/lands.txt, its [World] lands : SaveSlots::UseLands) : a
// land a pack adds numbered after them
#include "Game/Packs/Packs.h"
#include "Game/Gameplay/World/Hooks/ScriptHooks.h"
#include "Game/Gameplay/World/Generation/Biomes.h"
#include "Game/Gameplay/World/Generation/InfiniteFiles.h"
#include "Game/Gameplay/World/Generation/Region.h"
#include "Game/Gameplay/World/Borders/Borders.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {
	constexpr const char* Record = "frozen.txt";
	// (The regions written, beside the files : a run that goes on adds its own)
	constexpr const char* Written = "frozen-regions.txt";
	// (The order of its lands, as the save's [World] lands)
	constexpr const char* Order = "lands.txt";

	// The lands numbered as the world numbers them (its order kept), then that order written again (the lands added after them)
	void UseOrder(const fs::path& folder) {
		auto keys = std::vector<std::string>{};
		auto in = std::ifstream{ folder / Order };
		for (auto key = std::string{}; in >> key;) {
			keys.push_back(key);
		}
		worldgen::UseWorldLands(keys, folder.string());
	}

	void KeepOrder(const fs::path& folder) {
		auto out = std::ofstream{ folder / Order };
		for (const auto& key : worldgen::LandOrder()) {
			out << key << "\n";
		}
	}

	std::uint64_t Hash(const fs::path& path) {
		auto in = std::ifstream{ path, std::ios::binary };
		auto h = std::uint64_t{ 1469598103934665603ULL };
		char buffer[1 << 16];
		while (in) {
			in.read(buffer, sizeof buffer);
			for (auto i = std::streamsize{ 0 }; i < in.gcount(); i++) {
				h = (h ^ static_cast<unsigned char>(buffer[i])) * 1099511628211ULL;
			}
		}
		return h;
	}

	// The plan of the world, a journal : what it held before its outer rings (they are added as the world is played, a ring once one of its
	// chunks is written never changes : the regions say it)
	std::uint64_t PlanHash(const fs::path& path) {
		auto in = std::ifstream{ path };
		auto plan = borders::Load(in);
		if (!plan) {
			return Hash(path);
		}
		plan->rings.clear();
		plan->crossings.erase(std::remove_if(plan->crossings.begin(), plan->crossings.end(), [](const borders::Crossing& c) { return borders::RingOfLine(c.line) >= 0; }),
			plan->crossings.end());
		auto text = std::ostringstream{};
		borders::Save(*plan, text);
		auto h = std::uint64_t{ 1469598103934665603ULL };
		for (const auto c : text.str()) {
			h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
		}
		return h;
	}

	// The files of a world : their path in it, their hash (the records of the lab left out)
	std::map<std::string, std::uint64_t> Files(const fs::path& folder) {
		auto out = std::map<std::string, std::uint64_t>{};
		for (const auto& e : fs::recursive_directory_iterator{ folder }) {
			if (!e.is_regular_file()) {
				continue;
			}
			const auto name = fs::relative(e.path(), folder).generic_string();
			if (name == Record || name == Written || name == Order) {
				continue;
			}
			out[name] = name == borders::File ? PlanHash(e.path()) : Hash(e.path());
		}
		return out;
	}

	// The region of a file : the chunk of its folder (w_<cx>_<cy>) or of its chipset (Chipsets/chipset_w_<cx>_<cy>.png...), else "the
	// rest" (the rooms, the dungeons, the landmarks, the files of the world)
	std::string RegionOfFile(const std::string& name) {
		auto cx = 0, cy = 0;
		char rest = 0;
		const auto top = name.substr(0, name.find('/'));
		const auto chipset = std::sscanf(name.c_str(), "Chipsets/chipset_w_%d_%d.%c", &cx, &cy, &rest) == 3;
		if (chipset || std::sscanf(top.c_str(), "w_%d_%d%c", &cx, &cy, &rest) == 2) {
			const auto r = worldgen::RegionOf(cx * worldgen::Chunk, cy * worldgen::Chunk);
			return "region " + std::to_string(r.first) + " " + std::to_string(r.second);
		}
		return "the rest (rooms, dungeons, landmarks)";
	}

	std::vector<worldgen::Cell2> ReadRegions(const fs::path& folder) {
		auto out = std::vector<worldgen::Cell2>{};
		auto in = std::ifstream{ folder / Written };
		for (int x = 0, y = 0; in >> x >> y;) {
			out.emplace_back(x, y);
		}
		return out;
	}

	// The regions written by a writer (its 64 chunks each)
	void WriteRegions(worldgen::InfiniteWriter& writer, const std::vector<worldgen::Cell2>& regions) {
		for (const auto& [rx, ry] : regions) {
			const auto t0 = std::chrono::steady_clock::now();
			for (auto y = 0; y < worldgen::RegionChunks; y++) {
				for (auto x = 0; x < worldgen::RegionChunks; x++) {
					const auto cx = rx * worldgen::RegionChunks + x, cy = ry * worldgen::RegionChunks + y;
					if (!writer.written(cx, cy)) {
						writer.write(cx, cy);
					}
				}
			}
			std::printf("region %d %d written (%lld ms)\n", rx, ry, static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()));
			std::fflush(stdout);
		}
	}

	int Write(const fs::path& folder, const std::int64_t seed, const std::vector<std::string>& offsets) {
		fs::create_directories(folder);
		UseOrder(folder);
		KeepOrder(folder);
		auto writer = worldgen::InfiniteWriter{ seed, folder.string() + "/", folder.string() + "/" };
		writer.prepare();
		const auto start = writer.start();
		auto cx = 0, cy = 0;
		std::sscanf(start.map.c_str(), "w_%d_%d", &cx, &cy);
		const auto home = worldgen::RegionOf(cx * worldgen::Chunk, cy * worldgen::Chunk);
		auto regions = std::vector<worldgen::Cell2>{};
		for (const auto& o : offsets) {
			auto dx = 0, dy = 0;
			if (std::sscanf(o.c_str(), "%d,%d", &dx, &dy) != 2) {
				std::fprintf(stderr, "not a region : %s (dx,dy from the region of the start)\n", o.c_str());
				return 2;
			}
			regions.emplace_back(home.first + dx, home.second + dy);
		}
		WriteRegions(writer, regions);
		auto out = std::ofstream{ folder / Written, std::ios::app };
		for (const auto& [rx, ry] : regions) {
			out << rx << " " << ry << "\n";
		}
		return 0;
	}

	int Remember(const fs::path& folder) {
		auto out = std::ofstream{ folder / Record };
		const auto files = Files(folder);
		for (const auto& [name, hash] : files) {
			out << hash << " " << name << "\n";
		}
		std::printf("recorded : %zu files\n", files.size());
		return 0;
	}

	int Again(const fs::path& folder, const fs::path& again) {
		auto recorded = std::map<std::string, std::uint64_t>{};
		{
			auto in = std::ifstream{ folder / Record };
			std::uint64_t hash = 0;
			for (std::string name; in >> hash && std::getline(in >> std::ws, name);) {
				recorded[name] = hash;
			}
		}
		if (recorded.empty()) {
			std::fprintf(stderr, "nothing recorded in %s (record first)\n", folder.string().c_str());
			return 2;
		}
		const auto seed = worldgen::InfiniteSeed(folder.string() + "/");
		if (!seed) {
			std::fprintf(stderr, "no world in %s\n", folder.string().c_str());
			return 2;
		}
		// Written again from the plan of the save, with the packs of now (its lands numbered as it numbers them)
		UseOrder(folder);
		fs::remove_all(again);
		fs::create_directories(again);
		if (fs::exists(folder / borders::File)) {
			fs::copy_file(folder / borders::File, again / borders::File);
		}
		{
			// (Its files name the world by its path, the save's : the same path written in them)
			auto writer = worldgen::InfiniteWriter{ *seed, again.string() + "/", folder.string() + "/" };
			writer.prepare();
			writer.start();
			auto regions = std::vector<worldgen::Cell2>{};
			auto seen = std::set<worldgen::Cell2>{};
			for (const auto& r : ReadRegions(folder)) {
				if (seen.insert(r).second) {
					regions.push_back(r);
				}
			}
			WriteRegions(writer, regions);
		}
		const auto now = Files(folder);
		const auto made = Files(again);
		// By region : the files changed on disk, those written otherwise now, those not written again
		struct Count {
			int files = 0, changed = 0, differ = 0, missing = 0;
			std::vector<std::string> first;
		};
		auto by = std::map<std::string, Count>{};
		for (const auto& [name, hash] : recorded) {
			auto& c = by[RegionOfFile(name)];
			c.files++;
			const auto disk = now.find(name);
			const auto redo = made.find(name);
			const auto note = [&c, &name](const char* what) {
				if (c.first.size() < 8) {
					c.first.push_back(std::string{ what } + " " + name);
				}
			};
			if (disk == now.end() || disk->second != hash) {
				c.changed++;
				note("changed on disk :");
			}
			if (redo == made.end()) {
				c.missing++;
				note("not written again :");
			} else if (redo->second != hash) {
				c.differ++;
				note("written otherwise :");
			}
		}
		// (SAD_FROZEN_KEPT : a pack taken away, its lands blank from now : only the files on disk count, what would be written again differs)
		const auto kept = std::getenv("SAD_FROZEN_KEPT") != nullptr;
		auto wrong = 0;
		for (const auto& [region, c] : by) {
			const auto bad = kept ? c.changed : c.changed + c.differ + c.missing;
			wrong += bad;
			std::printf("%s %s : %d files, %d changed on disk, %d written otherwise, %d not written again\n", bad == 0 ? "ok   " : "MOVED", region.c_str(), c.files, c.changed, c.differ, c.missing);
			for (const auto& f : c.first) {
				std::printf("        %s\n", f.c_str());
			}
		}
		std::printf("%s : %d files moved of %zu recorded\n", wrong == 0 ? "frozen" : "NOT FROZEN", wrong, recorded.size());
		return wrong == 0 ? 0 : 1;
	}
}

int main(int argc, char** argv) {
	const auto mode = std::string{ argc > 1 ? argv[1] : "" };
	// (The packs laid over the data as the game lays them, its hooks, its biomes : from the folder of the game)
	auto errors = std::vector<std::string>{};
	packs::Use(errors);
	for (const auto& error : errors) {
		std::fprintf(stderr, "%s\n", error.c_str());
	}
	worldgen::UseScriptHooks();
	worldgen::UseBiomes("./Data/World/biomes.ini");
	if (mode == "write" && argc >= 5) {
		return Write(argv[2], std::atoll(argv[3]), std::vector<std::string>(argv + 4, argv + argc));
	}
	if (mode == "record" && argc == 3) {
		return Remember(argv[2]);
	}
	if (mode == "again" && argc == 4) {
		return Again(argv[2], argv[3]);
	}
	std::fprintf(stderr, "sad_frozen_lab write <folder> <seed> <dx,dy>... | record <folder> | again <folder> <out>\n");
	return 2;
}
