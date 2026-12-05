#pragma once
#include "Core/Jobs/FileBundle.h"

// The messages of the web workers of the world (world_worker.js, chunk_worker.js) : the files of the engine
namespace chunks {
	using ska::jobs::FileBundle;
	using ska::jobs::PackBundle;
	using ska::jobs::ReadBundle;
	using ska::jobs::UnpackBundle;
	using ska::jobs::WriteBundle;
}
