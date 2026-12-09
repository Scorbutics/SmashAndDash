#pragma once
#include <functional>
#include <memory>
#include <string>
#include "World/Streaming/ChunkGeneration.h"
#include "ChunkGrid.h"
#include "FileBundle.h"

namespace worldgen {
	class InfiniteWriter;
}

namespace chunks {
	// The chunks of an infinite world written as the player comes near them (worldgen::InfiniteWriter), as the engine does
	// it (ska::streaming::ChunkGeneration) : on a thread, in the web worker world_worker.js, or in the steps of the game
	class Generator : public ska::streaming::ChunkGeneration {
	public:
		Generator(std::unique_ptr<worldgen::InfiniteWriter> writer, bool synchronous);

		const std::string& folder() const { return m_folder; }

	private:
		Generator(std::shared_ptr<worldgen::InfiniteWriter> writer, std::string folder, bool synchronous);

		std::string m_folder;
	};

	// The writer of a world given by the loading screen to the game (its region planned) : taken by the game for the
	// world of this folder
	void HandOver(std::unique_ptr<worldgen::InfiniteWriter> writer);
#ifdef __EMSCRIPTEN__
	// What the world worker needs (setupWorld, generateWorld) : the seed and the folder of the world as the maps name it, the files of the
	// generator (Resources, Data/Dungeons)
	FileBundle WorkerSetup(std::int64_t seed, const std::string& worldPath);
#endif
	// The folder of the scripts of the standard library on the page (the math the rules of the Etudes import : std/std.math.miniska sent to
	// the worker ; defined by who runs the scripts, World/Hooks/ScriptHooks.cpp)
	std::string WorkerStandardLibrary();
	std::unique_ptr<worldgen::InfiniteWriter> TakeOver(const std::string& folder);
}
