#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>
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
	// How much of each season a point of a region has, in blocks from its corner (it may be a few out of it) : "around" the seasons of
	// the region and of its 8 neighbours, by rows. Near a border (Fade blocks on both sides) one goes into the other ; the border is
	// wavy (Wave blocks at most, "worldX", "worldY" : the point in the world, the same wave seen from both sides)
	constexpr float Fade = 18.F;
	constexpr float Wave = 14.F;
	SeasonMix MixAt(const std::array<Season, 9>& around, float x, float y, double worldX, double worldY);
	// The valley of the start (World/Borders) has the four seasons, whatever its regions : the spring around the village of the start
	// (SpringCore blocks), around it the summer, the autumn and the winter, a third of a turn each ("turn" of the world : its seed).
	// The mix of a point of the world, (startX, startY) the start
	constexpr double SpringCore = 64.;
	SeasonMix ValleyMix(int startX, int startY, std::int64_t seed, double worldX, double worldY);
	// The season there is the most of
	Season Main(const SeasonMix& mix);
	// The seasons of a chunk : the one drawn under, the others over it, each with the weight (0 .. 255) it covers the ones before with,
	// for each corner of its 40 x 40 blocks
	struct ChunkSeasons {
		Season base = Season::Summer;
		struct Over {
			Season season;
			std::vector<std::uint8_t> weights;
		};
		std::vector<Over> over;
		// Of each block
		std::vector<Season> blocks;
	};
	constexpr int ChunkSide = 40;
	// ("own" : the points of the world with seasons of their own, the valley ; else those of the regions)
	using OwnMix = std::function<std::optional<SeasonMix>(double, double)>;
	ChunkSeasons SeasonsOf(const std::array<Season, 9>& around, int lx, int ly, int originX, int originY, const OwnMix& own = {});
	// The colours of a chipset in a season
	// (The rows of cells from "keepFrom" to "keepTo" (excluded) keep their colours : drawn as they are, the cells of the Etudes)
	void Paint(worldgen::RgbImage& chipset, Season season, int keepFrom = -1, int keepTo = -1);
	// The same, of a chipset changed since "read" was painted into "ahead" : its cells not changed are taken from there, the
	// others (changed, added) painted. Comparing costs far less than painting
	void PaintFrom(worldgen::RgbImage& chipset, const worldgen::RgbImage& read, const worldgen::RgbImage& ahead, Season season, int keepFrom = -1, int keepTo = -1);
	// The images of a chunk (Decode), its chipset repainted ahead in each of these seasons (a bit each : 1 << season)
	Images Prepare(const Files& files, unsigned int seasons);
	// The water of the blocks where "frozen" is ice, walked on : cells added below its chipset, the ground drawn with them (as Dry). How
	// many blocks froze
	int Freeze(Images& images, const worldgen::RgbImage& corr, const std::function<bool(int, int)>& frozen);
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
