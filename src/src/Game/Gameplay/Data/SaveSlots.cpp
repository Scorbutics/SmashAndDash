#include "Game/__internalConfig/LoggerConfig.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <tuple>
#include <filesystem>
#include <fstream>
#include <random>
#include "SaveSlots.h"
#include "Game/Packs/Packs.h"
#include "SavePaths.h"
#include "Base/IO/Readers/IniReader.h"
#include "Base/IO/Assets.h"
#include "Game/Gameplay/World/Generation/Files.h"
#include "Game/Gameplay/World/Generation/Climate.h"
#include "Game/Gameplay/World/Generation/Biomes.h"
#include "Game/Gameplay/World/Hooks/ScriptHooks.h"
#include "LandNames.h"
#include "Tomes.h"
#include "../World/Chunks/ChunkGrid.h"
#include "../World/MapNames.h"

namespace {
	namespace fs = std::filesystem;
	// The files of a folder of the game (its data : ska::Assets, the package of an Android app) copied into a folder written
	void CopyFromAssets(const std::string& from, const fs::path& to) {
		fs::create_directories(to);
		for (const auto& name : ska::Assets::list(from)) {
			if (const auto file = ska::Assets::read(from + "/" + name)) {
				auto out = std::ofstream{ to / name, std::ios::binary };
				out << *file;
			} else {
				CopyFromAssets(from + "/" + name, to / name);
			}
		}
	}
	struct SaveSlotsLog {};

	std::string Trainer(const std::string& name) {
		return SaveDirectory() + name + "/trainer.ini";
	}

	// Where a map of the world is outdoors : a chunk (w_<cx>_<cy>) itself, a room (w_room_<x>_<y>, its door at that block of the world)
	// the block below its door, another map (a dungeon) the start
	std::tuple<std::string, int, int> Outdoors(const std::string& map, const worldgen::Start& start) {
		if (const auto door = mapnames::RoomDoor(map)) {
			const auto [a, b] = *door;
			const auto cx = a >= 0 ? a / worldgen::Chunk : (a - worldgen::Chunk + 1) / worldgen::Chunk;
			const auto cy = b >= 0 ? b / worldgen::Chunk : (b - worldgen::Chunk + 1) / worldgen::Chunk;
			return { mapnames::Chunk(cx, cy), a - cx * worldgen::Chunk, b - cy * worldgen::Chunk + 1 };
		}
		if (chunks::Parse(map)) {
			return { map, 0, 0 };
		}
		return { start.map, start.x, start.y };
	}
}

std::vector<SaveSlots::Slot> SaveSlots::List() {
	auto out = std::vector<Slot>{};
	const auto directory = fs::path{ SaveDirectory() };
	auto error = std::error_code{};
	for (const auto& entry : fs::directory_iterator{ directory, error }) {
		const auto name = entry.path().filename().string();
		const auto trainer = entry.path() / "trainer.ini";
		if (!entry.is_directory() || name == "new_game" || !fs::exists(trainer)) {
			continue;
		}
		auto reader = ska::IniReader{ trainer.string() };
		const auto toGenerate = reader.exists("World generate") && reader.get<bool>("World generate");
		const auto map = !toGenerate && reader.exists("Trainer start_map_name") ? reader.get<std::string>("Trainer start_map_name") : std::string{};
		const auto played = fs::last_write_time(trainer, error).time_since_epoch().count();
		auto missing = std::string{};
		for (const auto& id : packs::Missing(reader.exists("World packs") ? reader.get<std::string>("World packs") : std::string{}, packs::InPlay())) {
			missing += (missing.empty() ? "" : ", ") + id;
		}
		out.push_back(Slot{ name, map, static_cast<long long>(played), missing });
	}
	std::sort(out.begin(), out.end(), [](const Slot& a, const Slot& b) {
		return a.played != b.played ? a.played > b.played : a.name < b.name;
	});
	return out;
}

bool SaveSlots::Exists(const std::string& name) {
	return fs::exists(Trainer(name));
}

bool SaveSlots::Remove(const std::string& name) {
	if (name.empty() || name == "new_game" || fs::path{ name }.filename() != name || !Exists(name)) {
		return false;
	}
	auto error = std::error_code{};
	// First what makes it a save : one erased in part is not listed
	fs::remove(Trainer(name), error);
	if (!error) {
		fs::remove_all(SaveDirectory() + name, error);
	}
	if (error) {
		SLOG_STATIC(ska::LogLevel::Error, SaveSlotsLog) << "Savegame : " << name << " cannot be removed : " << error.message();
		return false;
	}
	SLOG_STATIC(ska::LogLevel::Info, SaveSlotsLog) << "Savegame : " << name << " removed";
	return true;
}

std::string SaveSlots::NewName() {
	for (auto i = 1;; i++) {
		const auto name = "partie" + std::to_string(i);
		if (!fs::exists(SaveDirectory() + name)) {
			return name;
		}
	}
}

std::int64_t SaveSlots::NewSeed() {
	const auto* seed = std::getenv("SAD_WORLD_SEED");
	if (seed != nullptr && *seed != '\0') {
		return std::atoll(seed);
	}
	auto device = std::random_device{};
	return std::uniform_int_distribution<std::int64_t>{ 1, 999999 }(device);
}

void SaveSlots::Create(const std::string& name, std::int64_t seed) {
	const auto save = fs::path{ SaveDirectory() + name };
	CopyFromAssets("./Data/Saves/new_game", save);
	auto reader = ska::IniReader{ Trainer(name) };
	reader.set("World generate", true);
	reader.set("World seed", static_cast<long long>(seed));
	// (Its packs : those installed, of the lands only those its seed picks, in secret : the Tomes)
	const auto picked = packs::Pick(packs::Installed(), seed, worldgen::LandsPerWorld());
	reader.set("World packs", packs::Chosen(packs::Installed(), picked));
	reader.save(Trainer(name));
	SLOG_STATIC(ska::LogLevel::Info, SaveSlotsLog) << "Savegame : new game " << name << " (world of seed " << seed << ")";
}

std::optional<std::int64_t> SaveSlots::WorldToGenerate(const std::string& name) {
	if (!Exists(name)) {
		return std::nullopt;
	}
	auto reader = ska::IniReader{ Trainer(name) };
	const auto toGenerate = reader.exists("World generate") && reader.get<bool>("World generate");
	// A world that is not there anymore (ex : left out of the web package) : generated again
	const auto directory = reader.exists("World directory") ? reader.get<std::string>("World directory") : std::string{};
	const auto map = reader.exists("Trainer start_map_name") ? reader.get<std::string>("Trainer start_map_name") : std::string{};
	const auto lost = !toGenerate && !directory.empty() && !fs::exists(directory + map + "/" + map + ".ini");
	// A world generated by an older game (worldgen::WorldVersion) : generated again, from its seed
	const auto version = reader.exists("World version") ? reader.get<int>("World version") : 1;
	const auto outdated = !toGenerate && !lost && reader.exists("World seed") && version < worldgen::WorldVersion;
	if (!toGenerate && !lost && !outdated) {
		return std::nullopt;
	}
	if (outdated) {
		SLOG_STATIC(ska::LogLevel::Info, SaveSlotsLog) << "Savegame : the world of " << name << " is of the version " << version
			<< " (the game makes " << worldgen::WorldVersion << ") : generated again";
	}
	if (reader.exists("World seed")) {
		return std::atoll(reader.get<std::string>("World seed").c_str());
	}
	// The saves made before the worlds were generated by the game : their world was ./Data/Worlds/seed<N>/
	const auto at = directory.rfind("seed");
	if (lost && at != std::string::npos) {
		const auto seed = std::atoll(directory.c_str() + at + 4);
		if (seed > 0) {
			return seed;
		}
	}
	return std::nullopt;
}

std::vector<std::string> SaveSlots::MissingPacks(const std::string& name) {
	if (!Exists(name)) {
		return {};
	}
	auto reader = ska::IniReader{ Trainer(name) };
	return packs::Missing(reader.exists("World packs") ? reader.get<std::string>("World packs") : std::string{}, packs::InPlay());
}

bool SaveSlots::TurnIfAsked(const std::string& name) {
	if (!tomes::Asked(name)) {
		return false;
	}
	auto next = tomes::Next{};
	next.seed = NewSeed();
	// (The worlds before : the one left first)
	auto recent = tomes::Played(name);
	{
		const auto reader = ska::IniReader{ Trainer(name) };
		auto ids = std::vector<std::string>{};
		auto in = std::istringstream{ reader.exists("World packs") ? reader.get<std::string>("World packs") : std::string{} };
		for (auto id = std::string{}; std::getline(in, id, ',');) {
			ids.push_back(id);
		}
		recent.insert(recent.begin(), ids);
	}
	const auto picked = packs::Pick(packs::Installed(), next.seed, worldgen::LandsPerWorld(), recent);
	next.packs = packs::Chosen(packs::Installed(), picked);
	auto error = std::string{};
	if (!tomes::Turn(name, next, error)) {
		SLOG_STATIC(ska::LogLevel::Error, SaveSlotsLog) << "Savegame : the page of " << name << " cannot be turned : " << error;
		return false;
	}
	SLOG_STATIC(ska::LogLevel::Info, SaveSlotsLog) << "Savegame : " << name << " : the page turned, Tome " << tomes::Number(name) << " (world of seed " << next.seed << ", packs " << next.packs << ")";
	return true;
}

void SaveSlots::UseLands(const std::string& name) {
	TurnIfAsked(name);
	auto keys = std::vector<std::string>{};
	if (Exists(name)) {
		auto reader = ska::IniReader{ Trainer(name) };
		// The packs of its world laid, the land packs it was not made with apart (packs::Apart : a land pack installed since waits for the
		// next world), its biomes read again
		const auto apart = packs::Apart(packs::Installed(), reader.exists("World packs") ? reader.get<std::string>("World packs") : std::string{});
		if (apart != packs::Away()) {
			auto errors = std::vector<std::string>{};
			packs::UseWorld(apart, errors);
			worldgen::UseBiomes("./Data/World/biomes.ini");
			for (const auto& id : apart) {
				SLOG_STATIC(ska::LogLevel::Info, SaveSlotsLog) << "Savegame : " << name << " : the pack " << id << " is not of its world";
			}
			for (const auto& error : errors) {
				SLOG_STATIC(ska::LogLevel::Error, SaveSlotsLog) << "Savegame : " << name << " : " << error;
			}
		}
		auto words = std::istringstream{ reader.exists("World lands") ? reader.get<std::string>("World lands") : std::string{} };
		for (auto key = std::string{}; words >> key;) {
			keys.push_back(key);
		}
	}
	worldgen::UseWorldLands(keys, Exists(name) ? WorldPath(name) : std::string{});
}

std::string SaveSlots::WorldPath(const std::string& name) {
	return SaveDirectory() + name + "/World/";
}

void SaveSlots::WorldGenerated(const std::string& name, std::int64_t seed, const worldgen::Start& start) {
	auto reader = ska::IniReader{ Trainer(name) };
	reader.set("World seed", static_cast<long long>(seed));
	const auto fresh = reader.exists("World generate") && reader.get<bool>("World generate");
	// A finite world before (WorldVersion 10 and older) : the infinite world is another world, the trainer at its start
	const auto before = reader.exists("World version") ? reader.get<int>("World version") : 1;
	const auto other = before < worldgen::InfiniteWorldVersion;
	reader.set("World directory", WorldPath(name));
	reader.set("World generate", false);
	reader.set("World version", worldgen::WorldVersion);
	// (The world is made with the lands in play, numbered so : SaveSlots::UseLands)
	reader.set("World lands", landnames::Join(worldgen::LandOrder()));
	// (The world is made with the packs in play : the wild creatures they add in it)
	reader.set("World packs", packs::Record(packs::InPlay(), reader.exists("World packs") ? reader.get<std::string>("World packs") : std::string{}));
	// The village where the game starts (its block of the world) : the wild chromis are stronger far from it
	const auto chunk = start.map.size() > 2 ? start.map.substr(2) : std::string{};
	const auto separator = chunk.find('_');
	if (separator != std::string::npos) {
		reader.set("World town_x", std::atoi(chunk.substr(0, separator).c_str()) * worldgen::Chunk + start.x);
		reader.set("World town_y", std::atoi(chunk.substr(separator + 1).c_str()) * worldgen::Chunk + start.y - 1);
	}
	// The entities of the chunks were of the world before
	std::remove((SaveDirectory() + name + "/Chunks.txt").c_str());
	if (fresh || other) { // a world generated again (the same seed, the same world) : the trainer stays where it was
		reader.set("Trainer start_map_name", start.spawnMap.empty() ? start.map : start.spawnMap);
		reader.set("Trainer start_posx", start.spawnMap.empty() ? start.x : start.spawnX);
		reader.set("Trainer start_posy", start.spawnMap.empty() ? start.y : start.spawnY);
	} else {
		// ... but a room (a dungeon) is written with its region, as the player comes near it : not yet there. In front of the door of
		// its room (where leaving it puts the player : the chunk outdoors is written as it is entered), else at the start
		const auto map = reader.exists("Trainer start_map_name") ? reader.get<std::string>("Trainer start_map_name") : std::string{};
		const auto [where, x, y] = Outdoors(map, start);
		if (!map.empty() && !fs::exists(WorldPath(name) + map + "/" + map + ".ini") && where != map) {
			SLOG_STATIC(ska::LogLevel::Info, SaveSlotsLog) << "Savegame : " << map << " is not written yet in the world generated again : the trainer at " << where << " " << x << " " << y;
			reader.set("Trainer start_map_name", where);
			reader.set("Trainer start_posx", x);
			reader.set("Trainer start_posy", y);
		}
	}
	reader.save(Trainer(name));
}
