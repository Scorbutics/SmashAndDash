#pragma once
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include "../Generation/Infinite.h"

// The moats : the entrance of a cave stands on an island, a ring of shallow water around it. It dries in summer, freezes in winter, a
// boat crosses it ; the region of a cave is in spring or autumn until it is changed (a seed of season : Levels/seed.miniska). Open
// ground off the roads and the villages ; none when there is no such place. The game only (the Python reference does not know it)
namespace dungeon {
	// The island, the water, the flat ground around (blocks from the middle)
	constexpr int MoatIsland = 4;
	constexpr int MoatWater = 8;
	constexpr int MoatGround = 11;
	// The middle of the moat of a region (the block of the entrance), from a world as the seed makes it (no ford, no moat : "plain")
	class Places;
	std::optional<worldgen::Block> MoatOf(worldgen::Infinite& plain, const Places& places, int rx, int ry);
	// The cave of a region, not the dungeon of the start
	bool CaveRegion(worldgen::Infinite& plain, const Places& places, int rx, int ry);
	// Where the world keeps it, for the seasons (World/WorldStreamer)
	std::string MoatFile(int rx, int ry);
	// The frozen lake (SCRIPTING.md "The frozen lake") : an islet (the mouth of its cave), its water, the flat ground around
	constexpr int LakeIsland = 3;
	constexpr int LakeWater = 14;
	constexpr int LakeGround = 17;
	// Its place in a region : open ground off the roads and the villages, "keep" says yes to each block of it (the Beyond, away from the
	// paper) ; none when there is no such place
	std::optional<worldgen::Pond> LakeSite(worldgen::Infinite& plain, int rx, int ry, const std::function<bool(int, int)>& keep);
	// A blank hole (SCRIPTING.md "The blank holes") : its core of bare paper (walked on), the colours sucked around it ; on open land, off the roads
	// and the villages, "keep" says yes to each block of it
	constexpr int HoleCore = 4;
	constexpr int HoleRadius = 10;
	std::optional<worldgen::Block> HoleSite(worldgen::Infinite& plain, int rx, int ry, const std::function<bool(int, int)>& keep);
}
