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

	// A tile : its place in the chipset (Resources/Dungeon/arbre.png, rows of ChipsetTiles, from FirstColumn)
	enum class Tile { None = -1, Floor = 0, FloorKnot, WallTop, WallFace, Log, Up, Down, Mat, Spring, Mushroom,
		// The top of a wall, its edges inked (+ 1 the floor above, + 2 on the right, + 4 on the left) ; the water of the place (its
		// banks : + 1 above, + 2 on the right, + 4 below, + 8 on the left)
		Edge, Water = Edge + 8,
		// Its own tiles, the tower only (Resources/Dungeon/fleche.png) : floors, faces of walls ; nothing drawn, it blocks, or it does not (its roof)
		Tower = Water + 16, TowerFace = Tower + 5, TowerVoid = TowerFace + 5, TowerClear = TowerVoid + 1,
		// Its own tiles, the cave under the frozen lake only (Resources/Dungeon/lac.png, tools/assets/lake3d.sh ; World/Dungeon/Lake : what the
		// season makes of its water) : ice, the dry bed, the lilies of the spring, the leaves of the autumn (walked on), a frozen cascade (it blocks)
		LakeIce = TowerClear + 1, LakeBed, LakeLily, LakeLeaves, LakeIceWall,
		// Its floors, a look a season, four of each (LakeFloor + 4 season + variant : the first nearly bare), its wall faces a season
		// (LakeFace + season : they block)
		LakeFloor, LakeFace = LakeFloor + 16, LakeEnd = LakeFace + 4 };
	constexpr int TileCount = static_cast<int>(Tile::Water) + 16;
	constexpr int ChipsetTiles = 24; // a row
	constexpr bool IsWater(Tile tile) { return tile >= Tile::Water && tile < Tile::Tower; }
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

	// Where a dungeon is : its names (its maps <id>_<floor>, its game variables <id>_...), the level of its wild chromis, where
	// its exit leads (a map, a block)
	struct Place {
		std::string id;
		int level = 5;
		std::string map;
		int x = 0;
		int y = 0;
		Theme theme;
		// The first one (the region of the start) : the lanterns and the song, its rooms open ; the others draw theirs
		bool first = false;
		// A small dungeon of a land (Places::smalls) : 2 x its land + which one, -1 : none (its door and its guardian tell it : Levels/dungeon.miniska)
		int small = -1;
		// The Croquis whose canvas stands in its rest room (dungeon::CroquisRoom : 1 + a land, the first small dungeon of that land), -1 : none
		int croquis = -1;
	};
	// The puzzles of a dungeon, drawn from its seed : of the small key (0 the pots, 1 the lanterns, 2 the dials, 3 the shells), of the big
	// key (0 the canvases, 1 the song, 2 the crates, 3 the basins) ; rather the ones of its theme (1 time in 2)
	// (nth : of the rooms of a small key, another one each)
	// The four of the game first ; then those of the packs (Theme::smallKeys, bigKeys : 4 + their place), drawn as the others (a pack's are
	// never a theme's own) : without them, the same as ever
	int SmallPuzzle(const Place& place, std::uint64_t seed, int nth = 0);
	int BigPuzzle(const Place& place, std::uint64_t seed);
	constexpr int GameKeyPuzzles = 4;
	// The names of the puzzles of the keys, by their number (the game's : pots lanterns dials shells, canvases song crates basins)
	std::string KeyPuzzleName(const Place& place, int puzzle, bool big);
	// A pack's puzzle of a key (Levels/puzzles/play/<name>.miniska plays it), null : one of the game's
	const Puzzle* KeyPuzzle(const Place& place, int puzzle, bool big);
	// The puzzle of the room of a key (its number : SmallPuzzle, BigPuzzle), -1 : not one ; a pack's there, null : none
	int KeyRoomPuzzle(const Layout& layout, const Place& place, int room);
	const Puzzle* PackKeyPuzzle(const Layout& layout, const Place& place, int room);

	// A room that closes on the player until its wild chromis are beaten (Levels/room.miniska) : 1 room of them in 2
	bool Locks(const Layout& layout, int room);
	// The species of a dungeon : a few of its theme
	std::vector<int> WildOf(const Place& place, std::uint64_t seed);

	// The puzzle of a room (its treasure, or a fight room that does not close) : its index in the puzzles of its theme (Data/Dungeons/puzzles),
	// -1 : none. Not where there are stairs : it fills the room
	int RoomPuzzle(const Layout& layout, const Place& place, int room);

	// The tower : the design of the floor of each room (Menu/tower_floor_<k>.png, a picture of the ground, tools/render3d/scenes/tower_floor.js). The guardians, the
	// rest rooms, the entrance and the puzzles have theirs ; the others : never the one of a neighbour
	std::vector<int> TowerDesigns(const Layout& layout, const Place& place);

	// The room inside its walls, a place for each block (RoomWidth x RoomHeight) : its shape is drawn (corners cut, corridors, a cave,
	// a partition, a lake, colonnades), rather the ones of its theme ; the doors are somewhere along their walls, some of them wide. The
	// rooms of the puzzles, of the guardians and the entrance stay open, their corners cut at most. Its ways and what stands in it can
	// always be walked to
	enum class Ground { Floor, Wall, Water, Pillar, Thing };
	std::vector<Ground> Shape(const Layout& layout, const Place& place, int room);
	// Where a thing stands in its room (the second one : of a fight)
	std::pair<int, int> Spot(const Layout& layout, const Place& place, int room, int which = 0);

	// The traps of a room (Levels/trap.miniska) : lines of blocks across it, between its ways, or between a way and what stands
	// there : the safe ground goes on on both sides, a way or a thing never against one. In the rooms without a puzzle that do not
	// close (a fight, a nest, a treasure) ; 2 lines at most, none when no line cuts the room
	using Line = std::vector<std::pair<int, int>>;
	std::vector<Line> Traps(const Layout& layout, const Place& place, int room);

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
	// The levels of a room's wild chromis (five from the entrance to the boss, however many parts), of its guardians before their grade adds
	// its own (8 a champion, 10 a boss : Mobs/Grade.h) : a small dungeon's 6 below its last part, a masterpiece's MasterBoss above its below
	int RoomLevel(const Layout& layout, const Place& place, int room);
	int ChampionLevel(const Layout& layout, const Place& place, int room);
	int BossLevel(const Layout& layout, const Place& place);
	// The walls of a floor drawn (its middle tiles WallTop, its water Water) : their faces, their edges, the banks
	void FinishWalls(Floor& floor);
	// The roof of a tower (its map <id>_9), a room of its own : round, its parapet all around, nothing beyond (World/Roof shows the land
	// down there). Where the player comes in on it (the stairs down)
	constexpr int RoofFloor = 9;
	constexpr int RoofX = 8, RoofY = 9;
	Floor Roof(const Layout& layout, const Place& place);
	// Every place a player goes to can be walked to, the doors open : empty, else what is wrong. Closed, each door is a wall
	std::string CheckFloors(const Layout& layout, const Place& place, const std::vector<Floor>& floors);
}
