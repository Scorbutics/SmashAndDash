#pragma once
#include <array>
#include <functional>
#include "ChunkImages.h"

// The ring of lava of a volcano on a chunk as it comes (WorldStreamer::stageLava ; SCRIPTING.md "The volcano"), its files unchanged (plain
// C++, no engine : ctest -R sad_chunks)
namespace chunks {
	// (The crater at the summit : its pool of lava, a wall, and its rim of crust : drawn as the lava and the crust)
	enum class LavaKind { None = 0, Molten = 1, Crust = 2, Stream = 3, Bed = 4, Pool = 5, Rim = 6 };
	// The textures of the kinds : the lava, its crust, the stream running, its bed dry
	using LavaTextures = std::array<const worldgen::RgbImage*, 4>;
	// "kind" of each block of the chunk (-1 and 40 too : its neighbours) : drawn on the middle layer (what stood there taken away before) ;
	// the lava a wall, the others walked on ; their edges toward the ground around wavy, a rim of cooled rock (stones by the stream), the ground under seen past it
	// (the lava amid its crust only : its edge toward the crust, glowing, the crust past it).
	// "textures" (2 x 2 cells, seamless : a block draws the quarter of its place in the world, "originX", "originY" the
	// first block of the chunk). The cells used added below the chipset (a kind, the sides toward the ground, a quarter). How many blocks
	int Lava(Images& images, const worldgen::RgbImage& corr, const LavaTextures& textures, const std::function<LavaKind(int, int)>& kind,
		int originX, int originY);
}
