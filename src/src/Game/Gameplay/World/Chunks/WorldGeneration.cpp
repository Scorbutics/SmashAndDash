#include "WorldGeneration.h"
#include <filesystem>
#include <sstream>
#include "../Generation/Stop.h"
#ifdef __EMSCRIPTEN__
#include "ChunkGenerator.h"
#include "FileBundle.h"
#endif

chunks::WorldGeneration::WorldGeneration(const std::int64_t seed, std::string folder, std::string worldPath) :
	m_worker(Work(), ska::jobs::Run::Background) {
	m_worker.post({ seed, std::move(folder), std::move(worldPath) });
	m_worker.step();
}

chunks::WorldGeneration::Told& chunks::WorldGeneration::read() {
	m_worker.step();
	while (auto told = m_worker.poll()) {
		m_told = std::move(told->second);
	}
	return m_told;
}

chunks::WorldGeneration::Generating::Work chunks::WorldGeneration::Work() {
	auto work = Generating::Work{};
	work.run = [](const Job& job, const Generating::Emit& emit, const std::atomic<bool>* stopping) {
		// (The game closes meanwhile : the region being built stops, worldgen/Stop.h)
		worldgen::StopFlag = stopping;
		auto end = Told{};
		end.done = true;
		try {
			auto writer = worldgen::InfiniteWorldWriter{ job.seed, job.folder, job.worldPath };
			while (writer.step()) {
				auto step = Told{};
				step.progress = writer.progress();
				step.stage = writer.stage();
				emit(std::move(step));
			}
			end.start = writer.start();
			end.writer = writer.release();
			end.progress = 1.;
		} catch (worldgen::Stopped&) {
		} catch (std::exception& e) {
			end.error = e.what();
		}
		emit(std::move(end));
	};
#ifdef __EMSCRIPTEN__
	// The world worker (world_worker.js : generateWorld) : the data of the generator ; each answer "step" (how far, what the next
	// step does) while it works ; then the files of the world and "start", written in the folder of the world ; "error"
	work.web.script = "world_worker.js";
	work.web.function = "generateWorld";
	work.web.encode = [](const Job& job) { return PackBundle(WorkerSetup(job.seed, job.worldPath)); };
	work.web.decode = [](const Job& job, const std::uint8_t* data, std::size_t size, bool& last) {
		auto told = Told{};
		try {
			auto files = UnpackBundle(data, size);
			if (files.size() == 1 && files[0].first == "step") {
				last = false;
				auto in = std::istringstream{ std::string(files[0].second.begin(), files[0].second.end()) };
				in >> told.progress;
				in.ignore();
				std::getline(in, told.stage);
				return std::optional<Told>{ std::move(told) };
			}
			if (files.size() == 1 && files[0].first == "error") {
				told.error = std::string(files[0].second.begin(), files[0].second.end());
			} else {
				auto world = FileBundle{};
				for (auto& [path, bytes] : files) {
					if (path == "start") {
						// ("<map> <x> <y> <spawn map, - : none> <x> <y>")
						auto in = std::istringstream{ std::string(bytes.begin(), bytes.end()) };
						in >> told.start.map >> told.start.x >> told.start.y >> told.start.spawnMap >> told.start.spawnX >> told.start.spawnY;
						if (told.start.spawnMap == "-") {
							told.start.spawnMap.clear();
						}
					} else {
						world.emplace_back(path, std::move(bytes));
					}
				}
				std::filesystem::remove_all(job.folder);
				WriteBundle(world, job.folder);
				told.progress = 1.;
			}
		} catch (const std::exception& e) {
			told.error = e.what();
		}
		told.done = true;
		return std::optional<Told>{ std::move(told) };
	};
#endif
	return work;
}
