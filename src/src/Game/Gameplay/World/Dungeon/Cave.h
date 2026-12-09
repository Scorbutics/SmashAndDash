#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "Floors.h"
#include "Ghosts.h"

// The haunted cave (the Etude of the Forges and the Pinceaux : SCRIPTING.md "The Etudes") : three rooms of ghosts as floors of the dungeons
// (dungeon::WriteFloor, the tiles of the cave "grotte"), crossed either way : the room of the Forges, its heart (three ghosts, the bigger one
// its heart, Data/Roster/roles.miniska GhostHeart ; a stone of the crossing : its season painted again there), the room of the Pinceaux. What stands there is Levels/cave_room.miniska
// and Levels/cave.miniska ; their ghosts move by World/Haunt ; its mouths Levels/cave_mouth.miniska.
namespace dungeon {
	// A room of ghosts (ghosts::Make of its seed : the same room the game plays) as a floor named "name" : its walls, its two doors (the middle
	// of its bottom and of its top edge : the events "bottom" and "top", trigger 2), what starts it as it comes (Levels/cave_room.miniska,
	// room, <seed>, <count>, 0, 0, <level>, <heart> : 1 the heart) and "more" (events of its own)
	Floor GhostFloor(std::uint32_t seed, int count, const std::string& name, const std::string& bottom, const std::string& top, int level, bool heart,
		const std::vector<std::string>& more = {});

	// Where the trainer comes out of a mouth : a block of a chunk of the world (its map, the block in it)
	struct Mouth {
		std::string map;
		int x = 0, y = 0;
	};
	// The rooms come in order from the mouth of the Forges : CaveRoom(k, 0) the room of the Forges, 1 its heart, 2 the room of the Pinceaux
	std::string CaveRoom(int k, int n);
	constexpr int CaveRooms = 3;
	// The floors of the haunted cave of the crossing k (its seeds from "seed"), its chromis of "level" ; "forges", "pinceaux" : out of each
	// mouth ; "tints" : of the crossing (its stone in the heart : Levels/crossing.miniska) ; "stroke" : the Carnet mark when crossed
	std::vector<Floor> HauntedCave(int k, std::uint64_t seed, int level, const Mouth& forges, const Mouth& pinceaux, int tints, const std::string& stroke);
	// Where a mouth leads (side 0 : the one of the Forges, into the bottom of its room ; 1 : the one of the Pinceaux, into the top of its
	// room) : "<map>, <x>, <y>"
	std::string CaveEntry(int k, std::uint64_t seed, int side);
	// The seeds of its rooms (ghost-lab : solved from both doors, of a fair length)
	extern const std::vector<std::uint32_t> CaveRoomSeeds;
	extern const std::vector<std::uint32_t> CaveHeartSeeds;
	constexpr int RoomGhosts = 2, HeartGhosts = 3;
}
