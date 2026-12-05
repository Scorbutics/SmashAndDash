#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include "Core/Jobs/Worker.h"
#include "../Generation/InfiniteFiles.h"

// A new world generated away from the game (the loading screen of a new game, StateTitle) : its steps (worldgen::InfiniteWorldWriter : the
// borders, the start, the region of the start, the chunks around it) run in a background worker (ska::jobs::Worker : a thread natively,
// the world worker on the web, world_worker.js generateWorld : its files sent back once written) ; the screen goes on being drawn, it
// only reads how far it is. Its steps took seconds each in the frame that ran them : the game froze (3.5 s, then 7 s, measured on a new
// game).
namespace chunks {
	class WorldGeneration {
	public:
		WorldGeneration(std::int64_t seed, std::string folder, std::string worldPath);
		// (Not done : stopped, what it wrote thrown away with the world folder at the next try)
		~WorldGeneration() = default;
		WorldGeneration(const WorldGeneration&) = delete;
		WorldGeneration& operator=(const WorldGeneration&) = delete;

		// Over (written, or an error)
		bool done() { return read().done; }
		// 0 .. 1 ; what the next step does (French : the loading screen)
		double progress() { return read().progress; }
		std::string stage() { return read().stage; }
		// "" : none
		std::string error() { return read().error; }
		worldgen::Start start() { return read().start; }
		// The writer of the world, its region planned (natively : the game writes the chunks further with it, chunks::HandOver) ; none on the
		// web (the world worker of the game writes them)
		std::unique_ptr<worldgen::InfiniteWriter> release() { return std::move(read().writer); }

	private:
		struct Job {
			std::int64_t seed = 0;
			std::string folder;
			std::string worldPath;
		};
		struct Told {
			bool done = false;
			double progress = 0.;
			std::string stage = "Préparation";
			std::string error;
			worldgen::Start start;
			std::unique_ptr<worldgen::InfiniteWriter> writer;
		};
		using Generating = ska::jobs::Worker<Job, Told>;
		static Generating::Work Work();
		// What the worker told last
		Told& read();

		Told m_told;
		Generating m_worker;
	};
}
