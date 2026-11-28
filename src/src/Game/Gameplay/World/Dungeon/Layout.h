#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// The plan of a dungeon (plain C++, no engine : ctest -R sad_dungeon, tools/dungeon), a pure function of its seed : rooms on
// the cells of a few floors, tied by doors. Some doors are locked ; what opens one is always reached before it :
//   Key      a small key, found in a room, used up by one door (any of them)
//   Type     an obstacle a Pokemon of a type of the team clears (Feu : brambles, Eau : a dry basin...). A Pokemon of that
//            type lives in a room before it (Nest) : the dungeon is finished with any team
//   Champion the door behind the champion : it opens once beaten
//   Boss     the door of the boss : its big key
namespace dungeon {
	enum class RoomKind { Entrance, Fight, Nest, Key, Treasure, Rest, Champion, BossKey, Boss };
	enum class Lock { None, Key, Type, Champion, Boss };

	struct Room {
		int floor = 0;
		int x = 0;
		int y = 0;
		RoomKind kind = RoomKind::Fight;
		// Nest : the type of the Pokemon that lives there
		std::string type;
		// The part of the dungeon it is in : 0 from the entrance, one more behind each lock of the way to the boss
		int part = 0;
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
	};

	// What a theme asks for : its types of obstacles, its size
	struct Theme {
		std::string name;
		std::vector<std::string> types;
		int floors = 3;
		int width = 4;
		int height = 3;
		// The rooms of each part, at least and at most
		int partMin = 3;
		int partMax = 4;
	};
	Theme GiantTree();

	Layout Generate(const Theme& theme, std::uint64_t seed);

	// Plays it with a team of no useful type, as a player who wanders : empty when the boss is reached whatever the doors the
	// keys are used on (a dungeon is never stuck) and every room can be visited, else what is wrong
	std::string Check(const Theme& theme, const Layout& layout);
	// Its floors as text
	std::string Draw(const Layout& layout);
}
