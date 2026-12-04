#pragma once
#include <functional>
#include <optional>
#include <utility>
#include <vector>
#include "Layers.h"

// The climbs of a region (plain C++ : the peaks, World/Dungeon/Places peaks ; tools/route-lab climbs) : walking, the drops cost nothing, a climb
// (GridMovementSystem::climb : from a block walked on, 1 to 3 blocks not walked on ahead, then a block walked on higher) costs one dab, and the
// palette does not refill on a peak : the fewest climbs from the edge of the region to a block is the dabs it takes.
namespace worldgen {
	// How far outside the region the climbs start (a land's peak : its region ; the Beyond's, over the regions around : BigClimbMargin, inside
	// the window of a region, BuildMargin)
	constexpr int ClimbMargin = 16, BigClimbMargin = 72;
	struct Summit {
		Block at;
		int climbs = 0;
	};
	// The summit of a region : the highest block walked on reached from around it (16 blocks out : a neighbour's ground) (its block below walked on too : its cairn and a way to it),
	// the nearest to "top" between two as high ; "iced" : blocks walked on that do not count (the stairs of a peak) ; none : nothing reached
	std::optional<Summit> SummitOf(const World& world, int rx, int ry, const Block& top, const std::function<bool(int, int)>& iced, int margin = ClimbMargin);
	// The way up to the highest block of a region on its ground alone (what stands there ignored : the trees cut along it, InfiniteFiles), from
	// its edge, by walks and climbs ; its blocks walked on, the summit first then back to the edge ; [] : none
	// (The fewest climbs to each block of the region on its ground alone, a block x - rx * Region + Region * (y - ry * Region) ; 1 << 20 : not
	// reached : tools/route-lab peakmap)
	std::vector<int> GroundClimbs(const Terrain& terrain, int rx, int ry, const std::function<bool(int, int)>& iced, int margin = ClimbMargin);
	std::vector<Block> WayUp(const Terrain& terrain, int rx, int ry, const Block& top, const std::function<bool(int, int)>& iced, int margin = ClimbMargin);
}
