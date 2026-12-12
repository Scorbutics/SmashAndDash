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

	// A tile : its place in the chipset (Resources/Dungeon/<kind>.png, rows of ChipsetTiles, from FirstColumn)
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
		// The first one (the region of the start) : the puzzles of the keys of its faction, its rooms open ; the others draw theirs
		bool first = false;
		// A small dungeon of a land (Places::smalls) : 2 x its land + which one, -1 : none (its door and its guardian tell it : Levels/dungeon.miniska)
		int small = -1;
		// The Croquis whose canvas stands in its rest room (dungeon::CroquisRoom : 1 + a land, the first small dungeon of that land), -1 : none
		int croquis = -1;
	};
	// The puzzles of a dungeon, drawn from its seed : of the small key, of the big key, those of the base factions by their number (Data/World/
	// factions key_small, key_big) ; rather the ones of its theme (1 time in 2)
	// (nth : of the rooms of a small key, another one each)
	// Those of the base factions first, by their number (Theme::baseSmall, baseBig) ; then the others (Theme::smallKeys, bigKeys : 4 + their
	// place), drawn as the others (never a theme's own)
	int SmallPuzzle(const Place& place, std::uint64_t seed, int nth = 0);
	int BigPuzzle(const Place& place, std::uint64_t seed);
	constexpr int GameKeyPuzzles = 4;
	// The puzzle of a key by its number (Levels/puzzles/play/<name>.miniska plays it ; a base faction not in play : the next one there is),
	// null : none at all
	const Puzzle* KeyPuzzle(const Place& place, int puzzle, bool big);
	// The puzzle of the room of a key (its number : SmallPuzzle, BigPuzzle), -1 : not one ; its puzzle, null : none
	int KeyRoomPuzzle(const Layout& layout, const Place& place, int room);
	const Puzzle* KeyRoomPuzzleOf(const Layout& layout, const Place& place, int room);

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
