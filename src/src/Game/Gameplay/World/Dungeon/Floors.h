#pragma once
#include <string>
#include <utility>
#include <vector>
#include "Layout.h"

// The floors of a dungeon as maps (plain C++ : ctest -R sad_dungeon) : a map a floor, its rooms RoomWidth x RoomHeight blocks,
// their walls, the openings of the doors (one block : what closes them is a character, Levels/dungeon.miniska), the stairs,
// what stands in the rooms. Their chipset is not generated : Resources/Dungeon (tools/assets/dungeon3d.sh).
namespace dungeon {
	constexpr int RoomWidth = 17;
	constexpr int RoomHeight = 13;

	// A tile : its place in the chipset (Resources/Dungeon/arbre.png, a row, from FirstColumn)
	enum class Tile { None = -1, Floor = 0, FloorKnot, WallTop, WallFace, Log, Up, Down, Mat, Spring, Mushroom };
	constexpr int TileCount = 10;
	// The first column of the tiles : the columns before are the water of every chipset (Generation/Chipset InWaterRegion), a
	// wall there would be water for the game
	constexpr int FirstColumn = 6;
	// It blocks
	bool Solid(Tile tile);

	struct Floor {
		std::string name;
		int width = 0;
		int height = 0;
		std::vector<Tile> base, middle; // the walls in the middle one
		std::vector<std::string> events;
		bool walk(int x, int y) const;
	};

	// Where a dungeon is : its names (its maps <id>_<floor>, its game variables <id>_...), the level of its wild Pokemon, where
	// its exit leads (a map, a block)
	struct Place {
		std::string id;
		int level = 5;
		std::string map;
		int x = 0;
		int y = 0;
		Theme theme = GiantTree();
		// The first one (the region of the start) : the lanterns and the song, its rooms open ; the others draw theirs
		bool first = false;
	};
	// The puzzles of a dungeon, drawn from its seed : of the small key (0 the pots, 1 the lanterns, 2 the dials, 3 the shells), of the big
	// key (0 the canvases, 1 the song, 2 the crates, 3 the basins) ; rather the ones of its theme (1 time in 2)
	int SmallPuzzle(const Place& place, std::uint64_t seed);
	int BigPuzzle(const Place& place, std::uint64_t seed);
	// What stands in a room, its walls inside : the blocks (x + 100 y, of the room) that block, symmetrical ; never on the ways (the doors,
	// the stairs, the middle), never a corner that cannot be walked to
	std::vector<int> Inside(std::uint64_t seed, int room);

	// The puzzles : the lanterns of a room (a bit each, lit), what touching one changes ; the song of the flowers (its notes,
	// 1 to 3, as the digits of a number). Levels/dungeon.miniska plays them
	constexpr int Lanterns = 5;
	constexpr int SongLength = 4;
	int LanternStart(std::uint64_t seed, int room);
	int Touch(int lantern);
	int Song(std::uint64_t seed, int room);

	// The puzzles of the other themes (the room of the big key). The forge : crates pushed onto plates, inside the room (PushX.. : never
	// along its walls, where the player walks around them) ; blocks of the room, x + 100 y, the crates then their plates
	constexpr int Crates = 3;
	constexpr int PushLeft = 2, PushRight = RoomWidth - 3, PushTop = 6, PushBottom = RoomHeight - 4;
	std::vector<int> CratePlan(std::uint64_t seed, int room);
	// The cave : basins of 8, 5 and 3, the first one full ; what the big one is to hold
	constexpr int Basins = 3;
	int BasinGoal(std::uint64_t seed, int room);
	// The workshop : 3 x 3 canvases painted in one stroke, side by side, from this one (a corner or the middle : else it cannot be)
	constexpr int Canvases = 9;
	int FirstCanvas(std::uint64_t seed, int room);

	// The room of the small key, in the other themes. The forge : three dials (1 to 4) to set, as the digits of a number, not 111 as
	// they start ; the cave : six shells, three pairs (1 to 3), the digits from the first ; the workshop : three colours to mix, by the
	// pot (0 red, 1 yellow, 2 blue) left out of each
	int DialCode(std::uint64_t seed, int room);
	int ShellPlan(std::uint64_t seed, int room);
	int MixPlan(std::uint64_t seed, int room);

	// The block the player comes in on, by the entrance (floor 0)
	std::pair<int, int> Start(const Layout& layout);
	std::vector<Floor> Build(const Layout& layout, const Place& place);
	// Every place a player goes to can be walked to, the doors open : empty, else what is wrong. Closed, each door is a wall
	std::string CheckFloors(const Layout& layout, const std::vector<Floor>& floors);
}
