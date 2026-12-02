#pragma once
#include <functional>
#include <cstdint>
#include <optional>
#include <unordered_set>
#include <utility>
#include <vector>
#include "../Generation/Infinite.h"

// The way on foot from the start to the cave that is the nearest to walk to (what its guardian gives opens the water : the sea never
// keeps it from the player). When the land does not lead to one : sand where the way there meets the water, a ford, FordWidth blocks wide.
// A pure function of the seed, the game only (the Python reference does not know it)
namespace dungeon {
	constexpr int FordWidth = 5;
	struct Ford {
		// The region of the cave, the block its entrance is near
		std::pair<int, int> region;
		std::pair<int, int> end;
		std::unordered_set<std::uint64_t> sand;
		// The blocks of water it crosses
		int water = 0;
		// The way, a block each step (the tests)
		std::vector<std::pair<int, int>> way;
	};
	// (No sand : a cave can be walked to already ; std::nullopt : no cave near enough, FordReach regions)
	constexpr int FordReach = 14;
	class Places;
	std::optional<Ford> FindFord(worldgen::Infinite& infinite, const Places& places);
	// A region has a dungeon (not the one of the start)
	bool Chosen(int rx, int ry, std::int64_t seed);
	// A region has a tower of the storms : one in each square of TowerSquare x TowerSquare, on the land, no other dungeon there, far from
	// the region of the start
	constexpr int TowerSquare = 5;
	constexpr int TowerFar = 2;
	// ("allowed" : the regions it may stand in, none : all)
	bool Tower(worldgen::Infinite& infinite, int rx, int ry, std::pair<int, int> home, const std::function<bool(int, int)>& allowed = {});
}
