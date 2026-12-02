#pragma once
#include <atomic>

// Asked to stop (the game closes while a thread writes a region : chunks::Generator) : the long work of the generator checks it now and
// then (between the rows of a window, its passes) and throws Stopped. Nothing it leaves is used again : the writer that was stopped is
// thrown away. Not asked (no flag for this thread) : nothing changes, the generator stays the same, bit for bit.
namespace worldgen {
	struct Stopped {};
	// The flag of this thread (nullptr : none)
	inline thread_local const std::atomic<bool>* StopFlag = nullptr;
	inline void CheckStop() {
		if (StopFlag != nullptr && StopFlag->load(std::memory_order_relaxed)) {
			throw Stopped{};
		}
	}
}
