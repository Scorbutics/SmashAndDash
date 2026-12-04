#include "WorldGeneration.h"
#include <filesystem>
#include <iostream>
#include <sstream>
#include "../Generation/Stop.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include "ChunkGenerator.h"
#include "FileBundle.h"
#endif

chunks::WorldGeneration::WorldGeneration(const std::int64_t seed, std::string folder, std::string worldPath) :
	m_shared(std::make_shared<Shared>()) {
	m_shared->folder = folder;
#ifdef __EMSCRIPTEN__
	// The world worker (world_worker.js : generateWorld) : the data of the generator, then a word at each step, then the files of the world
	m_shared->worker = emscripten_create_worker("world_worker.js");
	auto message = PackBundle(WorkerSetup(seed, worldPath));
	auto* call = new std::shared_ptr<Shared>{ m_shared };
	emscripten_call_worker(m_shared->worker, "generateWorld", reinterpret_cast<char*>(message.data()), static_cast<int>(message.size()), &WorldGeneration::Answered, call);
#else
	m_thread = std::thread{ [shared = m_shared, seed, folder = std::move(folder), worldPath = std::move(worldPath)] {
		// (The game closes meanwhile : the region being built stops, worldgen/Stop.h)
		worldgen::StopFlag = &shared->stopping;
		try {
			auto writer = worldgen::InfiniteWorldWriter{ seed, folder, worldPath };
			while (writer.step()) {
				const auto lock = std::lock_guard<std::mutex>{ shared->mutex };
				shared->stage = writer.stage();
				shared->progress = writer.progress();
			}
			const auto lock = std::lock_guard<std::mutex>{ shared->mutex };
			shared->start = writer.start();
			shared->writer = writer.release();
			shared->progress = 1.;
		} catch (worldgen::Stopped&) {
		} catch (std::exception& e) {
			const auto lock = std::lock_guard<std::mutex>{ shared->mutex };
			shared->error = e.what();
		}
		shared->done = true;
	} };
#endif
}

chunks::WorldGeneration::~WorldGeneration() {
	m_shared->stopping = true;
	if (m_thread.joinable()) {
		m_thread.join();
	}
#ifdef __EMSCRIPTEN__
	m_shared->alive = false;
	if (m_shared->worker != 0) {
		emscripten_destroy_worker(m_shared->worker);
	}
#endif
}

std::string chunks::WorldGeneration::stage() const {
	const auto lock = std::lock_guard<std::mutex>{ m_shared->mutex };
	return m_shared->stage;
}

std::string chunks::WorldGeneration::error() const {
	const auto lock = std::lock_guard<std::mutex>{ m_shared->mutex };
	return m_shared->error;
}

worldgen::Start chunks::WorldGeneration::start() const {
	const auto lock = std::lock_guard<std::mutex>{ m_shared->mutex };
	return m_shared->start;
}

std::unique_ptr<worldgen::InfiniteWriter> chunks::WorldGeneration::release() {
	const auto lock = std::lock_guard<std::mutex>{ m_shared->mutex };
	return std::move(m_shared->writer);
}

#ifdef __EMSCRIPTEN__
// Each answer of the worker : "step" (how far, what the next step does) while it works ; then the files of the world and "start",
// written in the folder of the world ; "error"
void chunks::WorldGeneration::Answered(char* data, const int size, void* argument) {
	auto& shared = **static_cast<std::shared_ptr<Shared>*>(argument);
	if (!shared.alive) {
		return;
	}
	try {
		auto files = UnpackBundle(reinterpret_cast<const std::uint8_t*>(data), static_cast<std::size_t>(size));
		if (files.size() == 1 && files[0].first == "step") {
			auto in = std::istringstream{ std::string(files[0].second.begin(), files[0].second.end()) };
			auto progress = 0.;
			in >> progress;
			in.ignore();
			auto stage = std::string{};
			std::getline(in, stage);
			shared.progress = progress;
			shared.stage = stage;
			return;
		}
		if (files.size() == 1 && files[0].first == "error") {
			shared.error = std::string(files[0].second.begin(), files[0].second.end());
		} else {
			auto world = FileBundle{};
			for (auto& [path, bytes] : files) {
				if (path == "start") {
					// ("<map> <x> <y> <spawn map, - : none> <x> <y>")
					auto in = std::istringstream{ std::string(bytes.begin(), bytes.end()) };
					in >> shared.start.map >> shared.start.x >> shared.start.y >> shared.start.spawnMap >> shared.start.spawnX >> shared.start.spawnY;
					if (shared.start.spawnMap == "-") {
						shared.start.spawnMap.clear();
					}
				} else {
					world.emplace_back(path, std::move(bytes));
				}
			}
			std::filesystem::remove_all(shared.folder);
			WriteBundle(world, shared.folder);
			shared.progress = 1.;
		}
	} catch (const std::exception& e) {
		shared.error = e.what();
	}
	shared.done = true;
	delete static_cast<std::shared_ptr<Shared>*>(argument);
}
#endif
