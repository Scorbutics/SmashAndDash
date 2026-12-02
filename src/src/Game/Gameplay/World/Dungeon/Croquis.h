#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include "../Generation/Layers.h"
#include "Floors.h"

// The Croquis : small places of the painted world, one room, one idea (2 to 3 minutes). The first one, in the valley of the start : the
// bridges ("la passerelle") : gaps of bare paper across the room, bridges sketched over them, painted with the strokes the trainer has
// (painted, it exists ; sketched, it does not) ; a pot of paint gives some back. What stands there is Levels/croquis.miniska ; its room a
// floor of the dungeons (dungeon::WriteFloor, the workshop's tiles), entered by a white canvas standing in the valley.
namespace dungeon {
	// Its name (its map, its game variables croquis_...)
	constexpr const char* CroquisId = "w_croquis";
	constexpr int CroquisWidth = 16;
	constexpr int CroquisHeight = 13;

	// Its room : "outMap", "outX", "outY" where its door leads (a block of that map)
	Floor CroquisRoom(const std::string& outMap, int outX, int outY);
	// Where its canvas stands : open ground of the region of the start, a short walk from the village ("start" : a block of it), away
	// from the paper ("open" : World/Borders) ; none : no place for it
	std::optional<worldgen::Block> CroquisSite(const worldgen::World& world, std::int64_t seed, int rx, int ry, std::pair<int, int> start, const std::function<bool(int, int)>& open);
	// The event of its canvas, in the chunk of its site (else : "")
	std::string CroquisEntrance(const worldgen::Block& site, int cx, int cy);
}
