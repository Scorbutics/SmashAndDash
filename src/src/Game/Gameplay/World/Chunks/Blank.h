#pragma once
#include <functional>
#include "ChunkImages.h"

// The bare paper of the painted world (World/Borders : the edges of the painting) : its blocks are walls, nothing stands on them. Done to a
// chunk as it comes (WorldStreamer::stage), its files unchanged (plain C++, no engine : ctest -R sad_chunks). Their ground stays drawn
// (the shader draws the paper where the smooth edge says : PaperLook), its cells copied into new rows of the chipset, solid all over
namespace chunks {
	// The blocks "paper" (by the blocks of the chunk) : their ground a solid copy of its cell, nothing over it. How many blocks
	int Blank(Images& images, const worldgen::RgbImage& corr, const std::function<bool(int, int)>& paper);
}
