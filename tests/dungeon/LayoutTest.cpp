// The plans of the dungeons : ctest -R sad_dungeon ; `sad_dungeon_test draw <seed>` draws one (tools/dungeon)
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include "Dungeon/Layout.h"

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
	return failures == 0 ? 0 : 1;
}
