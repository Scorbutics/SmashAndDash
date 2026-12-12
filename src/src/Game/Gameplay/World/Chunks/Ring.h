#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include "ChunkImages.h"

// The ring of a peak on a chunk as it comes (WorldStreamer::stageRing ; SCRIPTING.md "The peaks"), its files unchanged (plain C++, no
// engine : ctest -R sad_chunks)
namespace chunks {
	// (Its pit at the summit : its middle, a wall, and its rim walked on : drawn as the band and the arc opened)
	enum class RingKind { None = 0, Band = 1, Opened = 2, Stream = 3, Bed = 4, Pit = 5, PitRim = 6 };
	// The textures of the kinds : the band, the arc opened, the stream running, its bed dry
	using RingTextures = std::array<const worldgen::RgbImage*, 4>;
	// Its colours : the edge toward the ground, its light ; the glow along the band ; the banks of the stream, their light
	using RingColours = std::array<std::array<std::uint8_t, 3>, 5>;
	// "kind" of each block of the chunk (-1 and 40 too : its neighbours) : drawn on the middle layer (what stood there taken away before) ;
	// the band a wall, the others walked on ; their edges toward the ground around wavy, an edge (the banks by the stream), the ground under
	// seen past it (the band amid the arc opened only : its edge toward it, glowing, the arc past it).
	// "textures" (2 x 2 cells, seamless : a block draws the quarter of its place in the world, "originX", "originY" the
	// first block of the chunk). The cells used added below the chipset (a kind, the sides toward the ground, a quarter). How many blocks
	int Ring(Images& images, const worldgen::RgbImage& corr, const RingTextures& textures, const RingColours& colours,
		const std::function<RingKind(int, int)>& kind, int originX, int originY);
}
