#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <tuple>
#include <vector>
#include "../Generation/Layers.h"
#include "Floors.h"

// The Croquis : small places of the painted world, one room, one idea (2 to 3 minutes) : gaps of bare paper across a room, bridges sketched
// over them (sketched, a bridge is not there ; painted, it is), painted with the strokes of the brush the trainer has ; pots of paint give
// some back. What stands there is Levels/croquis.miniska ; their rooms floors of the dungeons (dungeon::WriteFloor, the workshop's tiles),
// entered by a white canvas standing outdoors. The first one, in the valley ("la passerelle") : it teaches the run ; one in each land, a
// short walk from where the valley comes in : it teaches the tint of the next land around the valley (Racines, Forges, Pinceaux, Marees,
// Racines). Their plans are solved by tools/croquis/solve.py (one way each, its dead ends).
namespace dungeon {
	// The rooms : 0 the valley, 1 + a land (borders::Land : the base's 0 the Pinceaux .. 3 the Marees ; a land of a pack : the room of the base
	// faction it is like, borders::Like) ; the base's rooms
	constexpr int CroquisCount = 5;
	// The map of a room (the valley's : w_croquis, its game variables croquis_... ; the others w_croquis_<id>, croquis<id>_...)
	std::string CroquisMap(int id);
	constexpr int CroquisWidth = 16;
	constexpr int CroquisHeight = 13;

	struct CroquisPlan {
		// Its rows : "#" a wall, "." the floor, "~" a gap of bare paper (the floor under it), a letter a bridge sketched over a gap, "D"
		// the door
		std::vector<std::string> rows;
		// Its bridges, in order (their letters) ; the easel of each (the block it stands on), its pots (a block, what it gives), its canvas
		std::string bridges;
		std::vector<worldgen::Block> easels;
		std::vector<std::tuple<int, int, int>> pots;
		worldgen::Block canvas;
		// The strokes at the start ; the season it teaches (-1 : the run)
		int strokes = 1;
		int teaches = -1;
	};
	CroquisPlan CroquisPlanOf(int id);
	// The season the Croquis of a land teaches : the tint of the next land around the valley (Lands.h Around)
	int CroquisTeaches(int land);

	// Its room : "outMap", "outX", "outY" where its door leads (a block of that map)
	Floor CroquisRoom(int id, const std::string& outMap, int outX, int outY);
	// Where the canvas of the valley stands : open ground of the region of the start, a short walk from the village ("start" : a block
	// of it), away from the paper ("open" : World/Borders) ; none : no place for it
	std::optional<worldgen::Block> CroquisSite(const worldgen::World& world, std::int64_t seed, int rx, int ry, std::pair<int, int> start, const std::function<bool(int, int)>& open);
	// Where the canvas of a land stands : open ground of the region rx ry, the nearest to "near" (where the valley comes into the land : 8 to
	// 30 blocks, in sight of it),
	// "accept" (in the land, away from its paper) ; none : no place for it
	std::optional<worldgen::Block> CroquisSiteNear(const worldgen::World& world, std::int64_t seed, int rx, int ry, std::pair<int, int> near, const std::function<bool(int, int)>& accept);
	// The event of its canvas, in the chunk of its site (else : "")
	std::string CroquisEntrance(int id, const worldgen::Block& site, int cx, int cy);
	// Its canvas on the block x y of a map (a floor of a small dungeon : the Croquis of a land stands in the rest room of its first one) : the
	// call of its event
	std::string CroquisEvent(int id, int x, int y);
}
