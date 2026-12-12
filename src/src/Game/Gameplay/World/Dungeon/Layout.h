#pragma once
#include <optional>
#include <array>
#include <cstdint>
#include <map>
#include <istream>
#include <string>
#include <vector>
#include "../Borders/Lands.h"

// The plan of a dungeon (plain C++, no engine : ctest -R sad_dungeon, tools/dungeon), a pure function of its seed : rooms on
// the cells of a few floors, tied by doors. Some doors are locked ; what opens one is always reached before it :
//   Key      a small key, found in a room, used up by one door (any of them)
//   Type     an obstacle a chromis of a type of the team clears (Feu : brambles, Eau : a dry basin...). A chromis of that
//            type lives in a room before it (Nest) : the dungeon is finished with any team. Or, in a masterpiece, an ability of its land
//            (its type the ability's name, "breaks" ; Levels/abilities.miniska) : the tool its small dungeons gave (held : they open it)
//            and a chromis of the type the ability asks for (HelperOf : its nest before it, as for a type ; none for some)
//   Champion the door behind the champion : it opens once beaten
//   Boss     the door of the boss : its big key
//   Bar      a shortcut, barred : it is opened from the side of `to`, then it stays so
// The story is drawn too : how many locks and in which order, where what opens them is, the floors (2 to 5), the wings (a treasure
// behind an obstacle, not on the way), the shortcuts, the loops. The first dungeon of a world keeps the simple one.
namespace dungeon {
	enum class RoomKind { Entrance, Fight, Nest, Key, Treasure, Rest, Champion, BossKey, Boss };
	enum class Lock { None, Key, Type, Champion, Boss, Bar };

	struct Room {
		int floor = 0;
		int x = 0;
		int y = 0;
		RoomKind kind = RoomKind::Fight;
		// Nest : the type of the chromis that lives there
		std::string type;
		// The part of the dungeon it is in : 0 from the entrance, one more behind each lock of the way to the boss
		int part = 0;
		// Off the way to the boss
		bool wing = false;
	};

	struct Door {
		int from = 0;
		int to = 0;
		Lock lock = Lock::None;
		std::string type;
		// Between two floors
		bool stairs = false;
	};

	struct Layout {
		std::uint64_t seed = 0;
		std::vector<Room> rooms;
		std::vector<Door> doors;
		int entrance = 0;
		int boss = 0;
		int floors = 0;
		// The part of the boss
		int parts = 0;
		// A small dungeon of a land (GenerateSmall)
		bool small = false;
	};

	// A guardian : its species, the levels it stands below the ones of its place (its grade adds its own : 8 a champion, 10 a boss)
	struct Guardian {
		int species = 0;
		int below = 0;
	};

	// The base factions and their kinds (0 .. 3 the base's lands, 4 the tower : a land of a pack borrows the kind of one, borders::Like)
	constexpr int Factions = 5;
	// The kind of the theme of a base faction (Data/World/factions masterpiece : Data/Dungeons/<kind>.ini), "" : none in play
	std::string KindOf(int faction);
	// The file of a dungeon <world>/<id>.landmark (DungeonFiles Write) : "<x> <y> [<theme>] [land=<land>]" : the kind of a pack it is (Data/Dungeons/<theme>.ini), the land it
	// belongs to when it is not that of its kind (a land of a pack borrowing a kind of the base : its LIKE)
	struct Landmark {
		int x = 0;
		int y = 0;
		std::string theme;
		int land = -1;
	};
	std::optional<Landmark> ReadLandmark(std::istream& in);
	// The land of a dungeon of the kind "kind" (w_<kind>_...) : its landmark's when it says one, else the base faction of that kind (0 to 3,
	// KindOf), -1 : none
	int LandOfKind(const std::string& kind, const Landmark& landmark);

	// What a theme asks for : its types of obstacles, its size ; its content is data (Catalog.h)
	// A puzzle of the rooms (Data/Dungeons/puzzles/<name>.ini, a pack adds its own : the folder is merged) : its rules
	// Levels/puzzles/<name>.miniska, its room Levels/puzzles/play/<name>.miniska
	struct Puzzle {
		std::string name;
		// Where its chest stands, in the blocks of the room
		int spotX = 8;
		int spotY = 7;
		// It digs pits : kept with its chunk as traps (ChunkEntities)
		bool pits = false;
		// Its chest stays sealed until it is solved (Levels/dungeon.miniska chest)
		bool sealed = false;
		// A puzzle of a key (key=small, key=big) : in the room of a small key, of the big key, its key caged on its spot until it is solved (no
		// chest) ; drawn among the key puzzles of the game (Floors.h SmallPuzzle), never named by a theme. Empty : a puzzle of the rooms
		std::string key;
	};

	struct Theme {
		std::string name;
		// Its maps w_<kind>_<rx>_<ry>_<floor>, its chipset Resources/Dungeon/<kind>.png, its landmark Menu/landmarks/<kind>.png
		std::string kind;
		// Another chipset than its kind's (Resources/Dungeon/<chipset>.png ; the ice cave : the frozen lake's), empty : its kind's
		std::string chipset;
		// Its faction (Levels/faction.miniska) : a land (its number : Data/World/lands.miniska), borders::Tower()
		// (the base's 4) : the tower, nobody's. In the Catalog : the base faction (KindOf) ; Catalog::of : the faction asked for
		int faction = 1;
		// The species of the nest of each type
		std::map<std::string, int> nests;
		// What is met in its rooms
		std::vector<int> wild;
		// (Drawn from the seed)
		std::vector<Guardian> champions, bosses;
		std::vector<std::string> types;
		// The puzzles of its rooms, one after the other (Data/Dungeons/puzzles)
		std::vector<Puzzle> puzzles;
		// The puzzles of the keys (Data/Dungeons/puzzles key=small, key=big : the same in every theme) : those a base faction names, by its
		// number (Data/World/factions key_small=, key_big=), and the others, by name, drawn after them (Floors.h SmallPuzzle)
		std::array<std::optional<Puzzle>, 4> baseSmall, baseBig;
		std::vector<Puzzle> smallKeys, bigKeys;
		// The abilities its masterpiece asks for : the two its land's small dungeons teach (Data/World/factions tools=)
		std::vector<std::string> abilities;
		int width = 4;
		int height = 3;
		// A kind of a pack (Data/Dungeons/<name>.ini with like=<kind>) : its name ; it plays as the kind it is like (its maps w_<kind>_..., its
		// rules, its faction), with its own creatures, puzzles, abilities, chipset (Resources/Dungeon/<name>.png), landmark
		// (Menu/landmarks/<name>.png) and texts ; share= the dungeons of that kind in the Beyond it takes, in percent. "" : a kind of the game
		std::string variant;
		int share = 0;
		// (masterpiece=true : it is the masterpiece of the land of its faction, in place of the game's ; the dungeon of the start for the kind of the home land)
		bool masterpiece = false;
		// Where the masterpiece of the home land (lands.miniska HOME) stands, the first the world meets : "valley" (the region of the start,
		// when there is a valley), "land" (its own land, as the others) ; none : valley, then land (dungeon::HomeInValley)
		std::vector<std::string> where;
		// (small= : the small dungeons of the lands of that kind's theme it takes, in percent, Menu/landmarks/<name>_petit.png ; like=fleche : the
		// towers of the storms, share= of them, never the white tower)
		int small = 0;
	};
	// An ability of a pack (Data/Dungeons/abilities/<name>.ini : type= the chromis that help, its nest ; sprite= its obstacle,
	// Sprites/Charsets/pnj<sprite>.png ; tool= its item, for the tools) : opened by its script, Levels/abilities/<name>.miniska
	struct PackAbility {
		std::string name, type;
		int sprite = 0;
		int tool = 0;
	};
	// The abilities of the packs (LoadCatalog : <folder>/abilities), by name ; an ability of a pack, none
	void UsePackAbilities(std::map<std::string, PackAbility> abilities);
	std::optional<PackAbility> PackAbilityOf(const std::string& name);
	// The abilities of the dungeons (Levels/abilities.miniska ; the packs' too) and the type of chromis each asks for : its nest ("" : the tool alone)
	bool IsAbility(const std::string& obstacle);
	// Who clears an obstacle : the type of its nest ("" : nobody needed)
	std::string HelperOf(const std::string& obstacle);
	// The faction of a region (a land : the same as Levels/faction.miniska factionOf)
	int FactionOf(int rx, int ry);

	Guardian ChampionOf(const Theme& theme, std::uint64_t seed);
	Guardian BossOf(const Theme& theme, std::uint64_t seed);

	// first : the first dungeon of a world, the simple story (a key, two obstacles, a champion, three floors)
	Layout Generate(const Theme& theme, std::uint64_t seed, bool first = false);
	// A small dungeon of a land (the design, "Inside a land" : about 15 minutes) : 2 floors, a small key, an obstacle of a type up the stairs,
	// its guardian at the end behind an open door (no champion, no big key), a rest, a treasure
	Layout GenerateSmall(const Theme& theme, std::uint64_t seed);

	// Plays it with a team of no useful type, as a player who wanders : empty when the boss is reached whatever the doors the
	// keys are used on (a dungeon is never stuck) and every room can be visited, else what is wrong
	std::string Check(const Theme& theme, const Layout& layout);
	// Its floors as text
	std::string Draw(const Layout& layout);
}
