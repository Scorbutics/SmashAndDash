#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include "../Generation/InfiniteFiles.h"

// A new world generated away from the game (the loading screen of a new game, StateTitle) : its steps (worldgen::InfiniteWorldWriter : the
// borders, the start, the region of the start, the chunks around it) run in a thread natively, in the world worker on the web
// (world_worker.js, generateWorld : its files sent back once written) ; the screen goes on being drawn, it only reads how far it is.
// Its steps took seconds each in the frame that ran them : the game froze (3.5 s, then 7 s, measured on a new game).
namespace chunks {
	class WorldGeneration {
	public:
		WorldGeneration(std::int64_t seed, std::string folder, std::string worldPath);
		// (Not done : stopped, what it wrote thrown away with the world folder at the next try)
		~WorldGeneration();
		WorldGeneration(const WorldGeneration&) = delete;
		WorldGeneration& operator=(const WorldGeneration&) = delete;

		// Over (written, or an error)
		bool done() const { return m_shared->done.load(); }
		// 0 .. 1 ; what the next step does (French : the loading screen)
		double progress() const { return m_shared->progress.load(); }
		std::string stage() const;
		// "" : none
		std::string error() const;
		worldgen::Start start() const;
		// The writer of the world, its region planned (natively : the game writes the chunks further with it, chunks::HandOver) ; none on the
		// web (the world worker of the game writes them)
		std::unique_ptr<worldgen::InfiniteWriter> release();

	private:
		struct Shared {
			std::atomic<bool> done{ false };
			std::atomic<bool> stopping{ false };
			std::atomic<double> progress{ 0. };
			std::mutex mutex;
			std::string stage = "Préparation";
			std::string error;
			worldgen::Start start;
			std::unique_ptr<worldgen::InfiniteWriter> writer;
			std::string folder;
			// (The web : the worker answering, the page still waiting for it)
			int worker = 0;
			bool alive = true;
		};
		std::shared_ptr<Shared> m_shared;
		std::thread m_thread;
#ifdef __EMSCRIPTEN__
		static void Answered(char* data, int size, void* argument);
#endif
	};
}
