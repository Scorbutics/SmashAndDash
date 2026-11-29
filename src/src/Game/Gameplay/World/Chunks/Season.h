#pragma once
#include <array>
#include <cstdint>
#include <functional>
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
	// A chunk where the summer is the most of it : its shallow water dries
	bool Dried(const SeasonMix& mix);
	// What the water of a block (of the chunk, -1 and 40 too : its neighbours) is to the summer
	enum class Depth { Land, Shallow, Deep };
	// The shallow water of a chunk becomes its bed, walked on : cells added below its chipset (the bed, the waves of the deep water
	// beside it), the ground drawn with them. "corr" : Resources/Chipsets/corr.png (the colour of each cell). How many blocks dried
	int Dry(Images& images, const worldgen::RgbImage& corr, const std::function<Depth(int, int)>& depth, int originX = 0, int originY = 0);
	// The properties of its tiles (the bits of a .prop : Map.blockHasProperty) ; some blocks of it are burrows (originX, originY : the
	// first block of the chunk, the same ones each time)
	constexpr std::uint8_t BurrowProperty = 32;
	constexpr std::uint8_t BedProperty = 64;
	// The cells of the water of every chipset
	bool WaterCell(int column, int row);
}
