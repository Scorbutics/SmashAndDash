#include "Floors.h"
#include "DungeonFiles.h"
#include <algorithm>
#include <cstdlib>
#include <deque>
#include <set>
#include <tuple>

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

	int Roll(std::uint64_t& value, const int n) {
		value = value * 6364136223846793005ULL + 1442695040888963407ULL;
		return static_cast<int>((value >> 33U) % static_cast<std::uint64_t>(n));
	}

	// The numbers of a room, of a door
	std::uint64_t Numbers(const Layout& layout, const int what, const std::uint64_t salt) {
		std::uint64_t value = layout.seed * 2654435761ULL + static_cast<std::uint64_t>(what) * 8191ULL + salt * 104729ULL;
		Roll(value, 2);
		return value;
	}

	// Where a door is along its wall (the block, of the room), and how many blocks wide (in the middle of it)
	std::pair<int, int> Along(const Layout& layout, const int d) {
		const auto& door = layout.doors[static_cast<std::size_t>(d)];
		const auto& a = layout.rooms[static_cast<std::size_t>(door.from)];
		const auto& b = layout.rooms[static_cast<std::size_t>(door.to)];
		auto value = Numbers(layout, d, 5);
		const auto at = a.y == b.y ? 4 + Roll(value, 6) : 6 + Roll(value, 5);
		return { at, door.lock == Lock::None && !door.stairs && Roll(value, 5) < 2 ? 3 : 1 };
	}

	// The block where a door is closed
	std::pair<int, int> Closing(const Layout& layout, const int d) {
		const auto& door = layout.doors[static_cast<std::size_t>(d)];
		const auto& a = layout.rooms[static_cast<std::size_t>(door.from)];
		const auto& b = layout.rooms[static_cast<std::size_t>(door.to)];
		const auto x = std::min(a.x, b.x) * RoomWidth;
		const auto y = std::min(a.y, b.y) * RoomHeight;
		if (door.stairs) {
			return { a.x * RoomWidth + UpX, a.y * RoomHeight + StairsY + 1 };
		}
		const auto at = Along(layout, d).first;
		return a.y == b.y ? std::make_pair(x + RoomWidth - 1, a.y * RoomHeight + at) : std::make_pair(a.x * RoomWidth + at, y + RoomHeight - 1);
	}

	// The blocks of a room where its doors and its stairs lead
	std::vector<std::pair<int, int>> Ways(const Layout& layout, const int room) {
		const auto& here = layout.rooms[static_cast<std::size_t>(room)];
		auto ways = std::vector<std::pair<int, int>>{};
		for (auto d = 0; d < static_cast<int>(layout.doors.size()); d++) {
			const auto& door = layout.doors[static_cast<std::size_t>(d)];
			if (door.from != room && door.to != room) {
				continue;
			}
			const auto& there = layout.rooms[static_cast<std::size_t>(door.from == room ? door.to : door.from)];
			const auto [at, wide] = Along(layout, d);
			if (door.stairs) {
				const auto x = there.floor > here.floor ? UpX : DownX;
				for (auto y = StairsY; y <= StairsY + 3; y++) {
					for (auto dx = -1; dx <= 1; dx++) {
						ways.push_back({ x + dx, y });
					}
				}
				continue;
			}
			for (auto k = -(wide / 2); k <= wide / 2; k++) {
				for (auto in = 0; in < 2; in++) {
					if (there.y == here.y) {
						ways.push_back({ there.x > here.x ? RoomWidth - 2 - in : 1 + in, at + k });
					} else {
						ways.push_back({ at + k, there.y > here.y ? RoomHeight - 2 - in : 2 + in });
					}
				}
			}
		}
		if (here.kind == RoomKind::Entrance) {
			for (auto dx = -1; dx <= 1; dx++) {
				ways.push_back({ MiddleX + dx, RoomHeight - 2 });
				ways.push_back({ MiddleX + dx, RoomHeight - 3 });
			}
		}
		return ways;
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

void dungeon::FinishWalls(Floor& floor) {
	// The face of the walls with the floor below, the edges of the others ; the banks of the water
	const auto tile = [&floor](const int x, const int y) { return x < 0 || y < 0 || x >= floor.width || y >= floor.height ? Tile::WallTop : floor.middle[static_cast<std::size_t>(y * floor.width + x)]; };
	const auto wall = [](const Tile t) { return t == Tile::WallTop || t == Tile::WallFace || (t >= Tile::Edge && t < Tile::Water); };
	const auto ground = [&](const int x, const int y) {
		return x >= 0 && y >= 0 && x < floor.width && y < floor.height && floor.base[static_cast<std::size_t>(y * floor.width + x)] != Tile::None && !wall(tile(x, y));
	};
	for (auto y = 0; y < floor.height; y++) {
		for (auto x = 0; x < floor.width; x++) {
			auto& here = floor.middle[static_cast<std::size_t>(y * floor.width + x)];
			if (here == Tile::WallTop) {
				const auto edges = (ground(x, y - 1) ? 1 : 0) + (ground(x + 1, y) ? 2 : 0) + (ground(x - 1, y) ? 4 : 0);
				here = ground(x, y + 1) ? Tile::WallFace : edges == 0 ? Tile::WallTop : static_cast<Tile>(static_cast<int>(Tile::Edge) + edges);
			} else if (IsWater(here)) {
				const auto bank = [&](const int dx, const int dy, const int bit) { return IsWater(tile(x + dx, y + dy)) ? 0 : bit; };
				here = static_cast<Tile>(static_cast<int>(Tile::Water) + bank(0, -1, 1) + bank(1, 0, 2) + bank(0, 1, 4) + bank(-1, 0, 8));
			}
		}
	}
}

bool dungeon::Solid(Tile tile) {
	if (tile >= Tile::LakeIce) {
		return tile == Tile::LakeIceWall || (tile >= Tile::LakeFace && tile < Tile::LakeEnd);
	}
	if (tile >= Tile::Tower) {
		return tile >= Tile::TowerFace && tile <= Tile::TowerVoid;
	}
	return tile >= Tile::Edge || tile == Tile::WallTop || tile == Tile::WallFace || tile == Tile::Log || tile == Tile::Spring || tile == Tile::Mushroom;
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

int dungeon::SmallPuzzle(const Place& place, const std::uint64_t seed, const int nth) {
	std::uint64_t value = seed * 2654435761ULL + 1009ULL;
	const auto own = Roll(value, 2) == 0;
	const auto count = GameKeyPuzzles + static_cast<int>(place.theme.smallKeys.size());
	const auto drawn = Roll(value, count);
	// (The tower has none of its own ; a land, those of the base faction it is like)
	const auto base = borders::Like(place.theme.faction);
	return ((place.first || (own && base < 4) ? base : drawn) + nth * (1 + static_cast<int>(seed % 3))) % count;
}

int dungeon::BigPuzzle(const Place& place, const std::uint64_t seed) {
	std::uint64_t value = seed * 2654435761ULL + 2003ULL;
	const auto own = Roll(value, 2) == 0;
	const auto drawn = Roll(value, GameKeyPuzzles + static_cast<int>(place.theme.bigKeys.size()));
	const auto base = borders::Like(place.theme.faction);
	return place.first || (own && base < 4) ? base : drawn;
}

const dungeon::Puzzle* dungeon::KeyPuzzle(const Place& place, const int puzzle, const bool big) {
	const auto& packs = big ? place.theme.bigKeys : place.theme.smallKeys;
	return puzzle >= GameKeyPuzzles && puzzle - GameKeyPuzzles < static_cast<int>(packs.size()) ? &packs[static_cast<std::size_t>(puzzle - GameKeyPuzzles)] : nullptr;
}

std::string dungeon::KeyPuzzleName(const Place& place, const int puzzle, const bool big) {
	static const char* small[] = { "pots", "lanterns", "dials", "shells" };
	static const char* bigs[] = { "canvases", "song", "crates", "basins" };
	if (const auto* pack = KeyPuzzle(place, puzzle, big)) {
		return pack->name;
	}
	return puzzle >= 0 && puzzle < GameKeyPuzzles ? (big ? bigs : small)[puzzle] : "";
}

int dungeon::KeyRoomPuzzle(const Layout& layout, const Place& place, const int room) {
	const auto kind = layout.rooms[static_cast<std::size_t>(room)].kind;
	if (kind == RoomKind::BossKey) {
		return BigPuzzle(place, layout.seed);
	}
	if (kind != RoomKind::Key) {
		return -1;
	}
	// (The rooms of a small key before it : another puzzle each)
	auto nth = 0;
	for (auto i = 0; i < room; i++) {
		nth += layout.rooms[static_cast<std::size_t>(i)].kind == RoomKind::Key ? 1 : 0;
	}
	return SmallPuzzle(place, layout.seed, nth);
}

const dungeon::Puzzle* dungeon::PackKeyPuzzle(const Layout& layout, const Place& place, const int room) {
	const auto puzzle = KeyRoomPuzzle(layout, place, room);
	return puzzle < 0 ? nullptr : KeyPuzzle(place, puzzle, layout.rooms[static_cast<std::size_t>(room)].kind == RoomKind::BossKey);
}

bool dungeon::Locks(const Layout& layout, const int room) {
	if (layout.rooms[static_cast<std::size_t>(room)].kind != RoomKind::Fight) {
		return false;
	}
	auto before = 0;
	for (auto i = 0; i < room; i++) {
		before += layout.rooms[static_cast<std::size_t>(i)].kind == RoomKind::Fight ? 1 : 0;
	}
	return (before + static_cast<int>(layout.seed % 2)) % 2 == 0;
}

std::vector<int> dungeon::WildOf(const Place& place, const std::uint64_t seed) {
	auto list = place.theme.wild;
	std::uint64_t value = seed * 2654435761ULL + 4001ULL;
	const auto count = place.first ? std::size_t{ 2 } : std::size_t{ 3 };
	while (list.size() > count) {
		// (The first one of its theme is always there)
		list.erase(list.begin() + 1 + Roll(value, static_cast<int>(list.size()) - 1));
	}
	return list;
}

std::vector<int> dungeon::TowerDesigns(const Layout& layout, const Place& place) {
	enum { Eye, Coils, Bolt, Star, Spiral, Traces, Frieze, Ruin, Moon, Wheel, Ring, Banks };
	auto result = std::vector<int>{};
	for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
		const auto& room = layout.rooms[static_cast<std::size_t>(i)];
		if (room.kind == RoomKind::Boss) {
			result.push_back(Eye);
		} else if (room.kind == RoomKind::Champion) {
			result.push_back(Star);
		} else if (room.kind == RoomKind::Rest) {
			result.push_back(Moon);
		} else if (room.kind == RoomKind::Entrance) {
			result.push_back(Wheel);
		} else if (room.kind == RoomKind::BossKey || RoomPuzzle(layout, place, i) >= 0) {
			// (In turn)
			const auto same = std::count_if(result.begin(), result.end(), [](const int d) { return d == Frieze || d == Ring || d == Banks; });
			constexpr int Own[] = { Frieze, Ring, Banks };
			result.push_back(Own[(static_cast<std::size_t>(same) + layout.seed) % 3]);
		} else {
			// (The least seen so far, not next to the same one ; the ruin, where nobody goes : a wing)
			auto best = -1;
			auto score = 0.;
			for (const auto design : { Coils, Bolt, Spiral, Traces, Ruin, Wheel }) {
				auto s = static_cast<double>(((layout.seed + 77) * 2654435761ULL + static_cast<std::uint64_t>(i) * 40503ULL * 7919ULL + static_cast<std::uint64_t>(design) * 104729ULL * 613ULL) % 997ULL) / 1108. + (design == Ruin ? (room.wing ? -0.6 : 0.6) : 0.);
				for (auto j = 0; j < i; j++) {
					const auto& other = layout.rooms[static_cast<std::size_t>(j)];
					const auto beside = other.floor == room.floor && std::abs(other.x - room.x) <= 1 && std::abs(other.y - room.y) <= 1;
					s += result[static_cast<std::size_t>(j)] == static_cast<int>(design) ? (beside ? 100. : 1.) : 0.;
				}
				if (best < 0 || s < score) {
					best = static_cast<int>(design);
					score = s;
				}
			}
			result.push_back(best);
		}
	}
	return result;
}

namespace {
	// Its treasure, or a fight room that does not close ; never a room with stairs
	bool HasPuzzle(const dungeon::Layout& layout, const int room) {
		const auto kind = layout.rooms[static_cast<std::size_t>(room)].kind;
		if (kind != dungeon::RoomKind::Treasure && (kind != dungeon::RoomKind::Fight || dungeon::Locks(layout, room))) {
			return false;
		}
		return std::none_of(layout.doors.begin(), layout.doors.end(), [room](const auto& door) { return door.stairs && (door.from == room || door.to == room); });
	}
}

int dungeon::RoomPuzzle(const Layout& layout, const Place& place, const int room) {
	if (!HasPuzzle(layout, room)) {
		return -1;
	}
	// (Those of its theme, one after the other : Data/Dungeons)
	auto before = 0;
	for (auto i = 0; i < room; i++) {
		before += HasPuzzle(layout, i) ? 1 : 0;
	}
	return static_cast<int>((layout.seed / 3 + static_cast<std::uint64_t>(before)) % place.theme.puzzles.size());
}

std::pair<int, int> dungeon::Spot(const Layout& layout, const Place& place, const int room, const int which) {
	if (const auto puzzle = RoomPuzzle(layout, place, room); puzzle >= 0) {
		const auto& kind = place.theme.puzzles[static_cast<std::size_t>(puzzle)];
		return std::make_pair(kind.spotX, kind.spotY);
	}
	switch (layout.rooms[static_cast<std::size_t>(room)].kind) {
	case RoomKind::Fight:
	case RoomKind::Nest:
	case RoomKind::Treasure:
	case RoomKind::Rest: {
		// (Off the stairs ; the second one in the other half)
		auto value = Numbers(layout, room, 7);
		const auto x = 5 + Roll(value, 3);
		const auto y = 4 + Roll(value, 2);
		const auto x2 = 9 + Roll(value, 3);
		const auto y2 = 7 + Roll(value, 3);
		const auto turned = Roll(value, 2) == 1;
		return turned != (which == 1) ? std::make_pair(x2, y2) : std::make_pair(x, y);
	}
	// (Off the way to the door behind it : any of its sides can be entered)
	case RoomKind::Champion: return { 10, 6 };
	case RoomKind::Boss: return { 8, 5 };
	default: return { 8, 4 };
	}
}

std::vector<dungeon::Ground> dungeon::Shape(const Layout& layout, const Place& place, const int room) {
	const auto& here = layout.rooms[static_cast<std::size_t>(room)];
	constexpr auto Size = static_cast<std::size_t>(RoomWidth * RoomHeight);
	using Grid = std::vector<Ground>;
	const auto at = [](const int x, const int y) { return static_cast<std::size_t>(y * RoomWidth + x); };
	const auto inside = [](const int x, const int y) { return x >= 1 && x <= RoomWidth - 2 && y >= 2 && y <= RoomHeight - 2; };
	auto open = Grid(Size, Ground::Wall);
	for (auto y = 2; y <= RoomHeight - 2; y++) {
		for (auto x = 1; x <= RoomWidth - 2; x++) {
			open[at(x, y)] = Ground::Floor;
		}
	}
	// What stays floor : the ways, around what stands there
	auto kept = std::set<std::pair<int, int>>{};
	const auto ways = Ways(layout, room);
	kept.insert(ways.begin(), ways.end());
	const auto fight = here.kind == RoomKind::Fight;
	auto things = std::vector<std::pair<int, int>>{ Spot(layout, place, room) };
	if (fight) {
		things.push_back(Spot(layout, place, room, 1));
	}
	for (const auto& [tx, ty] : things) {
		for (auto dy = -1; dy <= 2; dy++) {
			for (auto dx = -1; dx <= 1; dx++) {
				kept.insert({ tx + dx, ty + dy });
			}
		}
	}
	// (A puzzle that fills it : a room's, a pack's of a key)
	if (RoomPuzzle(layout, place, room) >= 0 || PackKeyPuzzle(layout, place, room) != nullptr) {
		return open;
	}
	const auto drawn = fight || here.kind == RoomKind::Nest || here.kind == RoomKind::Treasure || here.kind == RoomKind::Rest;
	auto value = Numbers(layout, room, 11);
	auto grid = open;
	const auto fill = [&](int x0, int y0, int x1, int y1, Ground what) {
		for (auto y = std::min(y0, y1); y <= std::max(y0, y1); y++) {
			for (auto x = std::min(x0, x1); x <= std::max(x0, x1); x++) {
				if (inside(x, y)) {
					grid[at(x, y)] = what;
				}
			}
		}
	};
	const auto corners = [&](const int most, const int tall) {
		auto mask = 1 + Roll(value, 15);
		if (Roll(value, 3) == 0) {
			mask = 15;
		}
		const auto same = Roll(value, 2) == 0;
		auto w = 2 + Roll(value, most - 1);
		auto h = 2 + Roll(value, tall - 1);
		for (auto k = 0; k < 4; k++) {
			if ((mask >> k) & 1) {
				fill((k & 1) ? RoomWidth - 1 - w : 1, (k & 2) ? RoomHeight - 1 - h : 2, (k & 1) ? RoomWidth - 2 : w, (k & 2) ? RoomHeight - 2 : 1 + h, Ground::Wall);
			}
			if (!same) {
				w = 2 + Roll(value, most - 1);
				h = 2 + Roll(value, tall - 1);
			}
		}
	};
	// A way three blocks wide between two places
	const auto carve = [&](const std::pair<int, int> from, const std::pair<int, int> to) {
		const auto tunnel = [&](int x0, int y0, int x1, int y1) { fill(std::min(x0, x1), std::min(y0, y1), std::max(x0, x1) + 1, std::max(y0, y1) + 1, Ground::Floor); };
		if (Roll(value, 2) == 0) {
			tunnel(from.first, from.second, to.first, from.second);
			tunnel(to.first, from.second, to.first, to.second);
		} else {
			tunnel(from.first, from.second, from.first, to.second);
			tunnel(from.first, to.second, to.first, to.second);
		}
	};
	const auto reach = [&](const Grid& g, const std::pair<int, int> from) {
		auto seen = std::set<std::pair<int, int>>{ from };
		auto queue = std::deque<std::pair<int, int>>{ from };
		while (!queue.empty()) {
			const auto [x, y] = queue.front();
			queue.pop_front();
			for (const auto& [dx, dy] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } }) {
				if (inside(x + dx, y + dy) && g[at(x + dx, y + dy)] == Ground::Floor && seen.insert({ x + dx, y + dy }).second) {
					queue.push_back({ x + dx, y + dy });
				}
			}
		}
		return seen;
	};
	// (The start of the ways : a block of the room that is one, else what stands there)
	const auto root = std::make_pair(things[0].first, things[0].second + 1);
	if (drawn) {
		enum Style { Corners, Corridors, Cave, Partition, Lake, Colonnade };
		static const std::vector<Style> styles[] = { { Colonnade, Partition, Corners, Lake, Colonnade, Corridors }, { Cave, Corners, Corridors, Lake, Cave, Partition },
			{ Corridors, Partition, Colonnade, Corners, Lake, Corridors }, { Cave, Lake, Corners, Lake, Corridors, Cave }, { Colonnade, Corridors, Partition, Colonnade, Corners, Lake } };
		const auto style = styles[static_cast<std::size_t>(borders::Like(place.theme.faction))][static_cast<std::size_t>(Roll(value, 6))];
		switch (style) {
		case Corners: corners(5, 4); break;
		case Corridors: {
			grid.assign(Size, Ground::Wall);
			const auto hub = std::make_pair(6 + Roll(value, 4), 5 + Roll(value, 3));
			fill(hub.first - 1, hub.second - 1, hub.first + 2, hub.second + 1, Ground::Floor);
			for (const auto& way : ways) {
				carve(way, hub);
			}
			for (const auto& thing : things) {
				carve({ thing.first, thing.second + 1 }, hub);
			}
			break;
		}
		case Cave:
			for (auto y = 2; y <= RoomHeight - 2; y++) {
				for (auto x = 1; x <= RoomWidth - 2; x++) {
					grid[at(x, y)] = Roll(value, 100) < 42 ? Ground::Wall : Ground::Floor;
				}
			}
			for (auto turn = 0; turn < 3; turn++) {
				const auto before = grid;
				for (auto y = 2; y <= RoomHeight - 2; y++) {
					for (auto x = 1; x <= RoomWidth - 2; x++) {
						auto walls = 0;
						for (auto dy = -1; dy <= 1; dy++) {
							for (auto dx = -1; dx <= 1; dx++) {
								walls += before[at(x + dx, y + dy)] == Ground::Wall ? 1 : 0;
							}
						}
						grid[at(x, y)] = walls >= 5 ? Ground::Wall : Ground::Floor;
					}
				}
			}
			break;
		case Partition:
			if (Roll(value, 2) == 0) {
				const auto x = 5 + Roll(value, 6);
				fill(x, 2, x + 1, RoomHeight - 2, Ground::Wall);
				const auto gap = 3 + Roll(value, 7);
				fill(x, gap, x + 1, gap + 1, Ground::Floor);
			} else {
				const auto y = 5 + Roll(value, 3);
				fill(1, y, RoomWidth - 2, y + 1, Ground::Wall);
				const auto gap = 2 + Roll(value, 11);
				fill(gap, y, gap + 2, y + 1, Ground::Floor);
			}
			if (Roll(value, 2) == 0) {
				corners(3, 3);
			}
			break;
		case Lake:
			if (Roll(value, 3) == 0) {
				// (A stream across)
				const auto x = 5 + Roll(value, 5);
				fill(x, 2, x + 1 + Roll(value, 2), RoomHeight - 2, Ground::Water);
			} else if (Roll(value, 2) == 0) {
				fill(3, 4, RoomWidth - 4, RoomHeight - 4, Ground::Water);
			} else {
				const auto w = 3 + Roll(value, 3);
				fill(2, 3, 1 + w, RoomHeight - 3, Ground::Water);
				fill(RoomWidth - 2 - w, 3, RoomWidth - 3, RoomHeight - 3, Ground::Water);
			}
			break;
		case Colonnade:
			if (Roll(value, 2) == 0) {
				corners(3, 3);
			}
			break;
		}
		for (const auto& [x, y] : kept) {
			fill(x, y, x, y, Ground::Floor);
		}
		for (const auto& way : kept) {
			if (reach(grid, root).count(way) == 0) {
				carve(way, root);
			}
		}
		// No passage of one block : a floor that is in no square of 2 x 2 goes ; then what is walked to no more
		const auto before = grid;
		for (auto y = 2; y <= RoomHeight - 2; y++) {
			for (auto x = 1; x <= RoomWidth - 2; x++) {
				if (before[at(x, y)] != Ground::Floor || kept.count({ x, y }) != 0) {
					continue;
				}
				auto square = false;
				auto water = false;
				for (const auto& [dx, dy] : { std::pair{ 1, 1 }, std::pair{ -1, 1 }, std::pair{ 1, -1 }, std::pair{ -1, -1 } }) {
					square = square || (before[at(x + dx, y)] == Ground::Floor && before[at(x, y + dy)] == Ground::Floor && before[at(x + dx, y + dy)] == Ground::Floor);
					water = water || before[at(x + dx, y)] == Ground::Water || before[at(x, y + dy)] == Ground::Water;
				}
				if (!square) {
					grid[at(x, y)] = water ? Ground::Water : Ground::Wall;
				}
			}
		}
		const auto walked = reach(grid, root);
		for (const auto& way : kept) {
			if (walked.count(way) == 0) {
				grid = open;
				break;
			}
		}
		const auto last = reach(grid, root);
		for (auto y = 2; y <= RoomHeight - 2; y++) {
			for (auto x = 1; x <= RoomWidth - 2; x++) {
				if (grid[at(x, y)] == Ground::Floor && last.count({ x, y }) == 0) {
					grid[at(x, y)] = Ground::Wall;
				}
			}
		}
		// The pillars : nothing but floor around them, so they close no way
		const auto space = [&](const int x, const int y) {
			for (auto dy = -1; dy <= 1; dy++) {
				for (auto dx = -1; dx <= 1; dx++) {
					if (!inside(x + dx, y + dy) || grid[at(x + dx, y + dy)] != Ground::Floor) {
						return false;
					}
				}
			}
			return kept.count({ x, y }) == 0;
		};
		if (style == Colonnade) {
			const auto step = 3 + Roll(value, 2);
			for (auto y = 3; y <= RoomHeight - 3; y += 3) {
				for (auto x = 2 + Roll(value, 2); x <= RoomWidth - 3; x += step) {
					if (space(x, y)) {
						grid[at(x, y)] = Ground::Pillar;
					}
				}
			}
		}
		for (auto k = 2 + Roll(value, 4); k > 0; k--) {
			const auto x = 2 + Roll(value, RoomWidth - 4);
			const auto y = 3 + Roll(value, RoomHeight - 5);
			if (space(x, y)) {
				grid[at(x, y)] = Ground::Thing;
			}
		}
		return grid;
	}
	// (The crates are walked around by the walls)
	const auto crates = here.kind == RoomKind::BossKey && BigPuzzle(place, layout.seed) == 2;
	if (!crates && Roll(value, 4) != 0) {
		corners(2, 2);
		for (const auto& [x, y] : kept) {
			fill(x, y, x, y, Ground::Floor);
		}
	}
	return grid;
}

std::pair<int, int> dungeon::Start(const Layout& layout) {
	const auto& room = layout.rooms[static_cast<std::size_t>(layout.entrance)];
	return { room.x * RoomWidth + MiddleX, room.y * RoomHeight + RoomHeight - 3 };
}

std::vector<dungeon::Floor> dungeon::Build(const Layout& layout, const Place& place) {
	const auto wild = WildOf(place, layout.seed);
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
	const auto big = BigPuzzle(place, layout.seed);
	auto keys = 0;
	const auto script = std::string{ "Levels/dungeon.miniska, " };
	for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
		const auto& room = layout.rooms[static_cast<std::size_t>(i)];
		auto builder = FloorBuilder{ floors[static_cast<std::size_t>(room.floor)] };
		const auto x0 = room.x * RoomWidth;
		const auto y0 = room.y * RoomHeight;
		const auto shape = Shape(layout, place, i);
		for (auto y = 0; y < RoomHeight; y++) {
			for (auto x = 0; x < RoomWidth; x++) {
				const auto ground = shape[static_cast<std::size_t>(y * RoomWidth + x)];
				const auto floor = ((layout.seed >> 3U) + static_cast<std::uint64_t>(x * 73 + y * 151 + x * y * 31 + i * 57)) % 29 == 0 ? Tile::FloorKnot : Tile::Floor;
				builder.set(x0 + x, y0 + y, ground == Ground::Wall ? Tile::WallTop : ground == Ground::Water ? Tile::Water : floor,
					ground == Ground::Pillar ? Tile::Log : ground == Ground::Thing ? Tile::Mushroom : Tile::None);
			}
		}
		const auto placed = [&](const std::string& what, int x, int y, const std::string& more = "") {
			builder.event(x0 + x, y0 + y, 0, script + "place, " + what + ", " + S(x0 + x) + ", " + S(y0 + y) + ", " + place.id + ", " + S(i) + (more.empty() ? "" : ", " + more));
		};
		const auto level = RoomLevel(layout, place, i);
		const auto [sx, sy] = Spot(layout, place, i);
		// The room of a puzzle (Levels/puzzles/play/<name>.miniska) : the first time its floor is loaded
		const auto puzzleRoom = [&](const Puzzle& kind, const int x, const int y) {
			builder.event(x0 + x, y0 + y, 0, "Levels/puzzles/play/" + kind.name + ".miniska, room, " + S(x0) + ", " + S(y0) + ", " + place.id + ", " + S(i) + ", "
				+ S(1 + static_cast<int>((layout.seed / 5 + static_cast<std::uint64_t>(i) * 7919) % 100000)));
		};
		// A pack's puzzle of a key : its key caged on its spot (its name : Levels/dungeon.miniska asks its room for the hint), the room of the puzzle
		const auto keyed = [&](const Puzzle& kind, const std::string& what) {
			placed(what, kind.spotX, kind.spotY, kind.name);
			puzzleRoom(kind, kind.spotX, kind.spotY);
		};
		// A puzzle that fills the room (Levels/puzzles/play/<name>.miniska), its chest (sealed until it is solved, or not)
		const auto puzzled = [&](const int puzzle, const std::string& more) {
			const auto& kind = place.theme.puzzles[static_cast<std::size_t>(puzzle)];
			placed("chest", sx, sy, (kind.sealed ? std::string{ "sealed" } : std::string{ "open" }) + more);
			puzzleRoom(kind, sx, sy);
		};
		// (The events read by the script : a room, its lines, the blocks of each)
		if (const auto traps = Traps(layout, place, i); !traps.empty()) {
			auto text = "Levels/trap.miniska, room, " + S(borders::Like(place.theme.faction) % 4) + ", " + S(static_cast<int>(layout.seed % 1000) + i * 7) + ", " + S(static_cast<int>(traps.size()));
			for (const auto& line : traps) {
				text += ", " + S(static_cast<int>(line.size()));
				for (const auto& [tx, ty] : line) {
					text += ", " + S(x0 + tx) + ", " + S(y0 + ty);
				}
			}
			builder.event(x0 + traps.front().front().first, y0 + traps.front().front().second, 0, text);
		}
		switch (room.kind) {
		case RoomKind::Entrance:
			// (A spring : a team beaten comes back to it)
			builder.set(x0 + 11, y0 + 9, Tile::Floor, Tile::Spring);
			builder.event(x0 + 11, y0 + 9, 1, "Levels/rest.miniska");
			builder.set(x0 + MiddleX, y0 + RoomHeight - 2, Tile::Mat);
			// (The lift to the roof of a tower, once it is in peace)
			if (place.theme.faction == borders::Tower()) {
				builder.event(x0 + 5, y0 + 9, 0, "Levels/socket.miniska, lift, " + place.id + ", " + S(x0 + 5) + ", " + S(y0 + 9));
			}
			// (A block further : the player comes from the block behind its arrival, which is not to be the hollow, that blocks)
			builder.event(x0 + MiddleX, y0 + RoomHeight - 2, 2, "Levels/teleport.miniska, " + place.map + ", " + S(place.x) + ", " + S(place.y + 1));
			break;
		case RoomKind::Fight:
			if (const auto puzzle = RoomPuzzle(layout, place, i); puzzle >= 0) {
				puzzled(puzzle, ", small");
				break;
			}
			if (Locks(layout, i)) {
				// Two of them, a third one further (a pack : its leader) ; on a floor far from the entrance, rather
				const auto pack = room.part >= 2 && (layout.seed / 11 + static_cast<std::uint64_t>(i)) % 2 == 0;
				auto mobs = std::vector<std::tuple<int, int, std::string, int, int>>{};
				const auto species = wild[static_cast<std::size_t>(i) % wild.size()];
				mobs.emplace_back(species, level, pack ? "leader" : "ordinary", sx, sy);
				mobs.emplace_back(pack ? species : wild[static_cast<std::size_t>(i + 1) % wild.size()], level, "ordinary", Spot(layout, place, i, 1).first, Spot(layout, place, i, 1).second);
				if (pack) {
					mobs.emplace_back(species, std::max(1, level - 1), "ordinary", sx + (sx < MiddleX ? 1 : -1), sy + 1);
				}
				auto ways = std::string{};
				auto wayCount = 0;
				auto text = std::string{ "Levels/room.miniska, enter, " + place.id + ", " + S(i) + ", " + S(x0) + ", " + S(y0) + ", " + S(static_cast<int>(mobs.size())) };
				auto wilds = std::string{};
				for (const auto& [id, mobLevel, grade, mx, my] : mobs) {
					wilds += ", " + S(id) + ", " + S(mobLevel) + ", " + grade + ", " + S(x0 + mx) + ", " + S(y0 + my);
				}
				auto triggers = std::vector<std::pair<int, int>>{};
				for (auto d = 0; d < static_cast<int>(layout.doors.size()); d++) {
					const auto& door = layout.doors[static_cast<std::size_t>(d)];
					if (door.from != i && door.to != i) {
						continue;
					}
					const auto& there = layout.rooms[static_cast<std::size_t>(door.from == i ? door.to : door.from)];
					const auto [along, wide] = Along(layout, d);
					if (door.stairs) {
						const auto x = there.floor > room.floor ? UpX : DownX;
						ways += ", " + S(x0 + x) + ", " + S(y0 + StairsY);
						wayCount++;
						triggers.emplace_back(x, StairsY + 2);
						continue;
					}
					for (auto k = -(wide / 2); k <= wide / 2; k++) {
						wayCount++;
						if (there.y == room.y) {
							const auto right = there.x > room.x;
							ways += ", " + S(x0 + (right ? RoomWidth - 1 : 0)) + ", " + S(y0 + along + k);
							triggers.emplace_back(right ? RoomWidth - 3 : 2, along + k);
						} else {
							const auto below = there.y > room.y;
							ways += ", " + S(x0 + along + k) + ", " + S(y0 + (below ? RoomHeight - 1 : 1));
							triggers.emplace_back(along + k, below ? RoomHeight - 3 : 3);
						}
					}
				}
				text += ", " + S(wayCount) + wilds + ways;
				for (const auto& [tx, ty] : triggers) {
					builder.event(x0 + tx, y0 + ty, 2, text);
				}
				break;
			}
			placed("wild", sx, sy, S(wild[static_cast<std::size_t>(i) % wild.size()]) + ", " + S(level));
			placed("wild", Spot(layout, place, i, 1).first, Spot(layout, place, i, 1).second, S(wild[static_cast<std::size_t>(i + room.part + 1) % wild.size()]) + ", " + S(level));
			break;
		case RoomKind::Nest: placed("nest", sx, sy, S(place.theme.nests.at(room.type)) + ", " + S(level) + ", " + room.type); break;
		// (The small key : once the lanterns are all lit, each one lights or puts out its neighbours too)
		case RoomKind::Key: {
			const auto small = SmallPuzzle(place, layout.seed, keys++);
			if (const auto* pack = KeyPuzzle(place, small, false)) {
				keyed(*pack, "key");
				break;
			}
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
		}
		case RoomKind::Treasure:
			if (const auto puzzle = RoomPuzzle(layout, place, i); puzzle < 0) {
				placed("chest", sx, sy);
			} else {
				puzzled(puzzle, "");
			}
			break;
		case RoomKind::Rest:
			builder.set(x0 + sx, y0 + sy, Tile::Floor, Tile::Spring);
			builder.event(x0 + sx, y0 + sy, 1, "Levels/rest.miniska");
			break;
		// (The levels of the guardians : what a team that fought its way to them is about, their grade adds to them : 8, 10
		// Off the way to the door behind it : any of its sides can be entered)
		case RoomKind::Champion: {
			const auto champion = ChampionOf(place.theme, layout.seed);
			placed("champion", sx, sy, S(champion.species) + ", " + S(ChampionLevel(layout, place, i)));
			break;
		}
		// (The big key : once the flowers are picked in the order the white one sings)
		case RoomKind::BossKey:
			if (const auto* pack = KeyPuzzle(place, big, true)) {
				keyed(*pack, "bosskey");
				break;
			}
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
		case RoomKind::Boss: {
			const auto boss = BossOf(place.theme, layout.seed);
			placed("boss", sx, sy, S(boss.species) + ", " + S(BossLevel(layout, place)) + ", " + S(place.theme.faction) + (place.small >= 0 ? ", " + S(place.small) : ""));
			break;
		}
		}
	}
	for (auto d = 0; d < static_cast<int>(layout.doors.size()); d++) {
		const auto& door = layout.doors[static_cast<std::size_t>(d)];
		const auto& a = layout.rooms[static_cast<std::size_t>(door.from)];
		const auto& b = layout.rooms[static_cast<std::size_t>(door.to)];
		auto builder = FloorBuilder{ floors[static_cast<std::size_t>(a.floor)] };
		const auto [cx, cy] = Closing(layout, d);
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
			// (A masterpiece : its faction and the floor they lead to, its banner : Levels/titles.miniska)
			// (A masterpiece, a dungeon of the Beyond, a tower of a pack : the banner of each floor)
			const auto titled = [&place](const int floor) { return place.small < 0 && (place.theme.faction < borders::LandCount() || !place.theme.variant.empty()) ? ", " + S(place.theme.faction) + ", " + S(floor) : std::string{}; };
			builder.event(x0 + UpX, y0 + StairsY, 2, "Levels/teleport.miniska, " + place.id + "_" + S(b.floor) + ", " + S(x0 + DownX) + ", " + S(y0 + StairsY + 1) + titled(b.floor));
			upper.event(x0 + DownX, y0 + StairsY, 2, "Levels/teleport.miniska, " + place.id + "_" + S(a.floor) + ", " + S(x0 + UpX) + ", " + S(y0 + StairsY + 2) + titled(a.floor));
		} else {
			const auto wide = Along(layout, d).second / 2;
			for (auto k = -wide; k <= wide; k++) {
				if (a.y == b.y) {
					builder.set(cx, cy + k, Tile::Floor);
					builder.set(cx + 1, cy + k, Tile::Floor);
				} else {
					for (auto y = cy; y < cy + 3; y++) {
						builder.set(cx + k, y, Tile::Floor);
					}
				}
			}
		}
		if (door.lock != Lock::None) {
			const auto what = door.lock == Lock::Key ? "door" : door.lock == Lock::Type ? "obstacle" : door.lock == Lock::Champion ? "gate" : door.lock == Lock::Bar ? "bar" : "bossdoor";
			// (A bar : the way out of the side it is opened from)
			const auto from = door.lock != Lock::Bar ? std::string{} : std::string{ ", " } + (a.x < b.x ? "E" : a.x > b.x ? "O" : a.y < b.y ? "S" : "N");
			// (An ability of a pack : its sprite after it, Levels/dungeon.miniska opens it by its script)
			const auto pack = door.lock == Lock::Type ? PackAbilityOf(door.type) : std::nullopt;
			builder.event(cx, cy, 0, script + "place, " + what + ", " + S(cx) + ", " + S(cy) + ", " + place.id + ", d" + S(d) + (door.type.empty() ? "" : ", " + door.type)
				+ (pack ? ", " + S(pack->sprite) : std::string{}) + from);
		}
	}
	// The walls, once all of them stand
	for (auto& floor : floors) {
		FinishWalls(floor);
	}
	// The tower : its floors and its walls are not all the same (a pipe goes on along its wall)
	if (place.theme.faction == borders::Tower()) {
		for (auto& floor : floors) {
			for (auto y = 0; y < floor.height; y++) {
				for (auto x = 0; x < floor.width; x++) {
					const auto i = static_cast<std::size_t>(y * floor.width + x);
					const auto roll = static_cast<int>((static_cast<std::uint64_t>(x) * 7919U + static_cast<std::uint64_t>(y) * 6271U + layout.seed * 31U + static_cast<std::uint64_t>(x * y) * 131U) % 97U);
					// (The floor is a picture, DungeonFiles : what lies on it, a stair, a mat, goes over it)
					if (floor.base[i] == Tile::Up || floor.base[i] == Tile::Down || floor.base[i] == Tile::Mat) {
						floor.middle[i] = floor.base[i];
					}
					if (floor.base[i] != Tile::None) {
						floor.base[i] = Tile::Tower;
					}
					if (floor.middle[i] == Tile::WallFace) {
						floor.middle[i] = roll < 48 ? Tile::WallFace : static_cast<Tile>(static_cast<int>(Tile::TowerFace) + (roll < 60 ? 0 : roll < 72 ? 1 : roll < 82 ? 2 : roll < 89 ? 3 : 4));
					}
				}
			}
		}
	}
	// The ice cave (its kind glace, the chipset of the frozen lake) : its floors and its walls the winter's, half of its fight rooms ice the
	// trainer slides on (WorldState::footing)
	if (place.theme.kind == "glace") {
		constexpr auto Winter = 3;
		for (auto& floor : floors) {
			for (auto i = std::size_t{ 0 }; i < floor.base.size(); i++) {
				const auto variant = static_cast<int>((i * 2654435761U + layout.seed) % 7U);
				if (floor.base[i] == Tile::Floor || floor.base[i] == Tile::FloorKnot) {
					floor.base[i] = static_cast<Tile>(static_cast<int>(Tile::LakeFloor) + 4 * Winter + (variant < 4 ? 0 : variant - 3));
				}
				if (floor.middle[i] == Tile::WallFace) {
					floor.middle[i] = static_cast<Tile>(static_cast<int>(Tile::LakeFace) + Winter);
				}
			}
		}
		for (auto r = 0; r < static_cast<int>(layout.rooms.size()); r++) {
			const auto& room = layout.rooms[static_cast<std::size_t>(r)];
			if (room.kind != RoomKind::Fight || (static_cast<std::uint64_t>(r) * 7919U + layout.seed) % 2U != 0U || room.floor >= static_cast<int>(floors.size())) {
				continue;
			}
			auto& floor = floors[static_cast<std::size_t>(room.floor)];
			for (auto y = room.y * RoomHeight; y < (room.y + 1) * RoomHeight; y++) {
				for (auto x = room.x * RoomWidth; x < (room.x + 1) * RoomWidth; x++) {
					const auto i = static_cast<std::size_t>(y * floor.width + x);
					const auto tile = static_cast<int>(floor.base[i]);
					if (tile >= static_cast<int>(Tile::LakeFloor) && tile < static_cast<int>(Tile::LakeFace) && floor.middle[i] == Tile::None) {
						floor.base[i] = Tile::LakeIce;
					}
				}
			}
		}
	}
	return floors;
}

dungeon::Floor dungeon::Roof(const Layout& layout, const Place& place) {
	auto floor = Floor{};
	floor.name = place.id + "_" + S(RoofFloor);
	floor.width = RoomWidth;
	floor.height = RoomHeight;
	floor.base.assign(static_cast<std::size_t>(floor.width * floor.height), Tile::None);
	floor.middle.assign(floor.base.size(), Tile::None);
	// (Its crown is one painting, Graphic/RoofView : the tiles only say where one walks)
	const auto inside = [](const int x, const int y) {
		const auto dx = (static_cast<float>(x) - 8.F) / 5.5F, dy = (static_cast<float>(y) - 5.F) / 5.2F;
		return dx * dx + dy * dy <= 1.F;
	};
	for (auto y = 0; y < floor.height; y++) {
		for (auto x = 0; x < floor.width; x++) {
			const auto i = static_cast<std::size_t>(y * floor.width + x);
			floor.base[i] = Tile::TowerClear;
			floor.middle[i] = inside(x, y) ? Tile::None : Tile::TowerVoid;
		}
	}
	// (The forks of copper)
	for (const auto& [x, y] : { std::pair{ 4, 3 }, std::pair{ 12, 3 }, std::pair{ 4, 7 }, std::pair{ 12, 7 } }) {
		floor.middle[static_cast<std::size_t>(y * floor.width + x)] = Tile::TowerVoid;
	}
	// (Down to the room of the boss, the block in front of it)
	const auto& room = layout.rooms[static_cast<std::size_t>(layout.boss)];
	floor.events.push_back(S(RoofX) + " " + S(RoofY) + " 2 Levels/socket.miniska, down, " + place.id + "_" + S(room.floor) + ", " + S(room.x * RoomWidth + 8) + ", " + S(room.y * RoomHeight + 8));
	for (const auto x : { 7, 8, 9 }) {
		floor.events.push_back(S(x) + " 6 2 Levels/roof.miniska, rise, " + place.id + ", " + S(place.level + 15));
	}
	return floor;
}

std::vector<dungeon::Line> dungeon::Traps(const Layout& layout, const Place& place, const int room) {
	const auto kind = layout.rooms[static_cast<std::size_t>(room)].kind;
	if ((kind != RoomKind::Fight && kind != RoomKind::Nest && kind != RoomKind::Treasure) || Locks(layout, room) || RoomPuzzle(layout, place, room) >= 0) {
		return {};
	}
	const auto shape = Shape(layout, place, room);
	const auto ways = Ways(layout, room);
	auto things = std::vector<std::pair<int, int>>{ Spot(layout, place, room) };
	if (kind == RoomKind::Fight) {
		things.push_back(Spot(layout, place, room, 1));
	}
	const auto floor = [&shape](const int x, const int y) {
		return x >= 0 && y >= 0 && x < RoomWidth && y < RoomHeight && shape[static_cast<std::size_t>(y * RoomWidth + x)] == Ground::Floor;
	};
	const auto near = [](const std::vector<std::pair<int, int>>& list, const int x, const int y) {
		return std::any_of(list.begin(), list.end(), [x, y](const auto& p) { return std::abs(p.first - x) <= 1 && std::abs(p.second - y) <= 1; });
	};
	// The blocks walked to from one, without a line
	const auto reach = [&floor](const std::pair<int, int> from, const std::set<std::pair<int, int>>& without) {
		auto seen = std::set<std::pair<int, int>>{ from };
		auto queue = std::deque<std::pair<int, int>>{ from };
		while (!queue.empty()) {
			const auto [x, y] = queue.front();
			queue.pop_front();
			for (const auto& [dx, dy] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } }) {
				if (floor(x + dx, y + dy) && without.count({ x + dx, y + dy }) == 0 && seen.insert({ x + dx, y + dy }).second) {
					queue.push_back({ x + dx, y + dy });
				}
			}
		}
		return seen;
	};
	if (ways.empty() || !floor(ways.front().first, ways.front().second)) {
		return {};
	}
	struct Candidate {
		Line line;
		bool column = false;
		int at = 0;
	};
	auto candidates = std::vector<Candidate>{};
	const auto consider = [&](const bool column, const int at) {
		auto line = Line{};
		for (auto k = 0; k < (column ? RoomHeight : RoomWidth); k++) {
			const auto x = column ? at : k;
			const auto y = column ? k : at;
			if (floor(x, y)) {
				if (near(ways, x, y) || near(things, x, y)) {
					return;
				}
				line.emplace_back(x, y);
			}
		}
		if (line.size() < 2) {
			return;
		}
		const auto side = reach(ways.front(), { line.begin(), line.end() });
		// (What stands there blocks : beside it)
		const auto cut = std::any_of(ways.begin(), ways.end(), [&side](const auto& w) { return side.count(w) == 0; })
			|| std::any_of(things.begin(), things.end(), [&](const auto& t) { return side.count({ t.first, t.second + 1 }) == 0; });
		// (Crossed straight : never walked along, as in a narrow passage it fills)
		auto along = std::set<std::pair<int, int>>{};
		for (const auto& [x, y] : line) {
			const auto dx = column ? 1 : 0, dy = column ? 0 : 1;
			if (!floor(x - dx, y - dy) || !floor(x + dx, y + dy)) {
				along.insert({ x, y });
			}
		}
		const auto crossed = reach(ways.front(), along);
		const auto straight = std::all_of(ways.begin(), ways.end(), [&crossed](const auto& w) { return crossed.count(w) != 0; })
			&& std::all_of(things.begin(), things.end(), [&](const auto& t) { return crossed.count({ t.first, t.second + 1 }) != 0; });
		if (cut && straight) {
			candidates.push_back({ line, column, at });
		}
	};
	for (auto x = 3; x <= RoomWidth - 4; x++) {
		consider(true, x);
	}
	for (auto y = 4; y <= RoomHeight - 4; y++) {
		consider(false, y);
	}
	auto value = Numbers(layout, room, 23);
	auto result = std::vector<Line>{};
	while (!candidates.empty() && result.size() < 2) {
		const auto chosen = candidates[static_cast<std::size_t>(Roll(value, static_cast<int>(candidates.size())))];
		result.push_back(chosen.line);
		// (Two lines : the same way, two blocks of safe ground between them)
		candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [&chosen](const Candidate& c) { return c.column != chosen.column || std::abs(c.at - chosen.at) < 3; }), candidates.end());
	}
	return result;
}

std::string dungeon::CheckFloors(const Layout& layout, const Place& place, const std::vector<Floor>& floors) {
	// What is walked to from the start, through the stairs, some doors closed ; the blocks of characters block
	const auto reach = [&](const std::set<int>& closed) {
		auto walls = std::set<std::pair<int, std::pair<int, int>>>{};
		for (const auto d : closed) {
			walls.insert({ layout.rooms[static_cast<std::size_t>(layout.doors[static_cast<std::size_t>(d)].from)].floor, Closing(layout, d) });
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
				// (In front of what stands there)
				const auto [sx, sy] = Spot(layout, place, i);
				if (room.floor == f && x == room.x * RoomWidth + sx && y == room.y * RoomHeight + sy + 1) {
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
	// A locked door closed : with the shortcuts closed too, nothing behind it is walked to
	auto bars = std::set<int>{};
	for (auto d = 0; d < static_cast<int>(layout.doors.size()); d++) {
		if (layout.doors[static_cast<std::size_t>(d)].lock == Lock::Bar) {
			bars.insert(d);
		}
	}
	for (auto d = 0; d < static_cast<int>(layout.doors.size()); d++) {
		auto closed = bars;
		closed.insert(d);
		const auto& door = layout.doors[static_cast<std::size_t>(d)];
		if (door.lock != Lock::None && door.lock != Lock::Bar && reach(closed).count(door.to) != 0) {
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

int dungeon::RoomLevel(const Layout& layout, const Place& place, const int room) {
	// (Five levels from the entrance to the boss, however many parts)
	return place.level + layout.rooms[static_cast<std::size_t>(room)].part * 5 / layout.parts;
}

int dungeon::ChampionLevel(const Layout& layout, const Place& place, const int room) {
	return std::max(1, RoomLevel(layout, place, room) - ChampionOf(place.theme, layout.seed).below);
}

int dungeon::BossLevel(const Layout& layout, const Place& place) {
	// (A small dungeon : its guardian SmallBelow below its last part, whatever its species : the small dungeons of a land alike)
	constexpr auto SmallBelow = 6;
	// (A masterpiece : its boss the strongest of its land, above its champion)
	constexpr auto MasterBoss = 3;
	const auto level = RoomLevel(layout, place, layout.boss);
	// (The valley's : the first guardian met, 2 below its last part, its grade a leader's : Levels/dungeon.miniska)
	constexpr auto ValleyBelow = 2;
	if (place.small == ValleySmall()) {
		return std::max(1, level - ValleyBelow);
	}
	if (place.small >= 0) {
		return std::max(1, level - SmallBelow);
	}
	auto boss = std::max(1, level - BossOf(place.theme, layout.seed).below + (place.theme.faction < borders::LandCount() ? MasterBoss : 0));
	// (Fought 3 levels above its champion at least : the grade of a boss adds 2 more than a champion's)
	if (place.theme.faction < borders::LandCount()) {
		for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
			if (layout.rooms[static_cast<std::size_t>(i)].kind == RoomKind::Champion) {
				boss = std::max(boss, ChampionLevel(layout, place, i) + 1);
			}
		}
	}
	return boss;
}
