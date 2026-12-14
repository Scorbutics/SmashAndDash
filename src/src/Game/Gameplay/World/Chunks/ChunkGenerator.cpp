#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>
#include "ChunkGenerator.h"
#include "../Generation/InfiniteFiles.h"
#include "../Generation/Stop.h"
#include "../Borders/Borders.h"
#include "Base/IO/Assets.h"
#ifdef __EMSCRIPTEN__
#include <filesystem>
#endif

#ifdef __EMSCRIPTEN__
namespace {
	// The data of the generator, from the files of the game (InfiniteWriter::prepare reads them), as ska::Assets reads them : from the
	// packs that have them, a folder what all of them hold
	void AddFiles(chunks::FileBundle& files, const std::string& path) {
		if (ska::Assets::exists(path)) {
			const auto file = ska::Assets::read(path).value_or(std::string{});
			files.emplace_back(std::filesystem::path{ path }.lexically_normal().generic_string(), std::vector<std::uint8_t>(file.begin(), file.end()));
			return;
		}
		for (const auto& name : ska::Assets::list(path)) {
			AddFiles(files, path + "/" + name);
		}
	}
}

chunks::FileBundle chunks::WorkerSetup(const std::int64_t seed, const std::string& worldPath) {
	auto files = FileBundle{};
	const auto world = std::to_string(seed) + "\n" + worldPath;
	files.emplace_back("world", std::vector<std::uint8_t>(world.begin(), world.end()));
	for (const auto* path : { "Resources/Worldgen/shapes.txt", "Resources/Worldgen/tiles.txt", "Resources/Worldgen/tiles.png",
		"Resources/Worldgen/painted.png", "Resources/Worldgen/painted.txt", "Resources/Worldgen/masks.png", "Resources/Worldgen/masks.txt", "Resources/Worldgen/rooms", "Resources/Worldgen/looks", "Resources/Worldgen/structures", "Resources/Chipsets/corr.png",
		"Resources/Chipsets/tile_scripts", "Data/Dungeons", "Data/World/spawns.txt", "Data/World/biomes.ini", "Data/World/regions", "Data/World/cities", "Data/World/villages", "Data/World/etudes.miniska", "Data/World/lands.miniska",
		"Data/World/etudes", "Data/World/lands", "Data/World/layout.miniska", "Data/World/beyond.miniska", "Data/World/factions", "Data/World/moats",
		"Data/World/peaks", "Resources/Peaks", "Data/Ui/lexicon.ini" }) {
		AddFiles(files, path);
	}
	// (The plan of the borders as the page wrote it, its outer rings placed past what this world has written : the worker's own folder
	// holds nothing written, it would place them otherwise ; WorldWorkerMain reads it from /world)
	{
		const auto plan = (std::filesystem::path{ worldPath } / borders::File).generic_string();
		if (ska::Assets::exists(plan)) {
			const auto file = ska::Assets::read(plan).value_or(std::string{});
			files.emplace_back(std::string{ "world/" } + borders::File, std::vector<std::uint8_t>(file.begin(), file.end()));
		}
	}
	// (The level its zones start from, the Tomes : <world>/tome.txt)
	{
		const auto tome = (std::filesystem::path{ worldPath } / "tome.txt").generic_string();
		if (ska::Assets::exists(tome)) {
			const auto file = ska::Assets::read(tome).value_or(std::string{});
			files.emplace_back("world/tome.txt", std::vector<std::uint8_t>(file.begin(), file.end()));
		}
	}
	// (The templates of the scripts of the generator, the math and the verbs of the cities : the worker reads them from /std)
	for (const auto* name : { "std.math.miniska", "world.city.miniska", "world.village.miniska", "world.region.miniska" }) {
		const auto path = WorkerStandardLibrary() + "/" + name;
		if (ska::Assets::exists(path)) {
			const auto file = ska::Assets::read(path).value_or(std::string{});
			files.emplace_back(std::string{ "std/" } + name, std::vector<std::uint8_t>(file.begin(), file.end()));
		}
	}
	return files;
}
#endif

namespace {
	// A chunk written (an error : told once, the chunk counted as written, its map is then missing) ; false : stopped before it was
	bool Write(worldgen::InfiniteWriter& writer, const chunks::Coordinates c, const std::atomic<bool>* stopping) {
		// (On the thread, the game closing : the region being built stops, worldgen/Stop.h)
		if (stopping != nullptr) {
			worldgen::StopFlag = stopping;
		}
		try {
			if (!writer.written(c.x, c.y)) {
				// (The tools : SAD_SLOW_CHUNKS=<ms>, a slow generator as a phone's : the chunks not there yet, as the player sees them)
#ifndef __EMSCRIPTEN__
				static const auto slow = std::getenv("SAD_SLOW_CHUNKS") != nullptr ? std::atoi(std::getenv("SAD_SLOW_CHUNKS")) : 0;
				if (slow > 0 && stopping != nullptr) {
					std::this_thread::sleep_for(std::chrono::milliseconds(slow));
				}
#endif
				writer.write(c.x, c.y);
			}
		} catch (worldgen::InfiniteWriter::Stopped&) {
			return false;
		} catch (std::exception& e) {
			std::cerr << "Chunk generator : the chunk " << c.x << " " << c.y << " cannot be written : " << e.what() << std::endl;
		}
		return true;
	}

	ska::streaming::ChunkGeneration::Source SourceOf(const std::shared_ptr<worldgen::InfiniteWriter>& writer) {
		auto source = ska::streaming::ChunkGeneration::Source{};
		source.written = [writer](chunks::Coordinates c) { return writer->written(c.x, c.y); };
		source.write = [writer](chunks::Coordinates c, const std::atomic<bool>* stopping) { return Write(*writer, c, stopping); };
#ifdef __EMSCRIPTEN__
		// The world worker (WorldWorkerMain.cpp) : set up with the data of the generator, then a chunk at a time, its files sent back
		auto sent = std::make_shared<std::chrono::steady_clock::time_point>();
		auto& web = source.web;
		web.script = "world_worker.js";
		web.setupFunction = "setupWorld";
		web.setup = [writer] { return chunks::PackBundle(chunks::WorkerSetup(writer->seed(), writer->folder())); };
		web.setupReply = [](const std::uint8_t* data, std::size_t size) {
			const auto files = chunks::UnpackBundle(data, size);
			if (!files.empty()) {
				return std::string(files[0].second.begin(), files[0].second.end());
			}
			std::cout << "Chunk generator : the world worker is ready" << std::endl;
			return std::string{};
		};
		web.function = "writeChunk";
		web.encode = [sent](const chunks::Coordinates& c) {
			*sent = std::chrono::steady_clock::now();
			const auto request = std::to_string(c.x) + " " + std::to_string(c.y);
			return ska::jobs::Bytes(request.begin(), request.end());
		};
		web.decode = [writer, sent](const chunks::Coordinates& c, const std::uint8_t* data, std::size_t size, bool&) {
			try {
				const auto files = chunks::UnpackBundle(data, size);
				if (files.size() == 1 && files[0].first == "error") {
					std::cerr << "Chunk generator : the chunk " << c.x << " " << c.y << " cannot be written : "
						<< std::string(files[0].second.begin(), files[0].second.end()) << std::endl;
				} else {
					chunks::WriteBundle(files, writer->folder());
					std::cout << "Chunk generator : the chunk " << c.x << " " << c.y << " written by the worker in "
						<< std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - *sent).count() << " ms" << std::endl;
				}
			} catch (const std::exception& e) {
				std::cerr << "Chunk generator : the files of the chunk " << c.x << " " << c.y << " : " << e.what() << std::endl;
			}
			return std::optional<bool>{ true };
		};
#endif
		return source;
	}
}

chunks::Generator::Generator(std::unique_ptr<worldgen::InfiniteWriter> writer, bool synchronous) :
	Generator(std::shared_ptr<worldgen::InfiniteWriter>{ std::move(writer) }, {}, synchronous) {
}

chunks::Generator::Generator(std::shared_ptr<worldgen::InfiniteWriter> writer, std::string, bool synchronous) :
	ska::streaming::ChunkGeneration(SourceOf(writer), synchronous),
	m_folder(writer->folder()) {
}

namespace {
	std::unique_ptr<worldgen::InfiniteWriter>& Handed() {
		static auto writer = std::unique_ptr<worldgen::InfiniteWriter>{};
		return writer;
	}
}

void chunks::HandOver(std::unique_ptr<worldgen::InfiniteWriter> writer) {
	Handed() = std::move(writer);
}

std::unique_ptr<worldgen::InfiniteWriter> chunks::TakeOver(const std::string& folder) {
	auto& handed = Handed();
	if (handed != nullptr && handed->folder() == folder) {
		return std::move(handed);
	}
	handed = nullptr;
	return nullptr;
}
