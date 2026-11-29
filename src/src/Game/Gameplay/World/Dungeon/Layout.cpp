#include "Layout.h"
#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

namespace {
	using namespace dungeon;

	// SplitMix64 : the same numbers on every platform (not the distributions of the standard library)
	struct Random {
		std::uint64_t state;
		std::uint64_t next() {
			state += 0x9E3779B97F4A7C15ULL;
			auto z = state;
			z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
			z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
			return z ^ (z >> 31U);
		}
		int below(int n) { return static_cast<int>(next() % static_cast<std::uint64_t>(n)); }
	};

	constexpr std::array<std::array<int, 2>, 4> Sides{ { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } } };

	struct Builder {
		const Theme& theme;
		Random random;
		Layout layout;
		std::map<std::tuple<int, int, int>, int> cells;

		bool free(int floor, int x, int y) const {
			return floor >= 0 && floor < theme.floors && x >= 0 && x < theme.width && y >= 0 && y < theme.height && cells.count({ floor, x, y }) == 0;
		}
		int add(int floor, int x, int y, int part) {
			auto room = Room{};
			room.floor = floor;
			room.x = x;
			room.y = y;
			room.part = part;
			layout.rooms.push_back(room);
			cells[{ floor, x, y }] = static_cast<int>(layout.rooms.size()) - 1;
			return static_cast<int>(layout.rooms.size()) - 1;
		}
		// A room grown from one of the rooms of a part (or any before it), -1 : no place
		int grow(int from, int part, bool up) {
			auto choices = std::vector<std::array<int, 4>>{};
			for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
				const auto& room = layout.rooms[static_cast<std::size_t>(i)];
				if (room.part != from || room.kind == RoomKind::Champion) {
					continue;
				}
				if (up) {
					if (free(room.floor + 1, room.x, room.y)) {
						choices.push_back({ i, room.floor + 1, room.x, room.y });
					}
					continue;
				}
				for (const auto& side : Sides) {
					if (free(room.floor, room.x + side[0], room.y + side[1])) {
						choices.push_back({ i, room.floor, room.x + side[0], room.y + side[1] });
					}
				}
			}
			if (choices.empty()) {
				return -1;
			}
			const auto c = choices[static_cast<std::size_t>(random.below(static_cast<int>(choices.size())))];
			const auto room = add(c[1], c[2], c[3], part);
			auto door = Door{};
			door.from = c[0];
			door.to = room;
			door.stairs = up;
			layout.doors.push_back(door);
			return room;
		}
		// A room of a part with nothing in it yet, rather a dead end ; -1 : none
		int empty(int part) {
			auto best = std::vector<int>{};
			auto bestDoors = 99;
			for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
				const auto& room = layout.rooms[static_cast<std::size_t>(i)];
				if (room.part != part || room.kind != RoomKind::Fight) {
					continue;
				}
				const auto doors = static_cast<int>(std::count_if(layout.doors.begin(), layout.doors.end(), [i](const Door& d) { return d.from == i || d.to == i; }));
				if (doors < bestDoors) {
					best.clear();
					bestDoors = doors;
				}
				if (doors == bestDoors) {
					best.push_back(i);
				}
			}
			return best.empty() ? -1 : best[static_cast<std::size_t>(random.below(static_cast<int>(best.size())))];
		}
		bool place(int part, RoomKind kind, const std::string& type = "") {
			const auto room = empty(part);
			if (room < 0) {
				return false;
			}
			layout.rooms[static_cast<std::size_t>(room)].kind = kind;
			layout.rooms[static_cast<std::size_t>(room)].type = type;
			return true;
		}

		bool build() {
			// The way : entrance [key] part 1 [type, up] part 2 [type] part 3 : the champion [up] part 4 : the big key [boss]
			auto types = theme.types;
			const auto first = random.below(static_cast<int>(types.size()));
			const auto second = (first + 1 + random.below(static_cast<int>(types.size()) - 1)) % static_cast<int>(types.size());
			const std::array<Lock, 4> locks{ Lock::Key, Lock::Type, Lock::Type, Lock::Champion };
			const std::array<std::string, 4> lockTypes{ "", types[static_cast<std::size_t>(first)], types[static_cast<std::size_t>(second)], "" };
			layout.entrance = add(0, theme.width / 2, theme.height - 1, 0);
			layout.rooms[0].kind = RoomKind::Entrance;
			for (auto part = 0; part <= 4; part++) {
				const auto wanted = theme.partMin + random.below(theme.partMax - theme.partMin + 1);
				if (part > 0) {
					const auto lock = locks[static_cast<std::size_t>(part - 1)];
					// (The champion guards the stairs of the last floor : the door is in its room)
					auto before = std::vector<RoomKind>{};
					if (lock == Lock::Champion) {
						const auto guard = empty(part - 1);
						if (guard < 0) {
							return false;
						}
						const auto r = layout.rooms[static_cast<std::size_t>(guard)];
						if (!free(r.floor + 1, r.x, r.y)) {
							return false;
						}
						layout.rooms[static_cast<std::size_t>(guard)].kind = RoomKind::Champion;
						auto door = Door{};
						door.from = guard;
						door.to = add(r.floor + 1, r.x, r.y, part);
						door.stairs = true;
						layout.doors.push_back(door);
					} else if (grow(part - 1, part, part == 2) < 0) {
						return false;
					}
					layout.doors.back().lock = lock;
					layout.doors.back().type = lockTypes[static_cast<std::size_t>(part - 1)];
				}
				const auto have = [&]() { return static_cast<int>(std::count_if(layout.rooms.begin(), layout.rooms.end(), [part](const Room& r) { return r.part == part; })); };
				while (have() < wanted + (part == 0 ? 1 : 0)) {
					if (grow(part, part, false) < 0) {
						return false;
					}
				}
				// What opens the next lock is in this part
				const auto ok = part == 0 ? place(0, RoomKind::Key)
					: part == 1 ? place(1, RoomKind::Nest, lockTypes[1]) && place(1, RoomKind::Treasure)
					: part == 2 ? place(2, RoomKind::Nest, lockTypes[2])
					: part == 3 ? true : true;
				if (!ok) {
					return false;
				}
			}
			// The boss, behind its door ; its big key and a rest in the last part
			layout.boss = grow(4, 5, false);
			if (layout.boss < 0) {
				return false;
			}
			layout.rooms[static_cast<std::size_t>(layout.boss)].kind = RoomKind::Boss;
			layout.doors.back().lock = Lock::Boss;
			return place(4, RoomKind::BossKey) && place(4, RoomKind::Rest) && place(3, RoomKind::Treasure);
		}
	};
}

dungeon::Theme dungeon::GiantTree() {
	auto theme = Theme{};
	theme.name = "L'Arbre creux";
	theme.kind = "arbre";
	theme.faction = 1;
	theme.types = { "Feu", "Eau", "Plante", "Insecte" };
	theme.wild = { 10, 16, 11, 19, 20, 17 };
	theme.champion = { 11, 3 };
	theme.boss = { 12, 8 };
	return theme;
}

dungeon::Theme dungeon::ThemeOf(const int faction) {
	auto theme = GiantTree();
	theme.faction = faction;
	switch (faction) {
	case 0:
		theme.name = "L'Atelier sans couleurs";
		theme.kind = "atelier";
		theme.types = { "Psy", "Combat", "Insecte", "Electrique" };
		theme.wild = { 16, 39, 52, 19, 63, 21 };
		theme.champion = { 39, 5 };
		theme.boss = { 96, 10 };
		break;
	case 2:
		theme.name = "La Forge engloutie";
		theme.kind = "forge";
		theme.types = { "Eau", "Combat", "Sol", "Electrique" };
		theme.wild = { 74, 66, 27, 58, 100, 50 };
		theme.champion = { 27, 5 };
		// (The level of the master follows the player : Levels/faction.miniska masterLevel)
		theme.boss = { 75, 10 };
		break;
	case 3:
		theme.name = "La Grotte des marées";
		theme.kind = "grotte";
		theme.types = { "Plante", "Electrique", "Combat", "Feu" };
		theme.wild = { 60, 41, 54, 98, 79, 118 };
		theme.champion = { 60, 3 };
		theme.boss = { 61, 8 };
		break;
	default: break;
	}
	return theme;
}

int dungeon::FactionOf(const int rx, const int ry) {
	const auto cx = rx / 2;
	const auto cy = ry / 2;
	return (cx * 7 + cy * 13 + (cx * cy) % 5) % 4;
}

dungeon::Layout dungeon::Generate(const Theme& theme, const std::uint64_t seed) {
	// (A plan that does not fit its floors is drawn again from the next numbers : still a function of the seed)
	auto random = Random{ seed };
	for (;;) {
		auto builder = Builder{ theme, Random{ random.next() }, {}, {} };
		if (builder.build()) {
			builder.layout.seed = seed;
			return builder.layout;
		}
	}
}

std::string dungeon::Check(const Theme& theme, const Layout& layout) {
	const auto count = static_cast<int>(layout.rooms.size());
	if (count > 30) {
		return "too many rooms";
	}
	auto places = std::set<std::tuple<int, int, int>>{};
	for (const auto& room : layout.rooms) {
		if (room.floor < 0 || room.floor >= theme.floors || room.x < 0 || room.x >= theme.width || room.y < 0 || room.y >= theme.height) {
			return "a room out of its floor";
		}
		if (!places.insert({ room.floor, room.x, room.y }).second) {
			return "two rooms at one place";
		}
	}
	for (const auto& door : layout.doors) {
		const auto& a = layout.rooms[static_cast<std::size_t>(door.from)];
		const auto& b = layout.rooms[static_cast<std::size_t>(door.to)];
		const auto flat = std::abs(a.x - b.x) + std::abs(a.y - b.y);
		if (door.stairs ? (b.floor != a.floor + 1 || flat != 0) : (a.floor != b.floor || flat != 1)) {
			return "a door between rooms that do not touch";
		}
	}
	// Every state a player can be in : the doors of keys opened (each a choice). From each, the boss must still be reached
	auto states = std::vector<std::set<int>>{ {} };
	auto seen = std::set<std::set<int>>{ {} };
	while (!states.empty()) {
		const auto opened = states.back();
		states.pop_back();
		auto inside = std::set<int>{ layout.entrance };
		auto types = std::set<std::string>{};
		auto keys = 0;
		auto champion = false;
		auto bossKey = false;
		for (auto changed = true; changed;) {
			changed = false;
			keys = 0;
			for (const auto i : inside) {
				const auto& room = layout.rooms[static_cast<std::size_t>(i)];
				keys += room.kind == RoomKind::Key ? 1 : 0;
				champion = champion || room.kind == RoomKind::Champion;
				bossKey = bossKey || room.kind == RoomKind::BossKey;
				if (room.kind == RoomKind::Nest) {
					types.insert(room.type);
				}
			}
			for (auto d = 0; d < static_cast<int>(layout.doors.size()); d++) {
				const auto& door = layout.doors[static_cast<std::size_t>(d)];
				const auto open = door.lock == Lock::None || (door.lock == Lock::Key && opened.count(d) != 0) || (door.lock == Lock::Type && types.count(door.type) != 0)
					|| (door.lock == Lock::Champion && champion) || (door.lock == Lock::Boss && bossKey);
				if (open && inside.count(door.from) != inside.count(door.to)) {
					inside.insert(door.from);
					inside.insert(door.to);
					changed = true;
				}
			}
		}
		const auto left = keys - static_cast<int>(opened.size());
		auto choices = 0;
		for (auto d = 0; d < static_cast<int>(layout.doors.size()); d++) {
			const auto& door = layout.doors[static_cast<std::size_t>(d)];
			if (door.lock != Lock::Key || opened.count(d) != 0 || (inside.count(door.from) == 0 && inside.count(door.to) == 0)) {
				continue;
			}
			choices++;
			if (left > 0) {
				auto next = opened;
				next.insert(d);
				if (seen.insert(next).second) {
					states.push_back(next);
				}
			}
		}
		// Nothing more to open : all of it must be there
		if ((choices == 0 || left <= 0) && static_cast<int>(inside.size()) != count) {
			return "stuck : " + std::to_string(inside.size()) + " rooms of " + std::to_string(count);
		}
	}
	return "";
}

std::string dungeon::Draw(const Layout& layout) {
	static const std::map<RoomKind, char> letters{ { RoomKind::Entrance, 'E' }, { RoomKind::Fight, '.' }, { RoomKind::Nest, 'N' }, { RoomKind::Key, 'k' },
		{ RoomKind::Treasure, 't' }, { RoomKind::Rest, 'r' }, { RoomKind::Champion, 'C' }, { RoomKind::BossKey, 'K' }, { RoomKind::Boss, 'B' } };
	const auto mark = [](const Door& door) { return door.lock == Lock::Key ? 'k' : door.lock == Lock::Type ? door.type[0] : door.lock == Lock::Champion ? 'C' : door.lock == Lock::Boss ? 'K' : door.stairs ? '^' : '-'; };
	auto floors = 0;
	auto width = 0;
	auto height = 0;
	for (const auto& room : layout.rooms) {
		floors = std::max(floors, room.floor + 1);
		width = std::max(width, room.x + 1);
		height = std::max(height, room.y + 1);
	}
	auto out = std::ostringstream{};
	for (auto floor = floors - 1; floor >= 0; floor--) {
		auto lines = std::vector<std::string>(static_cast<std::size_t>(height * 2), std::string(static_cast<std::size_t>(width * 5), ' '));
		for (const auto& room : layout.rooms) {
			if (room.floor == floor) {
				auto& line = lines[static_cast<std::size_t>(room.y * 2)];
				line.replace(static_cast<std::size_t>(room.x * 5), 3, std::string{ "[" } + letters.at(room.kind) + "]");
			}
		}
		for (const auto& door : layout.doors) {
			const auto& a = layout.rooms[static_cast<std::size_t>(door.from)];
			const auto& b = layout.rooms[static_cast<std::size_t>(door.to)];
			if (a.floor != floor) {
				continue;
			}
			if (door.stairs) {
				lines[static_cast<std::size_t>(a.y * 2 + 1)][static_cast<std::size_t>(a.x * 5)] = '^';
				lines[static_cast<std::size_t>(a.y * 2 + 1)][static_cast<std::size_t>(a.x * 5 + 2)] = mark(door);
			} else if (a.y == b.y) {
				lines[static_cast<std::size_t>(a.y * 2)].replace(static_cast<std::size_t>(std::min(a.x, b.x) * 5 + 3), 2, 2, mark(door));
			} else {
				lines[static_cast<std::size_t>(std::min(a.y, b.y) * 2 + 1)][static_cast<std::size_t>(a.x * 5 + 1)] = mark(door) == '-' ? '|' : mark(door);
			}
		}
		out << "floor " << floor << "\n";
		for (const auto& line : lines) {
			out << "  " << line << "\n";
		}
	}
	return out.str();
}
