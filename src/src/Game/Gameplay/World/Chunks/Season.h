#pragma once
#include <array>
#include <cstdint>
#include "ChunkImages.h"

// The seasons of the infinite world (plain C++, no engine : ctest -R sad_chunks) : each region lives in its own. A season is the
// chipset of a chunk painted again when it comes (its greens, its water : not the characters), and its water frozen in winter.
// The summer is the world as it is generated.
namespace chunks {
	enum class Season { Spring = 0, Summer = 1, Autumn = 2, Winter = 3 };
	constexpr int SeasonCount = 4;
	// How much of each season a chunk has (their sum : 1) : near the border of its region, some of its neighbour's
	using SeasonMix = std::array<float, SeasonCount>;

	// The season of a region before anyone changes it ; the region of the start : the spring
	Season NaturalSeason(int rx, int ry, std::int64_t seed, int startRx, int startRy);
	// From the seasons of the region of a chunk and of its 8 neighbours ("around" by rows, the region in the middle) ; "lx", "ly" :
	// the chunk in its region (0 .. 7)
	SeasonMix MixOf(const std::array<Season, 9>& around, int lx, int ly);
	// A chunk where the winter is the most of it : its water is ice
	bool Frozen(const SeasonMix& mix);
	// The images of a chunk : the colours of its chipset ; frozen, the cells of its water walked on
	void Apply(Images& images, const SeasonMix& mix);
	// The cells of the water of every chipset
	bool WaterCell(int column, int row);
}
