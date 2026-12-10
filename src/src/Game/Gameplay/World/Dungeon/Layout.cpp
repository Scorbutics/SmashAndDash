#include <cstdlib>
#include <mutex>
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
		// The small story (a small dungeon of a land : GenerateSmall)
		bool small = false;

		bool free(int floor, int x, int y) const {
			return floor >= 0 && floor < layout.floors && x >= 0 && x < theme.width && y >= 0 && y < theme.height && cells.count({ floor, x, y }) == 0;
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
				if (room.part != from || room.kind == RoomKind::Champion || room.wing) {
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
				if (room.part != part || room.kind != RoomKind::Fight || room.wing) {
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

		bool tied(int a, int b) const {
			return std::any_of(layout.doors.begin(), layout.doors.end(), [a, b](const Door& d) { return (d.from == a && d.to == b) || (d.from == b && d.to == a); });
		}
		struct Step {
			Lock lock;
			std::string type;
			// To the floor above
			bool up;
		};
		// The way : what closes each part
		std::vector<Step> story(bool first) {
			const auto& types = theme.types;
			if (small) {
				// (A key, then up the stairs behind an obstacle of a type ; its guardian at the end)
				layout.floors = 2;
				return { { Lock::Key, "", false }, { Lock::Type, types[static_cast<std::size_t>(random.below(static_cast<int>(types.size())))], true } };
			}
			const auto one = random.below(static_cast<int>(types.size()));
			const auto two = (one + 1 + random.below(static_cast<int>(types.size()) - 1)) % static_cast<int>(types.size());
			const auto& a = types[static_cast<std::size_t>(one)];
			const auto& b = types[static_cast<std::size_t>(two)];
			// (A masterpiece : the two abilities of its land on its way, the exam of what its small dungeons taught)
			const auto& abilities = theme.abilities;
			if (first) {
				layout.floors = abilities.empty() ? 3 : 4;
				if (abilities.size() < 2) {
					return { { Lock::Key, "", false }, { Lock::Type, a, true }, { Lock::Type, b, false }, { Lock::Champion, "", true } };
				}
				return { { Lock::Key, "", false }, { Lock::Type, abilities[0], true }, { Lock::Type, a, false }, { Lock::Type, abilities[1], true }, { Lock::Champion, "", true } };
			}
			auto steps = std::vector<Step>{ { Lock::Key, "", false }, { Lock::Type, a, false }, { Lock::Champion, "", false } };
			for (const auto& ability : abilities) {
				steps.push_back({ Lock::Type, ability, false });
			}
			const auto more = random.below(4);
			if (more & 1) {
				steps.push_back({ Lock::Key, "", false });
			}
			if (more & 2) {
				steps.push_back({ Lock::Type, b, false });
			}
			const auto count = static_cast<int>(steps.size());
			for (auto i = count - 1; i > 0; i--) {
				std::swap(steps[static_cast<std::size_t>(i)], steps[static_cast<std::size_t>(random.below(i + 1))]);
			}
			// (A masterpiece : 4 or 5 floors)
			layout.floors = abilities.empty() ? 2 + random.below(std::min(4, count)) : 4 + random.below(2);
			for (auto ups = layout.floors - 1; ups > 0;) {
				auto& step = steps[static_cast<std::size_t>(random.below(count))];
				ups -= step.up ? 0 : 1;
				step.up = true;
			}
			return steps;
		}
		// What opens a lock, in its part or, at times, in one before : the player comes back to it
		bool opener(const Step& step, int part, bool first) {
			if (step.lock != Lock::Key && step.lock != Lock::Type) {
				return true;
			}
			const auto kind = step.lock == Lock::Key ? RoomKind::Key : RoomKind::Nest;
			const auto type = step.lock == Lock::Key ? std::string{} : HelperOf(step.type);
			// (An ability that asks no type : its tool alone)
			if (kind == RoomKind::Nest && type.empty()) {
				return true;
			}
			if (!first && part > 0 && random.below(3) == 0 && place(random.below(part), kind, type)) {
				return true;
			}
			return place(part, kind, type);
		}
		bool build(bool first) {
			const auto steps = story(first);
			const auto last = static_cast<int>(steps.size());
			layout.parts = last + 1;
			layout.entrance = add(0, theme.width / 2, theme.height - 1, 0);
			layout.rooms[0].kind = RoomKind::Entrance;
			for (auto part = 0; part <= last; part++) {
				const auto wanted = small ? 2 + random.below(2) : first ? 3 + random.below(2) : 2 + random.below(3);
				if (part > 0) {
					const auto& step = steps[static_cast<std::size_t>(part - 1)];
					if (step.lock == Lock::Champion) {
						// (The champion guards the way on : the door is in its room)
						const auto guard = empty(part - 1);
						if (guard < 0) {
							return false;
						}
						const auto r = layout.rooms[static_cast<std::size_t>(guard)];
						auto cells = std::vector<std::array<int, 3>>{};
						if (step.up) {
							if (free(r.floor + 1, r.x, r.y)) {
								cells.push_back({ r.floor + 1, r.x, r.y });
							}
						} else {
							for (const auto& side : Sides) {
								if (free(r.floor, r.x + side[0], r.y + side[1])) {
									cells.push_back({ r.floor, r.x + side[0], r.y + side[1] });
								}
							}
						}
						if (cells.empty()) {
							return false;
						}
						layout.rooms[static_cast<std::size_t>(guard)].kind = RoomKind::Champion;
						const auto c = cells[static_cast<std::size_t>(random.below(static_cast<int>(cells.size())))];
						auto door = Door{};
						door.from = guard;
						door.to = add(c[0], c[1], c[2], part);
						door.stairs = step.up;
						layout.doors.push_back(door);
					} else if (grow(part - 1, part, step.up) < 0) {
						return false;
					}
					layout.doors.back().lock = step.lock;
					layout.doors.back().type = step.type;
				}
				const auto have = [&]() { return static_cast<int>(std::count_if(layout.rooms.begin(), layout.rooms.end(), [part](const Room& r) { return r.part == part; })); };
				while (have() < wanted + (part == 0 ? 1 : 0)) {
					if (grow(part, part, false) < 0) {
						return false;
					}
				}
				if (part < last && !opener(steps[static_cast<std::size_t>(part)], part, first)) {
					return false;
				}
			}
			// The boss, behind its door ; its big key and a rest in the last part
			layout.boss = grow(last, last + 1, false);
			if (layout.boss < 0) {
				return false;
			}
			layout.rooms[static_cast<std::size_t>(layout.boss)].kind = RoomKind::Boss;
			// (The small story : its guardian behind an open door, a rest before it, a treasure)
			if (small) {
				return place(last, RoomKind::Rest) && place(random.below(last + 1), RoomKind::Treasure);
			}
			layout.doors.back().lock = Lock::Boss;
			if (!place(last, RoomKind::BossKey) || !(first ? place(last, RoomKind::Rest) : place(last, RoomKind::Rest) || place(last - 1, RoomKind::Rest))) {
				return false;
			}
			auto treasures = 0;
			for (auto k = 0; k < 2; k++) {
				treasures += place(first ? 1 + 2 * k : random.below(last + 1), RoomKind::Treasure) ? 1 : 0;
			}
			if (first) {
				return treasures == 2;
			}
			wings(steps);
			ties();
			return treasures > 0;
		}
		// Off the way : one or two rooms behind an obstacle of the dungeon, a treasure at the end
		void wings(const std::vector<Step>& steps) {
			auto types = std::vector<std::string>{};
			for (const auto& step : steps) {
				if (step.lock == Lock::Type) {
					types.push_back(step.type);
				}
			}
			for (auto k = random.below(3); k > 0; k--) {
				const auto room = grow(random.below(layout.parts), 0, false);
				if (room < 0) {
					continue;
				}
				auto& door = layout.doors.back();
				door.lock = Lock::Type;
				door.type = types[static_cast<std::size_t>(random.below(static_cast<int>(types.size())))];
				const auto part = layout.rooms[static_cast<std::size_t>(door.from)].part;
				layout.rooms[static_cast<std::size_t>(room)].part = part;
				layout.rooms[static_cast<std::size_t>(room)].wing = true;
				auto end = room;
				const auto at = layout.rooms[static_cast<std::size_t>(room)];
				const auto& side = Sides[static_cast<std::size_t>(random.below(4))];
				if (random.below(2) == 0 && free(at.floor, at.x + side[0], at.y + side[1])) {
					end = add(at.floor, at.x + side[0], at.y + side[1], part);
					layout.rooms[static_cast<std::size_t>(end)].wing = true;
					auto inner = Door{};
					inner.from = room;
					inner.to = end;
					layout.doors.push_back(inner);
				}
				layout.rooms[static_cast<std::size_t>(end)].kind = RoomKind::Treasure;
			}
		}
		// Between two rooms side by side : a loop in a part, a shortcut back to a part before (one or two)
		void ties() {
			auto bars = 1 + random.below(2);
			for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
				for (auto j = 0; j < static_cast<int>(layout.rooms.size()); j++) {
					const auto& a = layout.rooms[static_cast<std::size_t>(i)];
					const auto& b = layout.rooms[static_cast<std::size_t>(j)];
					const auto guarded = [](const Room& r) { return r.wing || r.kind == RoomKind::Boss || r.kind == RoomKind::Champion; };
					if (a.floor != b.floor || std::abs(a.x - b.x) + std::abs(a.y - b.y) != 1 || guarded(a) || guarded(b) || tied(i, j)) {
						continue;
					}
					auto door = Door{};
					door.from = i;
					door.to = j;
					if (a.part == b.part && i < j && random.below(3) == 0) {
						layout.doors.push_back(door);
					} else if (a.part < b.part && bars > 0 && random.below(2) == 0) {
						door.lock = Lock::Bar;
						layout.doors.push_back(door);
						bars--;
					}
				}
			}
		}
	};
}

namespace {
	std::mutex& PackLock() {
		static auto lock = std::mutex{};
		return lock;
	}
	std::map<std::string, dungeon::PackAbility>& Packs() {
		static auto abilities = std::map<std::string, dungeon::PackAbility>{};
		return abilities;
	}
}

void dungeon::UsePackAbilities(std::map<std::string, PackAbility> abilities) {
	const auto lock = std::lock_guard<std::mutex>{ PackLock() };
	Packs() = std::move(abilities);
}

std::optional<dungeon::PackAbility> dungeon::PackAbilityOf(const std::string& name) {
	const auto lock = std::lock_guard<std::mutex>{ PackLock() };
	const auto found = Packs().find(name);
	return found == Packs().end() ? std::nullopt : std::optional<PackAbility>{ found->second };
}

bool dungeon::IsAbility(const std::string& obstacle) {
	static const std::set<std::string> Abilities{ "cut", "breaks", "dig", "climb", "glide", "spirits", "light", "fish" };
	return Abilities.count(obstacle) != 0 || PackAbilityOf(obstacle).has_value();
}

std::string dungeon::HelperOf(const std::string& obstacle) {
	if (const auto pack = PackAbilityOf(obstacle)) {
		return pack->type;
	}
	// (Levels/abilities.miniska : breaks a Combat or a Roche, spirits a Psy or a Spectre ; the nest is of the first one)
	static const std::map<std::string, std::string> Types{ { "cut", "grass" }, { "breaks", "fight" }, { "dig", "ground" }, { "climb", "" }, { "glide", "flying" },
		{ "spirits", "mind" }, { "light", "fire" }, { "fish", "" } };
	const auto found = Types.find(obstacle);
	return found != Types.end() ? found->second : obstacle;
}

const char* dungeon::KindOf(const int faction) {
	static constexpr const char* Kinds[Factions] = { "atelier", "arbre", "forge", "grotte", "fleche" };
	return Kinds[faction];
}

int dungeon::FactionOf(const int rx, const int ry) {
	const auto cx = rx / 2;
	const auto cy = ry / 2;
	const auto lands = borders::LandCount();
	// (No land : the valley alone, its dungeons of the Beyond the towers')
	if (lands == 0) {
		return borders::Tower();
	}
	// (The base's four lands : the formula its worlds were made with. Another count : a mix as even (11, 13 and 17 prime to any count of
	// lands : the base's leans to the last of 5) ; the same in the scripts, Levels/envoys.miniska factionOf)
	if (lands == borders::BaseLands) {
		return (cx * 7 + cy * 13 + (cx * cy) % 5) % lands;
	}
	return (cx * 11 + cy * 13 + (cx * cy) % 17) % lands;
}

dungeon::Guardian dungeon::ChampionOf(const Theme& theme, const std::uint64_t seed) {
	return theme.champions[static_cast<std::size_t>(Random{ seed ^ 0x5151ULL }.below(static_cast<int>(theme.champions.size())))];
}

dungeon::Guardian dungeon::BossOf(const Theme& theme, const std::uint64_t seed) {
	return theme.bosses[static_cast<std::size_t>(Random{ seed ^ 0xB055ULL }.below(static_cast<int>(theme.bosses.size())))];
}

dungeon::Layout dungeon::GenerateSmall(const Theme& theme, const std::uint64_t seed) {
	auto random = Random{ seed ^ 0x5A11ULL };
	for (;;) {
		auto builder = Builder{ theme, Random{ random.next() }, {}, {}, true };
		builder.layout.small = true;
		if (builder.build(false) && Check(theme, builder.layout).empty()) {
			builder.layout.seed = seed;
			return builder.layout;
		}
	}
}

dungeon::Layout dungeon::Generate(const Theme& theme, const std::uint64_t seed, const bool first) {
	// (A plan that does not fit its floors is drawn again from the next numbers : still a function of the seed)
	auto random = Random{ seed };
	for (;;) {
		auto builder = Builder{ theme, Random{ random.next() }, {}, {} };
		if (builder.build(first) && Check(theme, builder.layout).empty()) {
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
		if (room.floor < 0 || room.floor >= layout.floors || room.x < 0 || room.x >= theme.width || room.y < 0 || room.y >= theme.height) {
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
				const auto open = door.lock == Lock::None || (door.lock == Lock::Key && opened.count(d) != 0) || (door.lock == Lock::Type && (HelperOf(door.type).empty() || types.count(HelperOf(door.type)) != 0))
					|| (door.lock == Lock::Champion && champion) || (door.lock == Lock::Boss && bossKey) || (door.lock == Lock::Bar && inside.count(door.to) != 0);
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
	const auto mark = [](const Door& door) { return door.lock == Lock::Key ? 'k' : door.lock == Lock::Type ? door.type[0] : door.lock == Lock::Champion ? 'C' : door.lock == Lock::Boss ? 'K' : door.lock == Lock::Bar ? '=' : door.stairs ? '^' : '-'; };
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

std::optional<dungeon::Landmark> dungeon::ReadLandmark(std::istream& in) {
	auto landmark = Landmark{};
	if (!(in >> landmark.x >> landmark.y)) {
		return std::nullopt;
	}
	auto word = std::string{};
	while (in >> word) {
		if (word.rfind("land=", 0) == 0) {
			landmark.land = std::atoi(word.c_str() + 5);
		} else if (landmark.theme.empty()) {
			landmark.theme = word;
		}
	}
	return landmark;
}

int dungeon::LandOfKind(const std::string& kind, const Landmark& landmark) {
	if (landmark.land >= 0) {
		return landmark.land;
	}
	constexpr const char* Kinds[] = { "atelier", "arbre", "forge", "grotte" };
	for (auto k = 0; k < borders::BaseLands; k++) {
		if (kind == Kinds[k]) {
			return k;
		}
	}
	return -1;
}
