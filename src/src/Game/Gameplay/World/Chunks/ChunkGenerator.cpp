#include <algorithm>
#include <atomic>
#include <chrono>
#include <deque>
#include <fstream>
#include <iostream>
#include <iterator>
#include "ChunkGenerator.h"
#include <cstdlib>
#include "../Generation/InfiniteFiles.h"
#include "../Generation/Stop.h"
#include "FileBundle.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include <filesystem>
#else
#include <condition_variable>
#include <mutex>
#include <thread>
#endif

struct chunks::Generator::State {
	std::unique_ptr<worldgen::InfiniteWriter> writer;
	bool synchronous = true;
	std::set<Coordinates> written;
	// Looked for on the disk and not there : only this generator writes it from now on (a look at the files costs the web
	// tens of microseconds, and was made for each chunk to come, at each step)
	std::set<Coordinates> absent;
	std::deque<Coordinates> wishes;
	std::deque<Coordinates> urgent;
	std::string error;
#ifdef __EMSCRIPTEN__
	// The web : the worker that writes the chunks (world_worker.js), set up, the chunk it writes
	worker_handle worker = 0;
	bool ready = false;
	bool busy = false;
	Coordinates writing;
	std::chrono::steady_clock::time_point sent;
	// A reply comes after the generator is gone : it is dropped
	std::shared_ptr<bool> alive = std::make_shared<bool>(true);
#else
	std::mutex mutex;
	std::condition_variable changed;
	std::thread thread;
	bool stop = false;
	// (Read by the writer while it builds, without the lock)
	std::atomic<bool> stopping{ false };
#endif

	// A chunk written (an error : told once, the chunk counted as written, its map is then missing) ; false : stopped before it was
	bool write(Coordinates c) {
		try {
			if (!writer->written(c.x, c.y)) {
				// (The tools : SAD_SLOW_CHUNKS=<ms>, a slow generator as a phone's : the chunks not there yet, as the player sees them)
#ifndef __EMSCRIPTEN__
				static const auto slow = std::getenv("SAD_SLOW_CHUNKS") != nullptr ? std::atoi(std::getenv("SAD_SLOW_CHUNKS")) : 0;
				if (slow > 0 && !synchronous) {
					std::this_thread::sleep_for(std::chrono::milliseconds(slow));
				}
#endif
				writer->write(c.x, c.y);
			}
		} catch (worldgen::InfiniteWriter::Stopped&) {
			return false;
		} catch (std::exception& e) {
			std::cerr << "Chunk generator : the chunk " << c.x << " " << c.y << " cannot be written : " << e.what() << std::endl;
		}
		return true;
	}
};

chunks::Generator::Generator(std::unique_ptr<worldgen::InfiniteWriter> writer, bool synchronous) :
	m_folder(writer->folder()),
	m_state(std::make_shared<State>()) {
	m_state->writer = std::move(writer);
#ifdef __EMSCRIPTEN__
	m_state->synchronous = synchronous;
	if (!synchronous) {
		startWorker();
	}
#else
	m_state->synchronous = synchronous;
	if (!synchronous) {
		m_state->thread = std::thread{ [state = m_state] {
			// (The game closes : the region being built stops, worldgen/Stop.h)
			worldgen::StopFlag = &state->stopping;
			auto lock = std::unique_lock<std::mutex>{ state->mutex };
			while (true) {
				state->changed.wait(lock, [&state] { return state->stop || !state->urgent.empty() || !state->wishes.empty(); });
				if (state->stop) {
					return;
				}
				auto& from = state->urgent.empty() ? state->wishes : state->urgent;
				const auto c = from.front();
				from.pop_front();
				if (state->written.count(c) != 0) {
					continue;
				}
				lock.unlock();
				const auto done = state->write(c);
				lock.lock();
				if (!done) {
					return;
				}
				state->written.insert(c);
				state->changed.notify_all();
			}
		} };
	}
#endif
}

chunks::Generator::~Generator() {
#ifdef __EMSCRIPTEN__
	*m_state->alive = false;
	if (m_state->worker != 0) {
		emscripten_destroy_worker(m_state->worker);
	}
#else
	if (m_state->thread.joinable()) {
		{
			auto lock = std::lock_guard<std::mutex>{ m_state->mutex };
			m_state->stop = true;
		}
		m_state->stopping = true;
		m_state->changed.notify_all();
		m_state->thread.join();
	}
#endif
}

bool chunks::Generator::synchronous() const {
	return m_state->synchronous;
}

bool chunks::Generator::written(Coordinates c) {
#ifndef __EMSCRIPTEN__
	auto lock = std::unique_lock<std::mutex>{ m_state->mutex, std::defer_lock };
	if (!m_state->synchronous) {
		lock.lock();
	}
#endif
	if (m_state->written.count(c) != 0) {
		return true;
	}
	if (m_state->absent.count(c) != 0) {
		return false;
	}
	// Written before (by an earlier game) : its last file is there
	if (m_state->writer->written(c.x, c.y)) {
		m_state->written.insert(c);
		return true;
	}
	m_state->absent.insert(c);
	return false;
}

bool chunks::Generator::awaitable() const {
#ifdef __EMSCRIPTEN__
	// (A worker that no longer answers : not waited for ever)
	constexpr auto Patience = std::chrono::seconds{ 120 };
	return !m_state->synchronous && m_state->ready && (!m_state->busy || std::chrono::steady_clock::now() - m_state->sent < Patience);
#else
	return false;
#endif
}

void chunks::Generator::wish(std::vector<Coordinates> chunks) {
#ifndef __EMSCRIPTEN__
	if (!m_state->synchronous) {
		{
			auto lock = std::lock_guard<std::mutex>{ m_state->mutex };
			m_state->wishes.assign(chunks.begin(), chunks.end());
		}
		m_state->changed.notify_all();
		return;
	}
#endif
	m_state->wishes.assign(chunks.begin(), chunks.end());
}

void chunks::Generator::forget(Coordinates c) {
#ifndef __EMSCRIPTEN__
	auto lock = std::unique_lock<std::mutex>{ m_state->mutex, std::defer_lock };
	if (!m_state->synchronous) {
		lock.lock();
	}
#endif
	m_state->written.erase(c);
	m_state->absent.erase(c);
}

void chunks::Generator::now(Coordinates c) {
	if (written(c)) {
		return;
	}
#ifndef __EMSCRIPTEN__
	if (!m_state->synchronous) {
		auto lock = std::unique_lock<std::mutex>{ m_state->mutex };
		m_state->urgent.push_front(c);
		m_state->changed.notify_all();
		m_state->changed.wait(lock, [this, c] { return m_state->written.count(c) != 0; });
		return;
	}
#endif
	m_state->write(c);
	m_state->written.insert(c);
}

void chunks::Generator::step() {
#ifdef __EMSCRIPTEN__
	if (!m_state->synchronous) {
		// The worker : a chunk at a time, the most urgent first
		while (m_state->ready && !m_state->busy && !m_state->wishes.empty()) {
			const auto c = m_state->wishes.front();
			m_state->wishes.pop_front();
			if (written(c)) {
				continue;
			}
			m_state->busy = true;
			m_state->writing = c;
			m_state->sent = std::chrono::steady_clock::now();
			auto request = std::to_string(c.x) + " " + std::to_string(c.y);
			auto* call = new std::pair<std::shared_ptr<State>, std::shared_ptr<bool>>{ m_state, m_state->alive };
			emscripten_call_worker(m_state->worker, "writeChunk", request.data(), static_cast<int>(request.size()), &Generator::Written, call);
		}
		return;
	}
#endif
	if (!m_state->synchronous) {
		return;
	}
	while (!m_state->wishes.empty()) {
		const auto c = m_state->wishes.front();
		m_state->wishes.pop_front();
		if (!written(c)) {
			m_state->write(c);
			m_state->written.insert(c);
			return;
		}
	}
}

#ifdef __EMSCRIPTEN__
namespace {
	// The data of the generator, from the files of the game (InfiniteWriter::prepare reads them)
	void AddFiles(chunks::FileBundle& files, const std::filesystem::path& path) {
		if (std::filesystem::is_directory(path)) {
			for (const auto& entry : std::filesystem::directory_iterator{ path }) {
				AddFiles(files, entry.path());
			}
			return;
		}
		auto in = std::ifstream{ path, std::ios::binary };
		files.emplace_back(path.lexically_normal().generic_string(), std::vector<std::uint8_t>(std::istreambuf_iterator<char>{ in }, std::istreambuf_iterator<char>{}));
	}
}

chunks::FileBundle chunks::WorkerSetup(const std::int64_t seed, const std::string& worldPath) {
	auto files = FileBundle{};
	const auto world = std::to_string(seed) + "\n" + worldPath;
	files.emplace_back("world", std::vector<std::uint8_t>(world.begin(), world.end()));
	for (const auto* path : { "Resources/Worldgen/shapes.txt", "Resources/Worldgen/tiles.txt", "Resources/Worldgen/tiles.png",
		"Resources/Worldgen/painted.png", "Resources/Worldgen/painted.txt", "Resources/Worldgen/masks.png", "Resources/Worldgen/masks.txt", "Resources/Worldgen/rooms", "Resources/Chipsets/corr.png",
		"Resources/Chipsets/tile_scripts", "Data/Dungeons" }) {
		if (std::filesystem::exists(path)) {
			AddFiles(files, path);
		}
	}
	return files;
}

void chunks::Generator::startWorker() {
	auto& state = *m_state;
	state.worker = emscripten_create_worker("world_worker.js");
	auto message = PackBundle(WorkerSetup(state.writer->seed(), state.writer->folder()));
	auto* call = new std::pair<std::shared_ptr<State>, std::shared_ptr<bool>>{ m_state, m_state->alive };
	emscripten_call_worker(state.worker, "setupWorld", reinterpret_cast<char*>(message.data()), static_cast<int>(message.size()), &Generator::Ready, call);
}

void chunks::Generator::Ready(char* data, int size, void* argument) {
	const auto call = std::unique_ptr<std::pair<std::shared_ptr<State>, std::shared_ptr<bool>>>{ static_cast<std::pair<std::shared_ptr<State>, std::shared_ptr<bool>>*>(argument) };
	if (!*call->second) {
		return;
	}
	auto& state = *call->first;
	const auto files = UnpackBundle(reinterpret_cast<const std::uint8_t*>(data), static_cast<std::size_t>(size));
	if (!files.empty()) {
		std::cerr << "Chunk generator : the world worker cannot start : " << std::string(files[0].second.begin(), files[0].second.end()) << std::endl;
		return;
	}
	std::cout << "Chunk generator : the world worker is ready" << std::endl;
	state.ready = true;
}

void chunks::Generator::Written(char* data, int size, void* argument) {
	const auto call = std::unique_ptr<std::pair<std::shared_ptr<State>, std::shared_ptr<bool>>>{ static_cast<std::pair<std::shared_ptr<State>, std::shared_ptr<bool>>*>(argument) };
	if (!*call->second) {
		return;
	}
	auto& state = *call->first;
	state.busy = false;
	try {
		const auto files = UnpackBundle(reinterpret_cast<const std::uint8_t*>(data), static_cast<std::size_t>(size));
		if (files.size() == 1 && files[0].first == "error") {
			std::cerr << "Chunk generator : the chunk " << state.writing.x << " " << state.writing.y << " cannot be written : "
				<< std::string(files[0].second.begin(), files[0].second.end()) << std::endl;
		} else {
			WriteBundle(files, state.writer->folder());
			std::cout << "Chunk generator : the chunk " << state.writing.x << " " << state.writing.y << " written by the worker in "
				<< std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - state.sent).count() << " ms" << std::endl;
		}
	} catch (const std::exception& e) {
		std::cerr << "Chunk generator : the files of the chunk " << state.writing.x << " " << state.writing.y << " : " << e.what() << std::endl;
	}
	state.written.insert(state.writing);
}
#endif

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
