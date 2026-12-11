#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// The cities (SCRIPTING.md "The cities") : a village of a land made a city, its capital (the village of that land nearest its middle whose
// biome has city=<name>, Data/World/biomes.ini). Its plan is a script's, Data/World/cities/<name>.miniska (a pack brings its own) : told its
// site, it draws its plan with the verbs of "bind:world.city" (src/scripts/world.city.miniska : the blocks of the city, their levels, their
// pavings, its stairs, its buildings (the structures of the packs, [Structure <name>]), the pieces of its plazas, its gate). The generator
// checks the plan (CheckCity) and builds it : the terrain of its terraces, its tiles, its rooms. Plain C++ : who runs the scripts registers
// itself (World/Hooks/ScriptHooks.cpp, as the hooks of the regions) ; a program that does not link it has no city.
namespace worldgen {
	struct Building;

	// What a block of a city is
	enum class CityCell : std::uint8_t {
		Out,      // not in it
		Garden,   // grass, a hedge, a tree...
		Street,   // walked on : its streets, the promenades, its gate
		Plaza,
		Stairs,   // the stair of a street down a terrace (its block above the face)
		Wall,     // the face of a terrace below a promenade (the cliff, the foot under it)
		Building, // a building, a piece of a plaza, the temple
		Hedge,    // the line of a street not in the maze : a hedge
	};
	// Its name in the scripts (garden, street, plaza, stairs, wall, building, hedge, out) ; throws : none
	CityCell CityCellNamed(const std::string& name);
	const char* CityCellName(CityCell cell);

	struct CityPlan {
		std::string style;
		int x0 = 0, y0 = 0, width = 0, height = 0;
		std::vector<CityCell> cells;
		std::vector<std::uint8_t> levels;
		// The paving of each block walked on (an index in "pavings" ; 255 : none)
		std::vector<std::uint8_t> paving;
		std::vector<std::string> pavings;
		// Its stairs (the blocks above their faces), its buildings (Villages.h Building : the structures, their doors), the pieces of its plazas
		// (their top left), its gate (the block outside its south edge the roads come to), its middle (the main plaza)
		std::vector<std::pair<int, int>> stairs;
		std::vector<Building> buildings;
		struct Piece {
			std::string structure;
			int x0 = 0, y0 = 0;
		};
		std::vector<Piece> pieces;
		std::pair<int, int> gate, middle;
		// The lamps along its streets (City.lamps : a city lights its streets with its own pieces) : the game's iron lamps, or a structure of
		// its land 1 block wide, its foot where the lamp would stand (City.lamp)
		bool lamps = true;
		std::string lamp;

		bool inside(int x, int y) const { return x0 <= x && x < x0 + width && y0 <= y && y < y0 + height; }
		CityCell cell(int x, int y) const { return inside(x, y) ? cells[index(x, y)] : CityCell::Out; }
		int level(int x, int y) const { return inside(x, y) ? levels[index(x, y)] : 0; }
		// The paving of a block ("" : none)
		const std::string& pavingAt(int x, int y) const;
		bool walked(int x, int y) const {
			const auto c = cell(x, y);
			return c == CityCell::Street || c == CityCell::Plaza || c == CityCell::Stairs;
		}
		std::size_t index(int x, int y) const { return static_cast<std::size_t>(y - y0) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x - x0); }
	};

	// The largest city (blocks a side) : the villages around keep away from it
	constexpr int CityMost = 96;
	// The script of a city
	std::string CityScript(const std::string& city);

	// What a plan must be, else the fault ("" : none) : inside CityMost ; each building's door on a block walked on (or the row below it),
	// its blocks Building ; each stair a block Stairs whose level is one more than the block below it ; its gate out of its south edge, below
	// a block walked on ; the pavings drawn
	std::string CheckCity(const CityPlan& plan);

	// What a city is told : its name (biomes.ini city=), its site (the block of its village), the seed of its cell, its land
	struct CitySite {
		std::string city;
		int x = 0, y = 0;
		std::int64_t seed = 0;
		std::string land;
	};
	// Who plans the cities : the plan of the script, null when it fails (its fault in "error") ; a pure function of the site
	using CityPlanner = std::function<std::shared_ptr<const CityPlan>(const CitySite& site, std::string& error)>;
	void SetCityPlanner(CityPlanner planner);
	// The plan of a city, checked (null : no planner, or its plan failed or is not right : told once in CityErrors)
	std::shared_ptr<const CityPlan> PlanCity(const CitySite& site);
	// The faults since the last call
	std::vector<std::string> CityErrors();
}
