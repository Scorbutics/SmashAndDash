#pragma once
#include <string>
#include <vector>
#include "Cave.h"
#include "Floors.h"
#include "Lake.h"

// The cave under the frozen lake as floors of the dungeons (World/Dungeon/Lake its plan ; dungeon::WriteFloor, its chipset "lac") : each
// floor once a season, the map of the season of the lake (w_lac_<floor>_<season> : the stones of Levels/lake.miniska change the season and
// enter the map of that one where the trainer stands). Its stairs, its stones, its way out, its bottom are events of Levels/lake.miniska.
namespace dungeon {
	std::string LakeMap(int floor, int season);
	// Its floors, all of them in all the seasons : its wild chromis of "level" ; "mouth" : where its way out leads ; (rx, ry) the region of
	// the lake (its season, the variable season_<rx>_<ry>)
	std::vector<Floor> LakeFloors(const lake::Plan& plan, int level, const Mouth& mouth, int rx, int ry);
	// Where the mouth leads in : "<map of the season>, <x>, <y>" (the map of the season given)
	std::string LakeEntry(const lake::Plan& plan, int season);
	// The plan of the lake of a world
	lake::Plan LakePlan(std::uint64_t seed);
}
