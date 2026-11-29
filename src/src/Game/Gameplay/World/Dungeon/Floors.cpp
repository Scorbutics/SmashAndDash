#include "Floors.h"
#include <algorithm>
#include <cstdlib>
#include <deque>
#include <set>

namespace {
	using namespace dungeon;
	constexpr int MiddleX = RoomWidth / 2;
	constexpr int MiddleY = 7;
	// The stairs of a room (up on its right, down on its left), against the back wall, closed ones between two logs : what closes them
	// stands below
	constexpr int UpX = 13;
	constexpr int DownX = 3;
	constexpr int StairsY = 2;

	std::string S(int value) { return std::to_string(value); }

	// The block where a door is closed
	std::pair<int, int> Closing(const Layout& layout, const Door& door) {
		const auto& a = layout.rooms[static_cast<std::size_t>(door.from)];
		const auto& b = layout.rooms[static_cast<std::size_t>(door.to)];
		const auto x = std::min(a.x, b.x) * RoomWidth;
		const auto y = std::min(a.y, b.y) * RoomHeight;
		if (door.stairs) {
			return { a.x * RoomWidth + UpX, a.y * RoomHeight + StairsY + 1 };
		}
		return a.y == b.y ? std::make_pair(x + RoomWidth - 1, a.y * RoomHeight + MiddleY) : std::make_pair(a.x * RoomWidth + MiddleX, y + RoomHeight - 1);
	}

	struct FloorBuilder {
		Floor& floor;
		std::size_t at(int x, int y) const { return static_cast<std::size_t>(y * floor.width + x); }
		// (What blocks is in the middle layer : the physics reads no wall in the ground)
		void set(int x, int y, Tile base, Tile middle = Tile::None) {
			if (Solid(base)) {
				middle = base;
				base = Tile::Floor;
			}
			floor.base[at(x, y)] = base;
			floor.middle[at(x, y)] = middle;
		}
		void event(int x, int y, int trigger, const std::string& text) { floor.events.push_back(S(x) + " " + S(y) + " " + S(trigger) + " " + text); }
	};
}

bool dungeon::Solid(Tile tile) {
	return tile == Tile::WallTop || tile == Tile::WallFace || tile == Tile::Log || tile == Tile::Spring || tile == Tile::Mushroom;
}

bool dungeon::Floor::walk(int x, int y) const {
	if (x < 0 || y < 0 || x >= width || y >= height) {
		return false;
	}
	const auto i = static_cast<std::size_t>(y * width + x);
	return base[i] != Tile::None && !Solid(base[i]) && !Solid(middle[i]);
}

int dungeon::LanternStart(const std::uint64_t seed, const int room) {
	// From all lit, some of them touched : what is touched again lights them all. Not lit at the start, nor one touch away
	for (auto k = 0U;; k++) {
		const auto touches = static_cast<int>((seed * 2654435761ULL + static_cast<std::uint64_t>(room) * 40503ULL + k * 7919ULL) >> 7U) & ((1 << Lanterns) - 1);
		auto lit = (1 << Lanterns) - 1;
		auto count = 0;
		for (auto i = 0; i < Lanterns; i++) {
			if ((touches >> i) & 1) {
				lit ^= Touch(i);
				count++;
			}
		}
		auto near = lit == (1 << Lanterns) - 1;
		for (auto i = 0; i < Lanterns; i++) {
			near = near || (lit ^ Touch(i)) == (1 << Lanterns) - 1;
		}
		if (!near && count > 1) {
			return lit;
		}
	}
}

int dungeon::Touch(const int lantern) {
	return ((1 << lantern) | (1 << (lantern + 1)) | (lantern > 0 ? 1 << (lantern - 1) : 0)) & ((1 << Lanterns) - 1);
}

int dungeon::Song(const std::uint64_t seed, const int room) {
	std::uint64_t value = seed * 2654435761ULL + static_cast<std::uint64_t>(room) * 97ULL;
	auto song = 0;
	auto last = 0;
	auto repeats = 0;
	for (auto k = 0; k < SongLength; k++) {
		value = value * 6364136223846793005ULL + 1442695040888963407ULL;
		auto note = static_cast<int>((value >> 33U) % 3U) + 1;
		// (Not the same one three times, nor all along)
		repeats = note == last ? repeats + 1 : 0;
		if (repeats > 0 && k % 2 == 1) {
			note = note % 3 + 1;
			repeats = 0;
		}
		last = note;
		song = song * 10 + note;
	}
	return song;
}

namespace {
	int Roll(std::uint64_t& value, const int n) {
		value = value * 6364136223846793005ULL + 1442695040888963407ULL;
		return static_cast<int>((value >> 33U) % static_cast<std::uint64_t>(n));
	}
}

int dungeon::DialCode(const std::uint64_t seed, const int room) {
	std::uint64_t value = seed * 2654435761ULL + static_cast<std::uint64_t>(room) * 389ULL;
	auto code = 111;
	while (code == 111) {
		code = (1 + Roll(value, 4)) * 100;
		code += (1 + Roll(value, 4)) * 10;
		code += 1 + Roll(value, 4);
	}
	return code;
}

int dungeon::ShellPlan(const std::uint64_t seed, const int room) {
	std::uint64_t value = seed * 2654435761ULL + static_cast<std::uint64_t>(room) * 577ULL;
	int shells[] = { 1, 1, 2, 2, 3, 3 };
	for (auto i = 5; i > 0; i--) {
		std::swap(shells[i], shells[Roll(value, i + 1)]);
	}
	auto plan = 0;
	for (const auto shell : shells) {
		plan = plan * 10 + shell;
	}
	return plan;
}

int dungeon::MixPlan(const std::uint64_t seed, const int room) {
	std::uint64_t value = seed * 2654435761ULL + static_cast<std::uint64_t>(room) * 769ULL;
	auto plan = 0;
	auto last = -1;
	for (auto k = 0; k < 3; k++) {
		auto mix = Roll(value, 3);
		// (Not the same one twice in a row) ; 1 to 3 : no digit lost
		mix = mix == last ? (mix + 1) % 3 : mix;
		last = mix;
		plan = plan * 10 + mix + 1;
	}
	return plan;
}

std::vector<int> dungeon::CratePlan(const std::uint64_t seed, const int room) {
	std::uint64_t value = seed * 2654435761ULL + static_cast<std::uint64_t>(room) * 193ULL;
	const auto next = [&value](const int n) {
		value = value * 6364136223846793005ULL + 1442695040888963407ULL;
		return static_cast<int>((value >> 33U) % static_cast<std::uint64_t>(n));
	};
	// A block at least between two of them (drawn again when there is no room left)
	auto plan = std::vector<int>{};
	auto tries = 0;
	while (static_cast<int>(plan.size()) < 2 * Crates) {
		if (++tries % 60 == 0) {
			plan.clear();
		}
		const auto x = PushLeft + next(PushRight - PushLeft + 1);
		const auto y = PushTop + next(PushBottom - PushTop + 1);
		auto ok = true;
		for (const auto other : plan) {
			ok = ok && std::max(std::abs(other % 100 - x), std::abs(other / 100 - y)) > 1;
		}
		if (ok) {
			plan.push_back(x + 100 * y);
		}
	}
	return plan;
}

int dungeon::BasinGoal(const std::uint64_t seed, const int room) {
	static const int goals[] = { 4, 1, 7, 6, 2 };
	return goals[(seed / 11 + static_cast<std::uint64_t>(room)) % 5];
}

int dungeon::FirstCanvas(const std::uint64_t seed, const int room) {
	return static_cast<int>((seed / 13 + static_cast<std::uint64_t>(room)) % 5) * 2;
}

int dungeon::SmallPuzzle(const Place& place, const std::uint64_t seed) {
	std::uint64_t value = seed * 2654435761ULL + 1009ULL;
	const auto own = Roll(value, 2) == 0;
	const auto drawn = Roll(value, 4);
	return place.first || own ? place.theme.faction : drawn;
}

int dungeon::BigPuzzle(const Place& place, const std::uint64_t seed) {
	std::uint64_t value = seed * 2654435761ULL + 2003ULL;
	const auto own = Roll(value, 2) == 0;
	const auto drawn = Roll(value, 4);
	return place.first || own ? place.theme.faction : drawn;
}

std::vector<int> dungeon::Inside(const std::uint64_t seed, const int room) {
	std::uint64_t value = seed * 2654435761ULL + static_cast<std::uint64_t>(room) * 8191ULL + 31ULL;
	// The ways : the cross of the doors, in front of the stairs, what stands there (8 4, the Pokemon 6 5 and 10 9, their sides)
	const auto way = [](const int x, const int y) {
		return std::abs(x - MiddleX) <= 1 || std::abs(y - MiddleY) <= 1 || (y <= 5 && (std::abs(x - UpX) <= 1 || std::abs(x - DownX) <= 1)) || (std::abs(x - 6) <= 1 && std::abs(y - 5) <= 1)
			|| (std::abs(x - 10) <= 1 && std::abs(y - 9) <= 1) || x < 2 || x > RoomWidth - 3 || y < 3 || y > RoomHeight - 3;
	};
	auto blocks = std::set<int>{};
	const auto shape = Roll(value, 5);
	const auto add = [&](const int x, const int y) {
		// (Both sides)
		for (const auto mx : { x, RoomWidth - 1 - x }) {
			if (!way(mx, y)) {
				blocks.insert(mx + 100 * y);
			}
		}
	};
	const auto count = shape == 0 ? 0 : 2 + Roll(value, 3);
	for (auto k = 0; k < count; k++) {
		const auto x = 2 + Roll(value, 5);
		const auto y = 4 + Roll(value, 6);
		if (shape == 1) {
			add(x, y);
		} else if (shape == 2) {
			add(x, y);
			add(x + 1, y);
		} else if (shape == 3) {
			add(x, y);
			add(x, y + 1);
		} else {
			add(x, y);
			add(x + 1, y);
			add(x, y + 1);
		}
	}
	// Everything is walked to, else the room stays open
	auto seen = std::set<int>{ MiddleX + 100 * MiddleY };
	auto queue = std::deque<int>{ MiddleX + 100 * MiddleY };
	while (!queue.empty()) {
		const auto at = queue.front();
		queue.pop_front();
		for (const auto d : { 1, -1, 100, -100 }) {
			const auto n = at + d;
			const auto x = n % 100, y = n / 100;
			if (x >= 1 && x <= RoomWidth - 2 && y >= 2 && y <= RoomHeight - 2 && blocks.count(n) == 0 && seen.insert(n).second) {
				queue.push_back(n);
			}
		}
	}
	if (seen.size() + blocks.size() != static_cast<std::size_t>((RoomWidth - 2) * (RoomHeight - 3))) {
		return {};
	}
	return { blocks.begin(), blocks.end() };
}

std::pair<int, int> dungeon::Start(const Layout& layout) {
	const auto& room = layout.rooms[static_cast<std::size_t>(layout.entrance)];
	return { room.x * RoomWidth + MiddleX, room.y * RoomHeight + RoomHeight - 3 };
}

std::vector<dungeon::Floor> dungeon::Build(const Layout& layout, const Place& place) {
	const auto& wild = place.theme.wild;
	// The Pokemon of a nest, by its type
	const auto nest = [](const std::string& type) {
		return type == "Feu" ? 37 : type == "Eau" ? 60 : type == "Plante" ? 43 : type == "Combat" ? 66 : type == "Sol" ? 27 : type == "Electrique" ? 100 : type == "Psy" ? 63 : 10;
	};
	auto count = 0;
	auto columns = 0;
	auto rows = 0;
	for (const auto& room : layout.rooms) {
		count = std::max(count, room.floor + 1);
		columns = std::max(columns, room.x + 1);
		rows = std::max(rows, room.y + 1);
	}
	auto floors = std::vector<Floor>(static_cast<std::size_t>(count));
	for (auto f = 0; f < count; f++) {
		auto& floor = floors[static_cast<std::size_t>(f)];
		floor.name = place.id + "_" + S(f);
		floor.width = columns * RoomWidth;
		floor.height = rows * RoomHeight;
		floor.base.assign(static_cast<std::size_t>(floor.width * floor.height), Tile::None);
		floor.middle.assign(floor.base.size(), Tile::None);
	}
	const auto small = SmallPuzzle(place, layout.seed);
	const auto big = BigPuzzle(place, layout.seed);
	const auto script = std::string{ "Levels/dungeon.miniska, " };
	for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
		const auto& room = layout.rooms[static_cast<std::size_t>(i)];
		auto builder = FloorBuilder{ floors[static_cast<std::size_t>(room.floor)] };
		const auto x0 = room.x * RoomWidth;
		const auto y0 = room.y * RoomHeight;
		for (auto y = 0; y < RoomHeight; y++) {
			for (auto x = 0; x < RoomWidth; x++) {
				const auto side = x == 0 || x == RoomWidth - 1;
				const auto tile = side || y == 0 || y == RoomHeight - 1 ? Tile::WallTop : y == 1 ? Tile::WallFace : (x * 7 + y * 13 + i * 5) % 11 == 0 ? Tile::FloorKnot : Tile::Floor;
				builder.set(x0 + x, y0 + y, tile);
			}
		}
		const auto placed = [&](const std::string& what, int x, int y, const std::string& more = "") {
			builder.event(x0 + x, y0 + y, 0, script + "place, " + what + ", " + S(x0 + x) + ", " + S(y0 + y) + ", " + place.id + ", " + S(i) + (more.empty() ? "" : ", " + more));
		};
		const auto level = place.level + room.part;
		// Mushrooms, off the ways (the middle row and column, the stairs)
		const auto puzzle = room.kind == RoomKind::Entrance || room.kind == RoomKind::Key || room.kind == RoomKind::BossKey;
		static const int corners[][2] = { { 4, 5 }, { 12, 5 }, { 4, 9 }, { 12, 9 }, { 2, 10 }, { 14, 10 } };
		for (auto k = 0; k < 6; k++) {
			if (!puzzle && (layout.seed / 7 + static_cast<std::uint64_t>(i * 31 + k * 17)) % 3 == 0) {
				builder.set(x0 + corners[k][0], y0 + corners[k][1], Tile::Floor, Tile::Mushroom);
			}
		}
		if (!place.first && (room.kind == RoomKind::Fight || room.kind == RoomKind::Nest || room.kind == RoomKind::Treasure || room.kind == RoomKind::Rest)) {
			for (const auto block : Inside(layout.seed, i)) {
				// (A wall, its face below when the floor is there)
				builder.set(x0 + block % 100, y0 + block / 100, Tile::Floor, Tile::Log);
			}
		}
		switch (room.kind) {
		case RoomKind::Entrance:
			// (A spring : a team beaten comes back to it)
			builder.set(x0 + 11, y0 + 9, Tile::Floor, Tile::Spring);
			builder.event(x0 + 11, y0 + 9, 1, "Levels/rest.miniska");
			builder.set(x0 + MiddleX, y0 + RoomHeight - 2, Tile::Mat);
			// (A block further : the player comes from the block behind its arrival, which is not to be the hollow, that blocks)
			builder.event(x0 + MiddleX, y0 + RoomHeight - 2, 2, "Levels/teleport.miniska, " + place.map + ", " + S(place.x) + ", " + S(place.y + 1));
			break;
		case RoomKind::Fight:
			placed("wild", 6, 5, S(wild[static_cast<std::size_t>(i) % wild.size()]) + ", " + S(level));
			placed("wild", 10, 9, S(wild[static_cast<std::size_t>(i + room.part) % wild.size()]) + ", " + S(level));
			break;
		case RoomKind::Nest: placed("nest", 8, 4, S(nest(room.type)) + ", " + S(level) + ", " + room.type); break;
		// (The small key : once the lanterns are all lit, each one lights or puts out its neighbours too)
		case RoomKind::Key:
			placed("key", 8, 4, S(small));
			if (small == 2) {
				for (auto k = 0; k < 3; k++) {
					placed("dial", 5 + k * 3, 8, S(k) + ", " + S(DialCode(layout.seed, i)));
				}
				placed("furnace", 3, 9, S(DialCode(layout.seed, i)));
				break;
			}
			if (small == 3) {
				for (auto k = 0; k < 6; k++) {
					placed("shell", 4 + (k % 3) * 4, 6 + (k / 3) * 3, S(k) + ", " + S(ShellPlan(layout.seed, i)));
				}
				break;
			}
			if (small == 0) {
				for (auto k = 0; k < 3; k++) {
					placed("pot", 4 + k * 4, 8, S(k) + ", " + S(MixPlan(layout.seed, i)));
				}
				placed("swatch", 12, 5, S(MixPlan(layout.seed, i)));
				break;
			}
			for (auto k = 0; k < Lanterns; k++) {
				placed("lantern", 4 + k * 2, 9, S(k) + ", " + S(LanternStart(layout.seed, i)));
			}
			break;
		case RoomKind::Treasure: placed("chest", 8, 4); break;
		case RoomKind::Rest:
			builder.set(x0 + 8, y0 + 4, Tile::Floor, Tile::Spring);
			builder.event(x0 + 8, y0 + 4, 1, "Levels/rest.miniska");
			break;
		// (The levels of the guardians : what a team that fought its way to them is about, their grade adds to them : 8, 10
		// Off the way to the door behind it : any of its sides can be entered)
		case RoomKind::Champion: placed("champion", 10, 6, S(place.theme.champion.species) + ", " + S(std::max(1, level - place.theme.champion.below))); break;
		// (The big key : once the flowers are picked in the order the white one sings)
		case RoomKind::BossKey:
			placed("bosskey", 8, 4, S(big));
			if (big == 2) {
				const auto plan = CratePlan(layout.seed, i);
				auto plates = std::string{};
				for (auto k = Crates; k < 2 * Crates; k++) {
					const auto at = plan[static_cast<std::size_t>(k)];
					builder.set(x0 + at % 100, y0 + at / 100, Tile::Mat);
					plates += ", " + S(x0 + at % 100) + ", " + S(y0 + at / 100);
				}
				for (auto k = 0; k < Crates; k++) {
					const auto at = plan[static_cast<std::size_t>(k)];
					placed("crate", at % 100, at / 100, S(k) + plates);
				}
				break;
			}
			if (big == 3) {
				for (auto k = 0; k < Basins; k++) {
					placed("basin", 4 + k * 4, 8, S(k) + ", " + S(BasinGoal(layout.seed, i)));
				}
				break;
			}
			if (big == 0) {
				for (auto k = 0; k < Canvases; k++) {
					placed("canvas", 4 + (k % 3) * 4, 6 + (k / 3) * 2, S(k) + ", " + S(FirstCanvas(layout.seed, i)));
				}
				break;
			}
			placed("singer", 8, 9, S(Song(layout.seed, i)));
			for (auto k = 0; k < 3; k++) {
				placed("flower", 4 + k * 4, k == 1 ? 6 : 7, S(k) + ", " + S(Song(layout.seed, i)));
			}
			break;
		case RoomKind::Boss: placed("boss", 8, 5, S(place.theme.boss.species) + ", " + S(std::max(1, level - place.theme.boss.below))); break;
		}
	}
	for (auto d = 0; d < static_cast<int>(layout.doors.size()); d++) {
		const auto& door = layout.doors[static_cast<std::size_t>(d)];
		const auto& a = layout.rooms[static_cast<std::size_t>(door.from)];
		const auto& b = layout.rooms[static_cast<std::size_t>(door.to)];
		auto builder = FloorBuilder{ floors[static_cast<std::size_t>(a.floor)] };
		const auto [cx, cy] = Closing(layout, door);
		if (door.stairs) {
			const auto x0 = a.x * RoomWidth;
			const auto y0 = a.y * RoomHeight;
			auto upper = FloorBuilder{ floors[static_cast<std::size_t>(b.floor)] };
			builder.set(x0 + UpX, y0 + StairsY, Tile::Up);
			upper.set(x0 + DownX, y0 + StairsY, Tile::Down);
			for (const auto side : { -1, 1 }) {
				// (Only where what closes them could be walked around : between them the player has to be well in the middle)
				if (door.lock != Lock::None) {
					builder.set(x0 + UpX + side, y0 + StairsY, Tile::Floor, Tile::Log);
				}
			}
			builder.event(x0 + UpX, y0 + StairsY, 2, "Levels/teleport.miniska, " + place.id + "_" + S(b.floor) + ", " + S(x0 + DownX) + ", " + S(y0 + StairsY + 1));
			upper.event(x0 + DownX, y0 + StairsY, 2, "Levels/teleport.miniska, " + place.id + "_" + S(a.floor) + ", " + S(x0 + UpX) + ", " + S(y0 + StairsY + 2));
		} else if (a.y == b.y) {
			builder.set(cx, cy, Tile::Floor);
			builder.set(cx + 1, cy, Tile::Floor);
		} else {
			for (auto y = cy; y < cy + 3; y++) {
				builder.set(cx, y, Tile::Floor);
			}
		}
		if (door.lock != Lock::None) {
			const auto what = door.lock == Lock::Key ? "door" : door.lock == Lock::Type ? "obstacle" : door.lock == Lock::Champion ? "gate" : "bossdoor";
			builder.event(cx, cy, 0, script + "place, " + what + ", " + S(cx) + ", " + S(cy) + ", " + place.id + ", d" + S(d) + (door.type.empty() ? "" : ", " + door.type));
		}
	}
	return floors;
}

std::string dungeon::CheckFloors(const Layout& layout, const std::vector<Floor>& floors) {
	// What is walked to from the start, through the stairs, some doors closed ; the blocks of characters block
	const auto reach = [&](const std::set<int>& closed) {
		auto walls = std::set<std::pair<int, std::pair<int, int>>>{};
		for (const auto d : closed) {
			walls.insert({ layout.rooms[static_cast<std::size_t>(layout.doors[static_cast<std::size_t>(d)].from)].floor, Closing(layout, layout.doors[static_cast<std::size_t>(d)]) });
		}
		auto rooms = std::set<int>{};
		auto seen = std::set<std::pair<int, std::pair<int, int>>>{ { 0, Start(layout) } };
		auto queue = std::deque<std::pair<int, std::pair<int, int>>>{ { 0, Start(layout) } };
		while (!queue.empty()) {
			const auto [f, block] = queue.front();
			queue.pop_front();
			const auto [x, y] = block;
			const auto& floor = floors[static_cast<std::size_t>(f)];
			for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
				const auto& room = layout.rooms[static_cast<std::size_t>(i)];
				// (In front of what stands at the top of the room, 8 4)
				if (room.floor == f && x == room.x * RoomWidth + 8 && y == room.y * RoomHeight + 6) {
					rooms.insert(i);
				}
			}
			auto next = std::vector<std::pair<int, std::pair<int, int>>>{ { f, { x + 1, y } }, { f, { x - 1, y } }, { f, { x, y + 1 } }, { f, { x, y - 1 } } };
			const auto tile = floor.base[static_cast<std::size_t>(y * floor.width + x)];
			if (tile == Tile::Up) {
				next.push_back({ f + 1, { x - UpX + DownX, y + 1 } });
			} else if (tile == Tile::Down) {
				next.push_back({ f - 1, { x - DownX + UpX, y + 2 } });
			}
			for (const auto& n : next) {
				if (n.first >= 0 && n.first < static_cast<int>(floors.size()) && floors[static_cast<std::size_t>(n.first)].walk(n.second.first, n.second.second) && walls.count(n) == 0 && seen.insert(n).second) {
					queue.push_back(n);
				}
			}
		}
		return rooms;
	};
	if (reach({}).size() != layout.rooms.size()) {
		return "a room cannot be walked to";
	}
	for (auto d = 0; d < static_cast<int>(layout.doors.size()); d++) {
		if (layout.doors[static_cast<std::size_t>(d)].lock != Lock::None && reach({ d }).count(layout.doors[static_cast<std::size_t>(d)].to) != 0) {
			return "the closed door " + std::to_string(d) + " can be walked around";
		}
	}
	for (const auto& floor : floors) {
		for (auto x = 0; x < floor.width; x++) {
			if (floor.walk(x, 0) || floor.walk(x, floor.height - 1)) {
				return "an opening on the edge of a floor";
			}
		}
	}
	return "";
}
