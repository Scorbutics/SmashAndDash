// The web worker of the infinite world (world_worker.js, src/CMakeLists.txt) : it writes the chunks of the world away from
// the game (the web has no thread : a new region takes seconds to plan). A module of its own, with no engine : the page
// sends it the data of the generator once (setupWorld), then a chunk to write at a time (writeChunk) ; it writes it in
// its own memory and sends its files back (ChunkGenerator.cpp), the files of the rooms of its region with the first one.
#include <emscripten/emscripten.h>
#include <filesystem>
#include <memory>
#include <sstream>
#include "../Chunks/FileBundle.h"
#include "../Generation/InfiniteFiles.h"
#include "../Hooks/ScriptHooks.h"
#include "Service/ScriptNameBuilder.h"

namespace {
	constexpr const char* Folder = "/world/";
	std::unique_ptr<worldgen::InfiniteWriter> Writer;

	void Respond(const chunks::FileBundle& files) {
		auto reply = chunks::PackBundle(files);
		emscripten_worker_respond(reinterpret_cast<char*>(reply.data()), static_cast<int>(reply.size()));
	}

	chunks::FileBundle Error(const std::string& text) {
		return { { "error", std::vector<std::uint8_t>(text.begin(), text.end()) } };
	}
}

// The data of the generator : "world" (its seed, a line, then the folder of the world as the maps name it) and the files
// of Resources, Data/Dungeons, Data/World/spawns.txt, biomes.ini, the hooks Data/World/regions, the Etudes (Data/World/etudes, the math of the
// standard library std/std.math.miniska), the lands, their layout, factions, moats and peaks (chunks::WorkerSetup : the list) (read from "./Data/World/biomes.ini" : the folder of the worker is "/") (their paths from the game : "Resources/Worldgen/tiles.png"...)
extern "C" EMSCRIPTEN_KEEPALIVE void setupWorld(char* data, int size) {
	try {
		auto files = chunks::UnpackBundle(reinterpret_cast<const std::uint8_t*>(data), static_cast<std::size_t>(size));
		auto seed = std::int64_t{ 0 };
		auto worldPath = std::string{};
		auto resources = chunks::FileBundle{};
		for (auto& [path, bytes] : files) {
			if (path == "world") {
				auto in = std::istringstream{ std::string(bytes.begin(), bytes.end()) };
				in >> seed;
				in.ignore();
				std::getline(in, worldPath);
			} else {
				resources.emplace_back(path, std::move(bytes));
			}
		}
		chunks::WriteBundle(resources, "/");
		// (The standard library of the scripts of the generator : sent by the page, written in /std)
		ska::ScriptNameStandardLibraryPath() = "/std";
		worldgen::UseScriptHooks();
		Writer = std::make_unique<worldgen::InfiniteWriter>(seed, Folder, worldPath, worldgen::Resources{ "/Resources", "/Data/Dungeons", "/Data/World/spawns.txt" });
		Writer->prepare();
		std::filesystem::remove_all(Folder);
		Respond({});
	} catch (const std::exception& e) {
		Respond(Error(e.what()));
	}
}

// A new world (the loading screen of a new game, chunks::WorldGeneration) : the data of the generator as setupWorld ; its steps
// (worldgen::InfiniteWorldWriter), a word after each ("step" : "<progress>\n<what the next does>", answered provisionally), then all its
// files and "start" ("<map> <x> <y> <spawn map, - : none> <x> <y>")
extern "C" EMSCRIPTEN_KEEPALIVE void generateWorld(char* data, int size) {
	try {
		auto files = chunks::UnpackBundle(reinterpret_cast<const std::uint8_t*>(data), static_cast<std::size_t>(size));
		auto seed = std::int64_t{ 0 };
		auto worldPath = std::string{};
		auto resources = chunks::FileBundle{};
		for (auto& [path, bytes] : files) {
			if (path == "world") {
				auto in = std::istringstream{ std::string(bytes.begin(), bytes.end()) };
				in >> seed;
				in.ignore();
				std::getline(in, worldPath);
			} else {
				resources.emplace_back(path, std::move(bytes));
			}
		}
		chunks::WriteBundle(resources, "/");
		// (The standard library of the scripts of the generator : sent by the page, written in /std)
		ska::ScriptNameStandardLibraryPath() = "/std";
		worldgen::UseScriptHooks();
		auto writer = worldgen::InfiniteWorldWriter{ seed, Folder, worldPath, worldgen::Resources{ "/Resources", "/Data/Dungeons", "/Data/World/spawns.txt" } };
		while (writer.step()) {
			const auto step = std::to_string(writer.progress()) + "\n" + writer.stage();
			auto reply = chunks::PackBundle({ { "step", std::vector<std::uint8_t>(step.begin(), step.end()) } });
			emscripten_worker_respond_provisionally(reinterpret_cast<char*>(reply.data()), static_cast<int>(reply.size()));
		}
		auto world = chunks::ReadBundle(Folder);
		const auto& s = writer.start();
		const auto start = s.map + " " + std::to_string(s.x) + " " + std::to_string(s.y) + " " + (s.spawnMap.empty() ? std::string{ "-" } : s.spawnMap) + " "
			+ std::to_string(s.spawnX) + " " + std::to_string(s.spawnY);
		world.emplace_back("start", std::vector<std::uint8_t>(start.begin(), start.end()));
		std::filesystem::remove_all(Folder);
		Respond(world);
	} catch (const std::exception& e) {
		Respond(Error(e.what()));
	}
}

// A chunk ("<cx> <cy>") : its files (from the folder of the world), the rooms of its region with the first chunk of it
extern "C" EMSCRIPTEN_KEEPALIVE void writeChunk(char* data, int size) {
	try {
		if (Writer == nullptr) {
			throw std::runtime_error{ "the world worker is not set up" };
		}
		auto in = std::istringstream{ std::string(data, static_cast<std::size_t>(size)) };
		auto cx = 0;
		auto cy = 0;
		in >> cx >> cy;
		Writer->write(cx, cy);
		const auto files = chunks::ReadBundle(Folder);
		// Sent : the memory of the worker keeps nothing of them
		for (const auto& entry : std::filesystem::directory_iterator{ Folder }) {
			std::filesystem::remove_all(entry.path());
		}
		Respond(files);
	} catch (const std::exception& e) {
		Respond(Error(e.what()));
	}
}
