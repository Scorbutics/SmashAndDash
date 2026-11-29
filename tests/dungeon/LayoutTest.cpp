// The plans of the dungeons : ctest -R sad_dungeon ; `sad_dungeon_test draw <seed>` draws one (tools/dungeon)
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include "Dungeon/Floors.h"

static int failures = 0;
static void Expect(bool ok, const std::string& what) {
	if (!ok && ++failures <= 10) {
		std::printf("FAILED : %s\n", what.c_str());
	}
}

int main(int argc, char** argv) {
	const auto theme = dungeon::GiantTree();
	if (argc == 3 && std::string{ argv[1] } == "draw") {
		const auto layout = dungeon::Generate(theme, std::strtoull(argv[2], nullptr, 10));
		const auto wrong = dungeon::Check(theme, layout);
		std::printf("%s, seed %s : %zu rooms%s\n%s", theme.name.c_str(), argv[2], layout.rooms.size(), wrong.empty() ? "" : (" : " + wrong).c_str(), dungeon::Draw(layout).c_str());
		return wrong.empty() ? 0 : 1;
	}
	auto drawings = std::set<std::string>{};
	auto least = std::size_t{ 99 }, most = std::size_t{ 0 };
	for (auto seed = 0ULL; seed < 20000; seed++) {
		const auto layout = dungeon::Generate(theme, seed);
		const auto wrong = dungeon::Check(theme, layout);
		Expect(wrong.empty(), "seed " + std::to_string(seed) + " : " + wrong);
		if (seed % 40 == 0) {
			const auto floors = dungeon::Build(layout, { "w_arbre_0_0", 5, "w_0_0", 1, 2 });
			const auto wall = dungeon::CheckFloors(layout, floors);
			for (const auto& floor : floors) {
				for (const auto tile : floor.base) {
					Expect(!dungeon::Solid(tile), "a wall in the ground layer (it would not block)");
				}
			}
			Expect(wall.empty(), "seed " + std::to_string(seed) + " : " + wall);
		}
		drawings.insert(dungeon::Draw(layout));
		least = std::min(least, layout.rooms.size());
		most = std::max(most, layout.rooms.size());
		if (seed % 1000 == 0) {
			Expect(dungeon::Draw(dungeon::Generate(theme, seed)) == dungeon::Draw(layout), "the same plan for the same seed");
		}
	}
	Expect(drawings.size() > 19000, "varied plans");
	std::printf("20000 plans, %zu different, %zu to %zu rooms\n", drawings.size(), least, most);

	// The checker finds what is wrong : what opens a lock, gone
	for (const auto kind : { dungeon::RoomKind::Key, dungeon::RoomKind::Nest, dungeon::RoomKind::Champion, dungeon::RoomKind::BossKey }) {
		for (auto seed = 0ULL; seed < 200; seed++) {
			auto layout = dungeon::Generate(theme, seed);
			for (auto& room : layout.rooms) {
				if (room.kind == kind) {
					room.kind = dungeon::RoomKind::Fight;
					break;
				}
			}
			Expect(!dungeon::Check(theme, layout).empty(), "broken (kind " + std::to_string(static_cast<int>(kind)) + "), seed " + std::to_string(seed) + " : not seen");
		}
	}
	// A key wasted : a second locked door, a closet, with one key only
	for (auto seed = 0ULL; seed < 200; seed++) {
		auto layout = dungeon::Generate(theme, seed);
		for (auto& door : layout.doors) {
			if (door.lock == dungeon::Lock::None && layout.rooms[static_cast<std::size_t>(door.to)].part == 0) {
				door.lock = dungeon::Lock::Key;
				break;
			}
		}
		Expect(!dungeon::Check(theme, layout).empty(), "a key short, seed " + std::to_string(seed) + " : not seen");
	}
	// The puzzles : the lanterns can all be lit, never at the start nor in one touch ; the songs are SongLength notes, 1 to 3
	auto songs = std::set<int>{};
	for (auto seed = 0ULL; seed < 3000; seed++) {
		const auto start = dungeon::LanternStart(seed, static_cast<int>(seed % 7));
		auto least = 99;
		for (auto touches = 0; touches < 32; touches++) {
			auto lit = start;
			auto count = 0;
			for (auto i = 0; i < dungeon::Lanterns; i++) {
				if ((touches >> i) & 1) {
					lit ^= dungeon::Touch(i);
					count++;
				}
			}
			least = lit == 31 ? std::min(least, count) : least;
		}
		Expect(least >= 2 && least <= 5, "the lanterns of the seed " + std::to_string(seed) + " : " + std::to_string(least) + " touches");
		const auto song = dungeon::Song(seed, 3);
		songs.insert(song);
		auto notes = std::to_string(song);
		Expect(static_cast<int>(notes.size()) == dungeon::SongLength && notes.find_first_not_of("123") == std::string::npos && notes.find_first_not_of(notes[0]) != std::string::npos, "the song " + notes);
	}
	Expect(songs.size() > 30, "varied songs");
	// The floors : a door walled up, a wall gone, are seen
	{
		const auto layout = dungeon::Generate(theme, 7);
		auto floors = dungeon::Build(layout, { "w_arbre_0_0", 5, "w_0_0", 1, 2 });
		for (auto& tile : floors[1].base) {
			tile = tile == dungeon::Tile::Down ? dungeon::Tile::Floor : tile;
		}
		for (auto& tile : floors[0].base) {
			tile = tile == dungeon::Tile::Up ? dungeon::Tile::Floor : tile;
		}
		Expect(!dungeon::CheckFloors(layout, floors).empty(), "no stairs : not seen");
		floors = dungeon::Build(layout, { "w_arbre_0_0", 5, "w_0_0", 1, 2 });
		for (auto& tile : floors[0].middle) {
			tile = dungeon::Tile::None;
		}
		Expect(!dungeon::CheckFloors(layout, floors).empty(), "no walls : not seen");
	}
	// The themes : each one finished with any team, its own place
	auto kinds = std::set<std::string>{};
	for (auto faction = 0; faction < 4; faction++) {
		const auto other = dungeon::ThemeOf(faction);
		Expect(other.faction == faction && other.wild.size() >= 4 && other.champion.species > 0 && other.boss.species > 0, "the theme " + other.name);
		kinds.insert(other.kind);
		for (auto seed = 0ULL; seed < 3000; seed++) {
			const auto layout = dungeon::Generate(other, seed);
			Expect(dungeon::Check(other, layout).empty(), other.name + ", seed " + std::to_string(seed));
			if (seed % 60 == 0) {
				auto place = dungeon::Place{ "w_x_0_0", 5, "w_0_0", 1, 2, other };
				Expect(dungeon::CheckFloors(layout, dungeon::Build(layout, place)).empty(), other.name + ", floors, seed " + std::to_string(seed));
			}
		}
	}
	Expect(kinds.size() == 4, "four kinds");
	return failures == 0 ? 0 : 1;
}
