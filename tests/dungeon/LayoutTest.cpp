// The plans of the dungeons : ctest -R sad_dungeon ; `sad_dungeon_test draw <seed>` draws one (tools/dungeon)
#include <sstream>
#include <cctype>
#include <cstdlib>
#include <algorithm>
#include <filesystem>
#include <array>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <functional>
#include <map>
#include <vector>
#include <cstdlib>
#include <set>
#include <string>
#include "Dungeon/Catalog.h"
#include "Dungeon/Floors.h"

static int failures = 0;
static void Expect(bool ok, const std::string& what) {
	if (!ok && ++failures <= 10) {
		std::printf("FAILED : %s\n", what.c_str());
	}
}

// The data of the game (SAD_DUNGEONS : Data/Dungeons)
static const dungeon::Catalog& Dungeons() {
	static const auto catalog = dungeon::LoadCatalog(SAD_DUNGEONS);
	return catalog;
}

// The theme of a faction (0 .. 4), or a kind of a pack by its name : from SAD_DUNGEON_FOLDER, the base's and the packs' Data/Dungeons laid
// (tools/dungeon-lab --theme <name>)
static dungeon::Theme ThemeNamed(const std::string& name) {
	if (!name.empty() && std::isdigit(static_cast<unsigned char>(name[0]))) {
		return Dungeons().of(std::atoi(name.c_str()));
	}
	const auto* folder = std::getenv("SAD_DUNGEON_FOLDER");
	const auto catalog = dungeon::LoadCatalog(folder != nullptr ? folder : SAD_DUNGEONS);
	for (const auto& theme : catalog.variants) {
		if (theme.variant == name) {
			return theme;
		}
	}
	std::fprintf(stderr, "no kind %s (SAD_DUNGEON_FOLDER)\n", name.c_str());
	std::exit(2);
}

// A place of the hollow tree
static dungeon::Place Tree() {
	return { "w_arbre_0_0", 5, "w_0_0", 1, 2, Dungeons().of(1) };
}

// Each species of the data is one of Data/Monsters, the one of a nest of its type
static void CheckSpecies() {
	const auto read = [](const int species) {
		auto in = std::ifstream{ std::string{ SAD_DUNGEONS } + "/../Monsters/" + std::to_string(species) + ".ini" };
		auto types = std::set<std::string>{};
		for (auto line = std::string{}; std::getline(in, line);) {
			if (line.rfind("type1=", 0) == 0 || line.rfind("type2=", 0) == 0) {
				types.insert(line.substr(6, line.find_last_not_of(" \r") - 5));
			}
		}
		return types;
	};
	for (const auto& theme : Dungeons().themes) {
		auto species = theme.wild;
		for (const auto& guardians : { theme.champions, theme.bosses }) {
			for (const auto& guardian : guardians) {
				species.push_back(guardian.species);
			}
		}
		for (const auto id : species) {
			Expect(!read(id).empty(), theme.kind + ".ini : no species " + std::to_string(id) + " in Data/Monsters");
		}
	}
	for (const auto& [type, id] : Dungeons().of(0).nests) {
		Expect(read(id).count(type) != 0, "nests.ini : the species " + std::to_string(id) + " is not of the type " + type);
	}
}

// A mistake in the data : its file, its line
static void CheckErrors() {
	const auto folder = std::filesystem::temp_directory_path() / "sad_dungeon_data";
	const auto fails = [&folder](const std::string& file, const std::string& more, const std::string& expected) {
		std::filesystem::remove_all(folder);
		std::filesystem::copy(SAD_DUNGEONS, folder, std::filesystem::copy_options::recursive);
		std::ofstream{ folder / file, std::ios::app } << more;
		auto error = std::string{};
		try {
			dungeon::LoadCatalog(folder.string());
		} catch (const std::runtime_error& e) {
			error = e.what();
		}
		Expect(error.find(file) != std::string::npos && error.find(expected) != std::string::npos, "the error of " + more + " : " + error);
	};
	fails("forge.ini", "wlid=3\n", "unknown key");
	fails("forge.ini", "wild=3\n", "a second time");
	fails("nests.ini", "Glace=abc\n", "is not a number");
	fails("puzzles/tides.ini", "sopt=3, 4\n", "unknown key");
	// A puzzle mistyped
	std::filesystem::remove_all(folder);
	std::filesystem::copy(SAD_DUNGEONS, folder, std::filesystem::copy_options::recursive);
	auto forge = std::stringstream{};
	forge << std::ifstream{ folder / "forge.ini" }.rdbuf();
	auto text = forge.str();
	text.replace(text.find("puzzles=crucible"), 16, "puzzles=crucibel");
	std::ofstream{ folder / "forge.ini" } << text;
	auto error = std::string{};
	try {
		dungeon::LoadCatalog(folder.string());
	} catch (const std::runtime_error& e) {
		error = e.what();
	}
	Expect(error.find("forge.ini:") != std::string::npos && error.find("is not a puzzle") != std::string::npos, "the error of a puzzle mistyped : " + error);
	std::filesystem::remove_all(folder);
}

// The kinds and the abilities of the packs (SCRIPTING.md "The kinds of the packs") : the sample pack's barrow (like=grotte) and its moss, its data
// laid over the base's as the game lays them ; their mistakes said
static void CheckPackKinds() {
	const auto folder = std::filesystem::temp_directory_path() / "sad_dungeon_pack";
	const auto sample = std::filesystem::path{ SAD_DUNGEONS } / ".." / ".." / "tests" / "packs" / "sample" / "Data" / "Dungeons";
	const auto laid = [&folder, &sample](const std::string& file, const std::string& more) {
		std::filesystem::remove_all(folder);
		std::filesystem::copy(SAD_DUNGEONS, folder, std::filesystem::copy_options::recursive);
		std::filesystem::copy(sample, folder, std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing);
		if (!file.empty()) {
			std::ofstream{ folder / file, std::ios::app } << more;
		}
		auto error = std::string{};
		try {
			dungeon::LoadCatalog(folder.string());
		} catch (const std::runtime_error& e) {
			error = e.what();
		}
		return error;
	};
	Expect(laid("", "").empty(), "the sample pack's dungeons : " + laid("", ""));
	const auto catalog = dungeon::LoadCatalog(folder.string());
	Expect(catalog.variants.size() == 2, "two kinds of the sample pack");
	const auto named = [&catalog](const std::string& name) {
		const auto found = std::find_if(catalog.variants.begin(), catalog.variants.end(), [&name](const dungeon::Theme& t) { return t.variant == name; });
		Expect(found != catalog.variants.end(), "the sample pack's kind " + name);
		return &*found;
	};
	const auto& barrow = *named("tumulus");
	Expect(barrow.variant == "tumulus" && barrow.kind == "grotte" && barrow.faction == 3 && barrow.chipset == "tumulus" && barrow.share == 50
		&& barrow.small == 50 && barrow.name == "Le Tumulus" && barrow.masterpiece, "the barrow : like the grotte, its own chipset, half the grottes of the Beyond and of the small dungeons, a masterpiece");
	const auto& watch = *named("vigie");
	Expect(watch.kind == "fleche" && watch.faction == 4 && watch.chipset == "vigie" && watch.share == 50 && watch.small == 0 && !watch.masterpiece,
		"the watchtower : like the tower, its own chipset, half the towers");
	Expect(catalog.masterpieceOf(3) == &barrow && catalog.masterpieceOf(1) == nullptr && catalog.masterpieceOf(0) == nullptr && catalog.masterpieceOf(4) == nullptr,
		"the barrow : the masterpiece of the Marees, the others the game's");
	Expect(dungeon::IsAbility("moss") && dungeon::HelperOf("moss") == "grass" && dungeon::PackAbilityOf("moss")->sprite == 1300
		&& dungeon::PackAbilityOf("moss")->tool == 300, "the moss : an ability, its nest the grass's, its sprite, its tool");
	// Half the grottes of the Beyond, half the towers, none of the others
	auto taken = 0, towers = 0, others = 0;
	for (auto ry = 0; ry < 20; ry++) {
		for (auto rx = 0; rx < 20; rx++) {
			taken += catalog.variantOf(3, rx, ry, 7) == &barrow ? 1 : 0;
			towers += catalog.variantOf(4, rx, ry, 7) == &watch ? 1 : 0;
			others += catalog.variantOf(1, rx, ry, 7) != nullptr || catalog.variantOf(0, rx, ry, 7) != nullptr ? 1 : 0;
		}
	}
	std::printf("the sample pack's barrow : %d grottes of 400 regions, its watchtower %d towers\n", taken, towers);
	Expect(taken > 140 && taken < 260 && towers > 140 && towers < 260 && others == 0, "the barrow takes about half the grottes (" + std::to_string(taken)
		+ "), the watchtower half the towers (" + std::to_string(towers) + "), nothing else");
	// Half the small dungeons of the grotte's theme (any land, either of the two), none of the others
	auto smalls = 0, otherSmalls = 0;
	for (auto seed = 1; seed <= 50; seed++) {
		for (auto land = 0; land < 4; land++) {
			for (auto which = 0; which < 2; which++) {
				smalls += catalog.smallOf(3, land, which, seed) == &barrow ? 1 : 0;
				for (const auto faction : { 0, 1, 2 }) {
					otherSmalls += catalog.smallOf(faction, land, which, seed) != nullptr ? 1 : 0;
				}
			}
		}
	}
	std::printf("the sample pack's barrow : %d small dungeons of the grotte's theme of 400\n", smalls);
	Expect(smalls > 140 && smalls < 260 && otherSmalls == 0, "the barrow takes about half the small dungeons of the grotte's theme (" + std::to_string(smalls) + "), nothing else");
	// The watchtower's floors : a banner on each stairs (its floors named : Levels/titles.miniska)
	auto banners = 0;
	for (auto seed = 1u; seed <= 30u; seed++) {
		const auto place = dungeon::Place{ "w_fleche_9_9", 35, "w_0_0", 1, 2, watch };
		const auto layout = dungeon::Generate(watch, seed);
		const auto floors = dungeon::Build(layout, place);
		// (Its plan as the generator checks it ; its floors climbed by its lift, as the tower's : tools/dungeon-lab --theme vigie, SAD_PACKS)
		const auto wrong = dungeon::Check(watch, layout);
		Expect(wrong.empty(), "the watchtower " + std::to_string(seed) + " : " + wrong);
		for (const auto& floor : floors) {
			for (const auto& line : floor.events) {
				banners += line.find("Levels/teleport.miniska, w_fleche_9_9_") != std::string::npos && line.find(", 4, ") != std::string::npos ? 1 : 0;
			}
		}
	}
	Expect(banners > 0, "the banners of the watchtower's floors (" + std::to_string(banners) + ")");
	// Its floors : the curtains of moss on their doors, its sprite in their events ; checked as the game's
	auto curtains = 0;
	for (auto seed = 1u; seed <= 60u; seed++) {
		const auto place = dungeon::Place{ "w_grotte_9_9", 20, "w_0_0", 1, 2, barrow };
		const auto layout = dungeon::Generate(barrow, seed);
		const auto floors = dungeon::Build(layout, place);
		const auto wall = dungeon::CheckFloors(layout, place, floors);
		Expect(wall.empty(), "the barrow " + std::to_string(seed) + " : " + wall);
		for (const auto& floor : floors) {
			for (const auto& line : floor.events) {
				curtains += line.find("place, obstacle") != std::string::npos && line.find(", moss, 1300") != std::string::npos ? 1 : 0;
			}
		}
	}
	Expect(curtains > 0, "curtains of moss in the barrows (" + std::to_string(curtains) + ")");
	// Its mistakes
	Expect(laid("tumulus.ini", "").empty() && laid("abilities/moss.ini", "sprte=3\n").find("unknown key") != std::string::npos, "an ability mistyped");
	auto text = std::string{};
	const auto replaced = [&folder, &laid](const std::string& file, const std::string& from, const std::string& to) {
		laid("", "");
		auto in = std::stringstream{};
		in << std::ifstream{ folder / file }.rdbuf();
		auto all = in.str();
		all.replace(all.find(from), from.size(), to);
		std::ofstream{ folder / file } << all;
		try {
			dungeon::LoadCatalog(folder.string());
		} catch (const std::runtime_error& e) {
			return std::string{ e.what() };
		}
		return std::string{};
	};
	Expect(replaced("tumulus.ini", "like=grotte", "like=fleche").find("a tower is no masterpiece") != std::string::npos, "a tower that is a masterpiece");
	Expect(replaced("vigie.ini", "share=50", "share=50\nsmall=20").find("a tower is no masterpiece and no small dungeon") != std::string::npos, "a tower in the small dungeons");
	Expect(replaced("tumulus.ini", "like=grotte", "like=tour").find("like=<kind>") != std::string::npos, "a kind like nothing");
	Expect(replaced("tumulus.ini", "share=50", "share=0").empty(), "a share of 0 : its masterpiece and its small dungeons");
	Expect(replaced("tumulus.ini", "small=50", "small=101").find("small=") != std::string::npos, "small=101");
	Expect(replaced("vigie.ini", "share=50", "share=0").find("share=") != std::string::npos, "a tower with a share of 0");
	Expect(replaced("tumulus.ini", "share=50\nmasterpiece=true", "share=0\nmasterpiece=false").empty(), "a share of 0, no masterpiece : its small dungeons");
	Expect(replaced("tumulus.ini", "masterpiece=true", "masterpiece=yes").find("masterpiece=true or false") != std::string::npos, "masterpiece=yes");
	laid("", "");
	std::filesystem::copy_file(folder / "tumulus.ini", folder / "cairn.ini");
	text = {};
	try {
		dungeon::LoadCatalog(folder.string());
	} catch (const std::runtime_error& e) {
		text = e.what();
	}
	Expect(text.find("already the masterpiece") != std::string::npos, "two masterpieces of the grotte : " + text);
	Expect(replaced("tumulus.ini", "abilities=moss", "abilities=mos").find("mos is not one") != std::string::npos, "an ability unknown");
	Expect(replaced("abilities/moss.ini", "type=grass", "type=wood").find("no nest") != std::string::npos, "an ability whose type has no nest");
	// (The base again : no ability of a pack)
	std::filesystem::remove_all(folder);
	dungeon::LoadCatalog(SAD_DUNGEONS);
	Expect(!dungeon::IsAbility("moss") && Dungeons().variants.empty(), "the base : no kind nor ability of a pack");
}

// The file of a dungeon outdoors (<id>.landmark : "<x> <y> [<theme>] [land=<land>]") and the land it belongs to
static void CheckLandmarks() {
	const auto read = [](const std::string& text) {
		auto in = std::istringstream{ text };
		return dungeon::ReadLandmark(in);
	};
	const auto base = read("10 20\n");
	Expect(base && base->x == 10 && base->y == 20 && base->theme.empty() && base->land == -1, "a landmark of the base");
	Expect(base && dungeon::LandOfKind("forge", *base) == 2 && dungeon::LandOfKind("fleche", *base) == -1, "the land of a kind of the base");
	const auto variant = read("1 2 tumulus\n");
	Expect(variant && variant->theme == "tumulus" && dungeon::LandOfKind("grotte", *variant) == 3, "a kind of a pack : its theme, the land of its like");
	const auto borrowed = read("1 2 land=4\n");
	Expect(borrowed && borrowed->theme.empty() && dungeon::LandOfKind("arbre", *borrowed) == 4, "a land borrowing a kind : its own number, no theme");
	const auto both = read("1 2 tumulus land=5\n");
	Expect(both && both->theme == "tumulus" && dungeon::LandOfKind("grotte", *both) == 5, "a kind of a pack in a land borrowing it");
	Expect(!read("nothing"), "not a landmark");
}

int main(int argc, char** argv) {
	CheckSpecies();
	CheckErrors();
	CheckPackKinds();
	CheckLandmarks();
	const auto theme = Dungeons().of(1);
	// rooms <faction> <seed> : its floors, a letter a block
	if (argc == 4 && std::string{ argv[1] } == "rooms") {
		auto place = dungeon::Place{ "w_x_0_0", 5, "w_0_0", 1, 2, Dungeons().of(std::atoi(argv[2])) };
		for (const auto& floor : dungeon::Build(dungeon::Generate(place.theme, std::strtoull(argv[3], nullptr, 10)), place)) {
			std::printf("%s\n", floor.name.c_str());
			for (auto y = 0; y < floor.height; y++) {
				auto line = std::string{};
				for (auto x = 0; x < floor.width; x++) {
					const auto i = static_cast<std::size_t>(y * floor.width + x);
					const auto b = floor.base[i], m = floor.middle[i];
					line += b == dungeon::Tile::None ? ' ' : dungeon::IsWater(m) ? '~' : m == dungeon::Tile::Log ? 'o' : m == dungeon::Tile::Mushroom ? '*' : m == dungeon::Tile::Spring ? 'S' : m == dungeon::Tile::WallFace ? '=' : m != dungeon::Tile::None ? '#' : b == dungeon::Tile::Up ? '^' : b == dungeon::Tile::Down ? 'v' : '.';
				}
				for (const auto& event : floor.events) {
					auto x = 0, yy = 0;
					if (std::sscanf(event.c_str(), "%d %d", &x, &yy) == 2 && yy == y && event.find("place, ") != std::string::npos) {
						line[static_cast<std::size_t>(x)] = static_cast<char>(std::toupper(event[event.find("place, ") + 7]));
					}
				}
				std::printf("  %s\n", line.c_str());
			}
		}
		return 0;
	}
	// dump <faction | a kind of a pack> <first seed> <count> [first] : floors as data (tools/dungeon-lab) : "dungeon", its floors, a letter a block (# it blocks, ^ v
	// stairs, . free), its events
	if (argc >= 5 && std::string{ argv[1] } == "dump") {
		const auto from = std::strtoull(argv[3], nullptr, 10), many = std::strtoull(argv[4], nullptr, 10);
		for (auto seed = from; seed < from + many; seed++) {
			auto place = dungeon::Place{ "w_x_0_0", 5, "w_0_0", 1, 2, ThemeNamed(argv[2]) };
			place.first = argc > 5;
			const auto layout = dungeon::Generate(place.theme, seed, place.first);
			std::printf("dungeon %llu\n", static_cast<unsigned long long>(seed));
			for (const auto& floor : dungeon::Build(layout, place)) {
				std::printf("floor %s %d %d\n", floor.name.c_str(), floor.width, floor.height);
				for (auto y = 0; y < floor.height; y++) {
					auto line = std::string{};
					for (auto x = 0; x < floor.width; x++) {
						line += floor.walk(x, y) ? '.' : '#';
					}
					std::printf("%s\n", line.c_str());
				}
				for (const auto& event : floor.events) {
					std::printf("event %s\n", event.c_str());
				}
			}
		}
		return 0;
	}
	if (argc == 3 && std::string{ argv[1] } == "draw") {
		const auto layout = dungeon::Generate(theme, std::strtoull(argv[2], nullptr, 10));
		const auto wrong = dungeon::Check(theme, layout);
		std::printf("%s, seed %s : %zu rooms%s\n%s", theme.name.c_str(), argv[2], layout.rooms.size(), wrong.empty() ? "" : (" : " + wrong).c_str(), dungeon::Draw(layout).c_str());
		return wrong.empty() ? 0 : 1;
	}
	auto drawings = std::set<std::string>{};
	auto least = std::size_t{ 99 }, most = std::size_t{ 0 };
	for (auto seed = 0ULL; seed < 20000; seed++) {
		const auto layout = dungeon::Generate(theme, seed, true);
		const auto wrong = dungeon::Check(theme, layout);
		Expect(wrong.empty(), "seed " + std::to_string(seed) + " : " + wrong);
		if (seed % 40 == 0) {
			const auto floors = dungeon::Build(layout, Tree());
			const auto wall = dungeon::CheckFloors(layout, Tree(), floors);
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
			Expect(dungeon::Draw(dungeon::Generate(theme, seed, true)) == dungeon::Draw(layout), "the same plan for the same seed");
		}
	}
	Expect(drawings.size() > 19000, "varied plans");
	std::printf("20000 plans, %zu different, %zu to %zu rooms\n", drawings.size(), least, most);

	// The small dungeons of the lands (GenerateSmall), in each theme : 2 floors, a key, an obstacle, their guardian behind an open door ; no
	// champion nor big key ; finished with any team ; their floors walked
	{
		auto smallDrawings = std::set<std::string>{};
		auto smallLeast = std::size_t{ 99 }, smallMost = std::size_t{ 0 };
		for (auto faction = 0; faction < 4; faction++) {
			const auto& other = Dungeons().of(faction);
			auto place = dungeon::Place{ "w_" + other.kind + "_petit_10", 5, "w_0_0", 1, 2, other };
			for (auto seed = 0ULL; seed < 2000; seed++) {
				const auto layout = dungeon::GenerateSmall(other, seed);
				const auto wrong = dungeon::Check(other, layout);
				Expect(wrong.empty(), "small " + other.kind + " seed " + std::to_string(seed) + " : " + wrong);
				Expect(layout.small && layout.floors == 2, "small " + other.kind + " seed " + std::to_string(seed) + " : 2 floors");
				const auto count = [&](const dungeon::RoomKind kind) { return std::count_if(layout.rooms.begin(), layout.rooms.end(), [kind](const dungeon::Room& r) { return r.kind == kind; }); };
				Expect(count(dungeon::RoomKind::Champion) == 0 && count(dungeon::RoomKind::BossKey) == 0 && count(dungeon::RoomKind::Boss) == 1 && count(dungeon::RoomKind::Key) == 1
					&& count(dungeon::RoomKind::Nest) == 1 && count(dungeon::RoomKind::Rest) == 1, "small " + other.kind + " seed " + std::to_string(seed) + " : its rooms\n" + dungeon::Draw(layout));
				Expect(std::none_of(layout.doors.begin(), layout.doors.end(), [](const dungeon::Door& d) { return d.lock == dungeon::Lock::Boss || d.lock == dungeon::Lock::Champion; }),
					"small " + other.kind + " seed " + std::to_string(seed) + " : its guardian behind an open door");
				if (seed % 50 == 0) {
					const auto wall = dungeon::CheckFloors(layout, place, dungeon::Build(layout, place));
					Expect(wall.empty(), "small " + other.kind + " seed " + std::to_string(seed) + " : " + wall);
					Expect(dungeon::Draw(dungeon::GenerateSmall(other, seed)) == dungeon::Draw(layout), "the same small plan for the same seed");
				}
				smallDrawings.insert(dungeon::Draw(layout));
				smallLeast = std::min(smallLeast, layout.rooms.size());
				smallMost = std::max(smallMost, layout.rooms.size());
			}
		}
		Expect(smallDrawings.size() > 4000, "varied small plans");
		std::printf("8000 small plans, %zu different, %zu to %zu rooms\n", smallDrawings.size(), smallLeast, smallMost);
	}

	// The checker finds what is wrong : what opens a lock, gone
	for (const auto kind : { dungeon::RoomKind::Key, dungeon::RoomKind::Nest, dungeon::RoomKind::Champion, dungeon::RoomKind::BossKey }) {
		for (auto seed = 0ULL; seed < 200; seed++) {
			auto layout = dungeon::Generate(theme, seed);
			// (A nest : every nest of its type, an obstacle and an ability may share one)
			auto type = std::string{ "?" };
			for (auto& room : layout.rooms) {
				if (room.kind == kind && (type == "?" || room.type == type)) {
					type = room.type;
					room.kind = dungeon::RoomKind::Fight;
					if (kind != dungeon::RoomKind::Nest) {
						break;
					}
				}
			}
			Expect(!dungeon::Check(theme, layout).empty(), "broken (kind " + std::to_string(static_cast<int>(kind)) + "), seed " + std::to_string(seed) + " : not seen");
		}
	}
	// A key wasted : a second locked door, a closet, with one key only
	for (auto seed = 0ULL; seed < 200; seed++) {
		auto layout = dungeon::Generate(theme, seed, true);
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
		const auto layout = dungeon::Generate(theme, 7, true);
		auto floors = dungeon::Build(layout, Tree());
		for (auto& tile : floors[1].base) {
			tile = tile == dungeon::Tile::Down ? dungeon::Tile::Floor : tile;
		}
		for (auto& tile : floors[0].base) {
			tile = tile == dungeon::Tile::Up ? dungeon::Tile::Floor : tile;
		}
		Expect(!dungeon::CheckFloors(layout, Tree(), floors).empty(), "no stairs : not seen");
		floors = dungeon::Build(layout, Tree());
		for (auto& tile : floors[0].middle) {
			tile = dungeon::Tile::None;
		}
		Expect(!dungeon::CheckFloors(layout, Tree(), floors).empty(), "no walls : not seen");
	}
	// The themes : each one finished with any team, its own place
	auto kinds = std::set<std::string>{};
	auto stories = std::set<std::string>{};
	auto floorsSeen = std::map<int, int>{}, locksSeen = std::map<int, int>{};
	auto wings = 0, bars = 0, loops = 0, plans = 0;
	// The floors of the tower : two rooms side by side (neither a puzzle nor a guardian's) have not the same design
	for (auto seed = std::uint64_t{ 1 }; seed <= 1000; seed++) {
		const auto place = dungeon::Place{ "w_fleche_0_0", 35, "w_0_0", 1, 2, Dungeons().of(4) };
		const auto layout = dungeon::Generate(place.theme, seed);
		const auto designs = dungeon::TowerDesigns(layout, place);
		Expect(designs.size() == layout.rooms.size(), "a design a room");
		for (auto i = std::size_t{ 0 }; i < designs.size(); i++) {
			const auto& a = layout.rooms[i];
			Expect(designs[i] >= 0 && designs[i] < 12 && (a.kind == dungeon::RoomKind::Boss) == (designs[i] == 0), "the eye is the master's, seed " + std::to_string(seed));
			for (auto j = std::size_t{ 0 }; j < i; j++) {
				const auto& b = layout.rooms[j];
				const auto beside = a.floor == b.floor && std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1;
				const auto plain = [&](const std::size_t k) { return designs[k] == 1 || designs[k] == 2 || designs[k] == 4 || designs[k] == 5 || designs[k] == 7; };
				Expect(!beside || designs[i] != designs[j] || !plain(i), "two floors alike side by side, seed " + std::to_string(seed));
			}
		}
	}
	for (auto faction = 0; faction < 4; faction++) {
		const auto other = Dungeons().of(faction);
		Expect(other.faction == faction && other.wild.size() >= 4 && !other.champions.empty() && !other.bosses.empty(), "the theme " + other.name);
		kinds.insert(other.kind);
		for (auto seed = 0ULL; seed < 3000; seed++) {
			const auto layout = dungeon::Generate(other, seed);
			Expect(dungeon::Check(other, layout).empty(), other.name + ", seed " + std::to_string(seed));
			auto story = std::string{};
			auto locks = 0;
			for (const auto& door : layout.doors) {
				const auto wing = layout.rooms[static_cast<std::size_t>(door.to)].wing;
				wings += wing && door.lock != dungeon::Lock::None ? 1 : 0;
				bars += door.lock == dungeon::Lock::Bar ? 1 : 0;
				if (!wing && door.lock != dungeon::Lock::None && door.lock != dungeon::Lock::Bar) {
					story += static_cast<char>('0' + static_cast<int>(door.lock));
					story += door.stairs ? "^" : "";
					locks++;
				}
			}
			loops += layout.doors.size() >= layout.rooms.size() ? 1 : 0;
			// (A masterpiece : the two abilities of its land on the way to its boss)
			for (const auto& ability : other.abilities) {
				Expect(std::any_of(layout.doors.begin(), layout.doors.end(), [&](const dungeon::Door& d) { return d.lock == dungeon::Lock::Type && d.type == ability && !layout.rooms[static_cast<std::size_t>(d.to)].wing; }),
					other.name + ", seed " + std::to_string(seed) + " : " + ability + " on its way");
			}
			Expect(other.abilities.size() == 2, other.name + " : two abilities");
			stories.insert(story);
			floorsSeen[layout.floors]++;
			locksSeen[locks]++;
			plans++;
			least = std::min(least, layout.rooms.size());
			most = std::max(most, layout.rooms.size());
			Expect(other.faction != 2 || (other.bosses.size() == 1 && dungeon::BossOf(other, seed).species == other.bosses.front().species), "the master of the Forges : its one boss");
			if (seed % 60 == 0) {
				auto place = dungeon::Place{ "w_x_0_0", 5, "w_0_0", 1, 2, other };
				Expect(dungeon::CheckFloors(layout, place, dungeon::Build(layout, place)).empty(), other.name + ", floors, seed " + std::to_string(seed));
			}
		}
	}
	Expect(kinds.size() == 4, "four kinds");
	for (auto faction = 0; faction < 4; faction++) {
		const auto other = Dungeons().of(faction);
		auto champions = std::set<int>{}, bosses = std::set<int>{};
		for (auto seed = 0ULL; seed < 400; seed++) {
			champions.insert(dungeon::ChampionOf(other, seed).species);
			bosses.insert(dungeon::BossOf(other, seed).species);
		}
		Expect(champions.size() == other.champions.size() && bosses.size() == other.bosses.size(), "every guardian is met");
	}
	// (A masterpiece : 4 or 5 floors)
	Expect(stories.size() > 60 && floorsSeen.size() == 2 && floorsSeen.count(4) != 0 && floorsSeen.count(5) != 0 && locksSeen.size() == 3, "varied stories");
	std::printf("%d stories drawn, %zu different, %zu to %zu rooms ; floors", plans, stories.size(), least, most);
	for (const auto& [n, count] : floorsSeen) { std::printf(" %d:%d", n, count); }
	std::printf(" ; locks");
	for (const auto& [n, count] : locksSeen) { std::printf(" %d:%d", n, count); }
	std::printf(" ; wings %d, shortcuts %d, with a loop or a shortcut %d\n", wings, bars, loops);
	// The crates : from anywhere they can be, pushed back onto the plates (a search from the plates, pulling ; the player walks
	// around them by the walls). The canvases : one stroke from the first one ; the basins : poured to the goal
	{
		using namespace dungeon;
		const auto w = PushRight - PushLeft + 1, h = PushBottom - PushTop + 1;
		const auto inside = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && !(x + PushLeft == 8 && y + PushTop == 4); };
		const auto n = w * h;
		for (auto seed = 0ULL; seed < 6; seed++) {
			const auto plan = CratePlan(seed * 977 + 5, 4);
			const auto cell = [&](int at) { return (at / 100 - PushTop) * w + at % 100 - PushLeft; };
			auto all = std::set<int>{ plan.begin(), plan.end() };
			Expect(all.size() == 6, "six blocks");
			for (const auto at : plan) {
				Expect(inside(at % 100 - PushLeft, at / 100 - PushTop), "a crate or a plate inside");
			}
			const auto key = [&](std::array<int, 3> s) { std::sort(s.begin(), s.end()); return static_cast<std::size_t>((s[0] * n + s[1]) * n + s[2]); };
			auto seen = std::vector<bool>(static_cast<std::size_t>(n) * n * n, false);
			auto queue = std::vector<std::array<int, 3>>{ { cell(plan[3]), cell(plan[4]), cell(plan[5]) } };
			seen[key(queue[0])] = true;
			for (auto i = std::size_t{ 0 }; i < queue.size(); i++) {
				for (auto k = 0; k < 3; k++) {
					for (const auto& [dx, dy] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } }) {
						const auto s = queue[i];
						const auto x = s[static_cast<std::size_t>(k)] % w, y = s[static_cast<std::size_t>(k)] / w;
						// It was pushed from x - dx : free then, and the player stood behind it (inside or along the walls, not on a crate nor the key)
						const auto fx = x - dx, fy = y - dy, px = fx - dx, py = fy - dy;
						const auto taken = [&](int tx, int ty) { for (auto o = 0; o < 3; o++) { if (o != k && s[static_cast<std::size_t>(o)] % w == tx && s[static_cast<std::size_t>(o)] / w == ty) { return true; } } return false; };
						if (!inside(fx, fy) || taken(fx, fy) || taken(px, py) || (px + PushLeft == 8 && py + PushTop == 4)) {
							continue;
						}
						auto before = s;
						before[static_cast<std::size_t>(k)] = fy * w + fx;
						const auto id = key(before);
						if (!seen[id]) {
							seen[id] = true;
							queue.push_back(before);
						}
					}
				}
			}
			// Every placing of three crates
			auto total = std::size_t{ 0 };
			for (auto a = 0; a < n; a++) { for (auto b = a + 1; b < n; b++) { for (auto c = b + 1; c < n; c++) { total += inside(a % w, a / w) && inside(b % w, b / w) && inside(c % w, c / w) ? 1 : 0; } } }
			Expect(queue.size() == total, "the crates are never stuck : " + std::to_string(queue.size()) + " of " + std::to_string(total));
		}
	}
	// The rooms : varied inside ; the puzzles of a theme : all of them, rather its own
	{
		auto shapes = std::set<std::vector<dungeon::Ground>>{};
		auto rooms = 0, whole = 0;
		for (auto seed = 0ULL; seed < 200; seed++) {
			auto place = dungeon::Place{ "w_x_0_0", 5, "w_0_0", 1, 2, Dungeons().of(static_cast<int>(seed % 4)) };
			const auto layout = dungeon::Generate(place.theme, seed);
			for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
				const auto kind = layout.rooms[static_cast<std::size_t>(i)].kind;
				if (kind != dungeon::RoomKind::Fight && kind != dungeon::RoomKind::Nest) {
					continue;
				}
				// (A puzzle fills it)
				if (dungeon::RoomPuzzle(layout, place, i) >= 0) {
					continue;
				}
				const auto shape = dungeon::Shape(layout, place, i);
				Expect(shape == dungeon::Shape(layout, place, i), "the same room for the same seed");
				shapes.insert(shape);
				rooms++;
				whole += std::count(shape.begin(), shape.end(), dungeon::Ground::Floor) >= 15 * 10 - 6 ? 1 : 0;
			}
		}
		Expect(static_cast<int>(shapes.size()) > rooms * 9 / 10, "varied rooms : " + std::to_string(shapes.size()) + " of " + std::to_string(rooms));
		Expect(whole < rooms / 5, "rooms left open : " + std::to_string(whole) + " of " + std::to_string(rooms));
		std::printf("%d rooms, %zu shapes, %d nearly open\n", rooms, shapes.size(), whole);
		for (auto faction = 0; faction < 4; faction++) {
			auto small = std::map<int, int>{}, big = std::map<int, int>{};
			auto place = dungeon::Place{ "w_x_0_0", 5, "w_0_0", 1, 2, Dungeons().of(faction) };
			for (auto seed = 0ULL; seed < 2000; seed++) {
				small[dungeon::SmallPuzzle(place, seed)]++;
				big[dungeon::BigPuzzle(place, seed)]++;
			}
			Expect(small.size() == 4 && big.size() == 4 && small[faction] > 900 && big[faction] > 900 && small[faction] < 1500, "the puzzles drawn");
			place.first = true;
			Expect(dungeon::SmallPuzzle(place, 77) == faction && dungeon::BigPuzzle(place, 78) == faction, "the first dungeon : its own");
		}
		// The puzzles of the keys of a pack (Data/Dungeons/puzzles key=small|big) : drawn after the game's four, never a theme's own ; their room open,
		// their key caged on their spot by its name, their room's script started there ; none in the base
		Expect(Dungeons().of(1).smallKeys.empty() && Dungeons().of(1).bigKeys.empty(), "the base : no puzzle of a key of a pack");
		auto theme = Dungeons().of(1);
		auto bells = dungeon::Puzzle{};
		bells.name = "bells";
		bells.key = "small";
		bells.spotX = 8;
		bells.spotY = 4;
		auto gong = bells;
		gong.name = "gong";
		gong.key = "big";
		gong.spotX = 7;
		theme.smallKeys = { bells };
		theme.bigKeys = { gong };
		auto packed = dungeon::Place{ "w_x_0_0", 5, "w_0_0", 1, 2, theme };
		auto small = std::map<int, int>{}, big = std::map<int, int>{};
		auto same = 0;
		const auto plain = dungeon::Place{ "w_x_0_0", 5, "w_0_0", 1, 2, Dungeons().of(1) };
		for (auto seed = 0ULL; seed < 2000; seed++) {
			small[dungeon::SmallPuzzle(packed, seed)]++;
			big[dungeon::BigPuzzle(packed, seed)]++;
			same += dungeon::SmallPuzzle(packed, seed) == dungeon::SmallPuzzle(plain, seed) ? 1 : 0;
		}
		Expect(small.size() == 5 && big.size() == 5 && small[4] > 100 && big[4] > 100 && small[1] > 900, "a pack's puzzles of the keys drawn among the game's");
		Expect(same > 1000, "the theme's own puzzle kept as often");
		Expect(dungeon::KeyPuzzleName(packed, 1, false) == "lanterns" && dungeon::KeyPuzzleName(packed, 4, false) == "bells" && dungeon::KeyPuzzleName(packed, 4, true) == "gong"
			&& dungeon::KeyPuzzle(packed, 3, true) == nullptr, "the puzzles of the keys by name");
		auto found = std::array<std::uint64_t, 2>{ 0, 0 };
		for (auto seed = 1ULL; seed < 400 && (found[0] == 0 || found[1] == 0); seed++) {
			const auto layout = dungeon::Generate(theme, seed, false);
			for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
				const auto* pack = dungeon::PackKeyPuzzle(layout, packed, i);
				if (pack == nullptr) {
					continue;
				}
				const auto big = layout.rooms[static_cast<std::size_t>(i)].kind == dungeon::RoomKind::BossKey;
				// (The first of each, checked whole)
				if (found[big ? 1 : 0] != 0) {
					continue;
				}
				found[big ? 1 : 0] = seed;
				const auto shape = dungeon::Shape(layout, packed, i);
				const auto inside = std::count(shape.begin(), shape.end(), dungeon::Ground::Floor);
				Expect(inside >= 15 * 10, "the room of a pack's puzzle of a key open (" + std::to_string(inside) + " blocks)");
				const auto floors = dungeon::Build(layout, packed);
				const auto& room = layout.rooms[static_cast<std::size_t>(i)];
				const auto x0 = room.x * dungeon::RoomWidth, y0 = room.y * dungeon::RoomHeight;
				const auto key = "Levels/dungeon.miniska, place, " + std::string{ big ? "bosskey" : "key" } + ", " + std::to_string(x0 + pack->spotX) + ", " + std::to_string(y0 + pack->spotY) + ", w_x_0_0, " + std::to_string(i) + ", " + pack->name;
				const auto play = "Levels/puzzles/play/" + pack->name + ".miniska, room, " + std::to_string(x0) + ", " + std::to_string(y0) + ", w_x_0_0, " + std::to_string(i) + ", ";
				auto hasKey = false, hasPlay = false;
				for (const auto& line : floors[static_cast<std::size_t>(room.floor)].events) {
					hasKey = hasKey || line.find(key) != std::string::npos;
					hasPlay = hasPlay || line.find(play) != std::string::npos;
				}
				Expect(hasKey && hasPlay, "a pack's puzzle of a key : its key caged on its spot, its room's script (" + pack->name + ", seed " + std::to_string(seed) + ")");
				Expect(dungeon::CheckFloors(layout, packed, floors).empty(), "its floors walked");
			}
		}
		Expect(found[0] != 0 && found[1] != 0, "a pack's puzzle of each key met");
		std::printf("a pack's puzzle of a key : of the small key in arbre:%llu, of the big key in arbre:%llu\n", static_cast<unsigned long long>(found[0]), static_cast<unsigned long long>(found[1]));
	}
	{
		// The traps : in about a room in 5 ; never against a way or what stands there, safe ground on both sides
		auto rooms = 0, trapped = 0, lines = 0, dungeons = 0;
		for (auto faction = 0; faction < 4; faction++) {
			for (auto seed = 1ULL; seed <= 100; seed++) {
				const auto place = dungeon::Place{ "w_x_0_0", 5, "w_0_0", 1, 2, Dungeons().of(faction) };
				const auto layout = dungeon::Generate(place.theme, seed * 7919ULL, false);
				dungeons++;
				for (auto i = 0; i < static_cast<int>(layout.rooms.size()); i++) {
					rooms++;
					const auto traps = dungeon::Traps(layout, place, i);
					trapped += traps.empty() ? 0 : 1;
					const auto shape = dungeon::Shape(layout, place, i);
					const auto [sx, sy] = dungeon::Spot(layout, place, i);
					for (const auto& line : traps) {
						lines++;
						for (const auto& [x, y] : line) {
							Expect(shape[static_cast<std::size_t>(y * dungeon::RoomWidth + x)] == dungeon::Ground::Floor && std::max(std::abs(x - sx), std::abs(y - sy)) > 1, "a trap on the floor, off what stands there");
						}
					}
				}
			}
		}
		std::printf("traps : %d rooms of %d, %d lines, %.1f a dungeon\n", trapped, rooms, lines, static_cast<double>(trapped) / dungeons);
		Expect(trapped > dungeons, "a room of traps a dungeon at least");
	}
	auto codes = std::set<int>{}, shells = std::set<int>{}, mixes = std::set<int>{};
	for (auto seed = 0ULL; seed < 2000; seed++) {
		const auto code = std::to_string(dungeon::DialCode(seed, 3));
		Expect(code.size() == 3 && code != "111" && code.find_first_not_of("1234") == std::string::npos, "the dials " + code);
		auto plan = std::to_string(dungeon::ShellPlan(seed, 3));
		shells.insert(dungeon::ShellPlan(seed, 3));
		std::sort(plan.begin(), plan.end());
		Expect(plan == "112233", "the shells " + plan);
		const auto mix = std::to_string(dungeon::MixPlan(seed, 3));
		Expect(mix.size() == 3 && mix.find_first_not_of("123") == std::string::npos && mix[0] != mix[1] && mix[1] != mix[2], "the mixes " + mix);
		codes.insert(dungeon::DialCode(seed, 3));
		mixes.insert(dungeon::MixPlan(seed, 3));
	}
	Expect(codes.size() > 55 && shells.size() > 80 && mixes.size() == 12, "varied small keys");
	for (auto seed = 0ULL; seed < 400; seed++) {
		const auto goal = dungeon::BasinGoal(seed, 3);
		auto reached = std::set<std::array<int, 3>>{ { 8, 0, 0 } };
		auto queue = std::vector<std::array<int, 3>>{ { 8, 0, 0 } };
		const std::array<int, 3> room{ 8, 5, 3 };
		auto found = false;
		for (auto i = std::size_t{ 0 }; i < queue.size(); i++) {
			found = found || queue[i][0] == goal;
			for (auto a = 0U; a < 3; a++) { for (auto b = 0U; b < 3; b++) {
				auto s = queue[i];
				const auto poured = a == b ? 0 : std::min(s[a], room[b] - s[b]);
				s[a] -= poured; s[b] += poured;
				if (reached.insert(s).second) { queue.push_back(s); }
			} }
		}
		Expect(found && goal != 8, "the basins, seed " + std::to_string(seed));
		const auto first = dungeon::FirstCanvas(seed, 3);
		auto strokes = 0;
		const std::function<void(int, int)> go = [&](int at, int mask) {
			strokes += mask == 511 ? 1 : 0;
			for (auto k = 0; k < 9; k++) { if (!((mask >> k) & 1) && std::abs(k % 3 - at % 3) + std::abs(k / 3 - at / 3) == 1) { go(k, mask | (1 << k)); } }
		};
		go(first, 1 << first);
		Expect(strokes > 0, "the canvases, seed " + std::to_string(seed));
	}
	return failures == 0 ? 0 : 1;
}
