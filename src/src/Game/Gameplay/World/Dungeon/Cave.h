#pragma once
#include <string>
#include "Floors.h"
#include "Ghosts.h"

// The haunted cave (the Etude of the Forges and the Pinceaux : SCRIPTING.md "The Etudes") : its rooms of ghosts as floors of the dungeons
// (dungeon::WriteFloor, the tiles of the cave "grotte"). What stands there is Levels/cave.miniska ; their ghosts move by World/Haunt.
namespace dungeon {
	// A room of ghosts (ghosts::Make of its seed : the same room the game plays) as a floor named "name" : its walls, its door below (back to
	// "outMap" "outX" "outY"), the event that starts it (Levels/cave_room.miniska, room, <seed>, <count>, 0, 0, <outlines> : 1 drawn)
	Floor GhostFloor(std::uint32_t seed, int count, const std::string& name, const std::string& outMap, int outX, int outY, bool outlines);
}
