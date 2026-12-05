#include "ChunkPrepareQueue.h"
#include "Core/Jobs/Worker.h"
#include "FileBundle.h"
#include "Season.h"

namespace {
	struct Request {
		std::uint64_t id = 0;
		chunks::Paths paths;
		unsigned int seasons = 0;
	};

	using Preparing = ska::jobs::Worker<Request, chunks::Prepared>;

	Preparing::Work Preparation() {
		auto work = Preparing::Work{};
		work.run = [](const Request& request, const Preparing::Emit& emit, const std::atomic<bool>*) {
			auto prepared = chunks::Prepared{ request.id, {} };
			try {
				prepared.images = chunks::Prepare(chunks::Read(request.paths), request.seasons);
			} catch (const std::exception& e) {
				prepared.images.error = e.what();
			}
			emit(std::move(prepared));
		};
		// The web : the files of the game are those of the page (the saves, the game files packed with it) : the page reads them
		// and sends their bytes, the worker decodes them (ChunkWorkerMain.cpp)
		work.web.script = "chunk_worker.js";
		work.web.function = "prepareChunk";
		work.web.encode = [](const Request& request) {
			// (The seasons, a byte, then the files)
			auto message = chunks::Pack(chunks::Read(request.paths));
			message.insert(message.begin(), static_cast<std::uint8_t>(request.seasons));
			return message;
		};
		work.web.decode = [](const Request& request, const std::uint8_t* data, std::size_t size, bool&) {
			auto prepared = chunks::Prepared{ request.id, {} };
			try {
				prepared.images = chunks::UnpackImages(data, size);
			} catch (const std::exception& e) {
				prepared.images.error = e.what();
			}
			return std::optional<chunks::Prepared>{ std::move(prepared) };
		};
		return work;
	}

	class WorkerQueue : public chunks::PrepareQueue {
	public:
		explicit WorkerQueue(bool synchronous) : m_worker(Preparation(), synchronous ? ska::jobs::Run::OnPost : ska::jobs::Run::Background) {}

		void request(std::uint64_t id, const chunks::Paths& paths, const unsigned int seasons) override {
			m_worker.post({ id, paths, seasons });
		}

		std::optional<chunks::Prepared> poll() override {
			if (auto done = m_worker.poll()) {
				return std::move(done->second);
			}
			return std::nullopt;
		}

	private:
		Preparing m_worker;
	};
}

std::unique_ptr<chunks::PrepareQueue> chunks::MakePrepareQueue(bool synchronous) {
	return std::make_unique<WorkerQueue>(synchronous);
}
