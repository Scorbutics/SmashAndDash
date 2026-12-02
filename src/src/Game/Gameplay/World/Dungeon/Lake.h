#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// The cave under the frozen lake (plain C++, no engine : tools/lake-lab, ctest -R sad_lake ; SCRIPTING.md "The frozen lake") : chambers on
// a few floors, tied by passes ; a pass is a band of what the season makes of the water there, walked in some seasons only. The cave has one
// season, the one of the lake above, changed at its stones (any of them, all four seasons) : the trainer goes back and forth to them.
//   Pool     a shallow basin : its dry bed in summer, ice in winter ; water else
//   Deep     a deep pool : ice in winter only
//   Shelf    a ledge the water reaches in spring only (its lilies float level with it)
//   Drift    a channel the leaves of autumn fill (a raft)
//   Icefall  a cascade, frozen in winter : a wall then ; else walked under
// Never stuck : the season only changes at a stone, the trainer came where it is in the season it has ; the stone there gives it back.
namespace lake {
	enum Season { Spring = 0, Summer = 1, Autumn = 2, Winter = 3 };
	constexpr int Seasons = 4;

	// (Crystal : a cluster of ice crystals standing in a chamber, a wall)
	enum class Cell : char { Rock = '#', Floor = '.', Pool = 'p', Deep = 'd', Shelf = 's', Drift = 'a', Icefall = 'i', Up = '<', Down = '>', Stone = 'S',
		Entry = 'E', Goal = 'G', Crystal = 'c' };
	bool Walk(Cell cell, int season);
	// What a cell is drawn as in a season (Floor : walked, Water, Ice, Bed, Lily, Leaves, IceWall)
	enum class Look { Rock, Floor, Water, Ice, Bed, Lily, Leaves, IceWall, Crystal };
	Look LookOf(Cell cell, int season);

	struct Chamber {
		int floor = 0;
		int x = 0, y = 0;
		bool stone = false;
	};
	struct Pass {
		int a = 0, b = 0;
		Cell kind = Cell::Floor;
		// Between two floors (a and b at the same place of the grid) : its stairs, always walked
		bool stairs = false;
	};
	constexpr int GridWidth = 3, GridHeight = 2, Floors = 3;
	struct Plan {
		std::uint64_t seed = 0;
		std::vector<Chamber> chambers;
		std::vector<Pass> passes;
		// The chamber the mouth leads to (floor 0), the one of the bottom (the frozen pool, its master)
		int entry = 0, goal = 0;
		int at(int floor, int x, int y) const { return (floor * GridHeight + y) * GridWidth + x; }
	};
	// Its plan, drawn from its seed : the fewest changes of season to the bottom are at least "least", whatever the season the trainer
	// comes in with (not the winter : the lake is closed then) ; every chamber reached
	Plan Make(std::uint64_t seed, int least = 3);

	// The way of fewest changes of season from the entry in the season "start" to the chamber "to" (-1 : the goal) : the seasons set, one
	// after another (empty : none needed) ; nullopt : never reached
	struct Way {
		std::vector<int> seasons;
		std::vector<int> chambers;
	};
	std::optional<Way> Solve(const Plan& plan, int start, int to = -1);

	// The blocks of a floor : chambers of ChamberWidth x ChamberHeight (their corners rock : a cave), Gap blocks of rock between them, a block
	// around ; a pass PassWidth wide across that rock, all of it its band ; its stairs, its stones, the entry, the goal (the middle of the
	// frozen pool of the bottom) ; clusters of crystals in some chambers, never on a way (by a corner, off its passes, its stairs, its stone)
	constexpr int ChamberWidth = 11, ChamberHeight = 9, PassWidth = 3, Gap = 3;
	constexpr int FloorWidth = 2 + GridWidth * ChamberWidth + (GridWidth - 1) * Gap, FloorHeight = 2 + GridHeight * ChamberHeight + (GridHeight - 1) * Gap;
	struct Blocks {
		int width = FloorWidth, height = FloorHeight;
		std::vector<Cell> cells;
		Cell at(int x, int y) const { return x < 0 || y < 0 || x >= width || y >= height ? Cell::Rock : cells[static_cast<std::size_t>(y * width + x)]; }
	};
	Blocks Draw(const Plan& plan, int floor);
	// A block of a chamber : its middle, the place of its stone, of its stairs
	struct Spot {
		int x = 0, y = 0;
	};
	Spot Middle(const Plan& plan, int chamber);
	Spot StoneSpot(const Plan& plan, int chamber);
	Spot StairsSpot(const Plan& plan, int chamber, bool down);

	// The same way on the blocks (each floor, its stairs, its stones) : the fewest changes of season, -1 never ; it must agree with Solve
	int SolveBlocks(const Plan& plan, int start);
	// That way, as what a player does (the tools : tools/case lake) : "stone <floor> <x> <y> <season>" (the block beside a stone, walked to,
	// then the season set there), "stairs <floor> <x> <y>" (walked onto), "goal <x> <y>" (on the last floor) ; empty : no way
	std::vector<std::string> WayBlocks(const Plan& plan, int start);
	// A floor in a season, as text (the letters of Cell, the walked ones as '.', the others '#' ; Look : ~ water, = ice, , bed)
	std::string Text(const Plan& plan, int floor, int season);
}
