#pragma once
#include <functional>
#include <optional>
#include <utility>
#include "Layers.h"

// The climbs of a region (plain C++ : the peaks, World/Dungeon/Places peaks ; tools/route-lab climbs) : walking, the drops cost nothing, a climb
// (GridMovementSystem::climb : from a block walked on, 1 to 3 blocks not walked on ahead, then a block walked on higher) costs one dab, and the
// palette does not refill on a peak : the fewest climbs from the edge of the region to a block is the dabs it takes.
namespace worldgen {
	struct Summit {
		Block at;
		int climbs = 0;
	};
	// The summit of a region : the highest block walked on reached from its edge (its block below walked on too : its cairn and a way to it),
	// the nearest to "top" between two as high ; "iced" : blocks walked on that do not count (the stairs of a peak) ; none : nothing reached
	std::optional<Summit> SummitOf(const World& world, int rx, int ry, const Block& top, const std::function<bool(int, int)>& iced);
}
