#include "Catalog.h"
#include <fstream>
#include <functional>
#include <set>
#include <stdexcept>
#include "Base/IO/Assets.h"

namespace {
	std::string Trim(const std::string& text) {
		const auto first = text.find_first_not_of(" \t\r");
		return first == std::string::npos ? std::string{} : text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
	}

	std::vector<std::string> Split(const std::string& text) {
		auto result = std::vector<std::string>{};
		for (auto from = std::size_t{ 0 };;) {
			const auto comma = text.find(',', from);
			result.push_back(Trim(text.substr(from, comma - from)));
			if (result.back().empty()) {
				throw std::invalid_argument{ "an empty value" };
			}
			if (comma == std::string::npos) {
				return result;
			}
			from = comma + 1;
		}
	}

	int Number(const std::string& text) {
		auto end = std::size_t{ 0 };
		auto value = -1;
		try {
			value = std::stoi(text, &end);
		} catch (const std::logic_error&) {
		}
		if (value < 0 || end != text.size()) {
			throw std::invalid_argument{ "\"" + text + "\" is not a number" };
		}
		return value;
	}

	std::vector<dungeon::Guardian> Guardians(const std::string& text) {
		auto result = std::vector<dungeon::Guardian>{};
		for (const auto& entry : Split(text)) {
			const auto colon = entry.find(':');
			if (colon == std::string::npos) {
				throw std::invalid_argument{ "\"" + entry + "\" : species:levels expected" };
			}
			result.push_back({ Number(entry.substr(0, colon)), Number(entry.substr(colon + 1)) });
		}
		return result;
	}

	// The "key=value" lines of a file ("; ..." a comment, "[...]" a section), each given to "read" : an error tells where
	void Read(const std::string& path, const std::function<void(const std::string&, const std::string&)>& read) {
		auto in = ska::Assets::stream(path);
		if (!in) {
			throw std::runtime_error{ path + " : cannot be read" };
		}
		auto seen = std::set<std::string>{};
		auto line = std::string{};
		for (auto number = 1; std::getline(in, line); number++) {
			line = Trim(line);
			if (line.empty() || line[0] == ';' || line[0] == '[') {
				continue;
			}
			try {
				const auto equal = line.find('=');
				if (equal == std::string::npos) {
					throw std::invalid_argument{ "key=value expected" };
				}
				const auto key = Trim(line.substr(0, equal));
				if (!seen.insert(key).second) {
					throw std::invalid_argument{ "\"" + key + "\" a second time" };
				}
				read(key, Trim(line.substr(equal + 1)));
			} catch (const std::invalid_argument& error) {
				throw std::runtime_error{ path + ":" + std::to_string(number) + " : " + error.what() };
			}
		}
	}
}

std::map<std::string, dungeon::Puzzle> dungeon::LoadPuzzles(const std::string& folder) {
	auto puzzles = std::map<std::string, Puzzle>{};
	for (const auto& file : ska::Assets::list(folder + "/puzzles")) {
		if (file.size() <= 4 || file.compare(file.size() - 4, 4, ".ini") != 0) {
			continue;
		}
		auto puzzle = Puzzle{};
		puzzle.name = file.substr(0, file.size() - 4);
		Read(folder + "/puzzles/" + file, [&puzzle](const std::string& key, const std::string& value) {
			if (key == "spot") {
				const auto at = Split(value);
				if (at.size() != 2) {
					throw std::invalid_argument{ "spot : x, y" };
				}
				puzzle.spotX = Number(at[0]);
				puzzle.spotY = Number(at[1]);
			} else if (key == "pits") {
				puzzle.pits = Number(value) != 0;
			} else if (key == "sealed") {
				puzzle.sealed = Number(value) != 0;
			} else if (key == "key") {
				if (value != "small" && value != "big") {
					throw std::invalid_argument{ "key : small or big" };
				}
				puzzle.key = value;
			} else if (key != "test_theme" && key != "keep" && key != "goal" && key != "sides" && key != "play" && key != "out" && key != "early" && key != "things") {
				// (Those : tools/room)
				throw std::invalid_argument{ "unknown key \"" + key + "\"" };
			}
		});
		puzzles[puzzle.name] = puzzle;
	}
	return puzzles;
}

dungeon::Catalog dungeon::LoadCatalog(const std::string& folder) {
	const auto puzzles = LoadPuzzles(folder);
	auto nests = std::map<std::string, int>{};
	Read(folder + "/nests.ini", [&nests](const std::string& type, const std::string& species) { nests[type] = Number(species); });

	auto catalog = Catalog{};
	for (auto faction = 0; faction <= Factions; faction++) {
		// (The last one : the ice cave, apart)
		const auto ice = faction == Factions;
		auto& theme = ice ? catalog.ice : catalog.themes[static_cast<std::size_t>(faction)];
		theme.faction = ice ? 3 : faction;
		theme.kind = ice ? "glace" : KindOf(faction);
		theme.nests = nests;
		for (const auto& [name, puzzle] : puzzles) {
			if (puzzle.key == "small") {
				theme.smallKeys.push_back(puzzle);
			} else if (puzzle.key == "big") {
				theme.bigKeys.push_back(puzzle);
			}
		}
		const auto path = folder + "/" + theme.kind + ".ini";
		Read(path, [&theme, &puzzles](const std::string& key, const std::string& value) {
			if (key == "name") {
				theme.name = value;
			} else if (key == "types") {
				theme.types = Split(value);
			} else if (key == "wild") {
				for (const auto& species : Split(value)) {
					theme.wild.push_back(Number(species));
				}
			} else if (key == "champions") {
				theme.champions = Guardians(value);
			} else if (key == "bosses") {
				theme.bosses = Guardians(value);
			} else if (key == "puzzles") {
				for (const auto& puzzle : Split(value)) {
					const auto found = puzzles.find(puzzle);
					if (found == puzzles.end()) {
						throw std::invalid_argument{ "\"" + puzzle + "\" is not a puzzle (Data/Dungeons/puzzles/" + puzzle + ".ini)" };
					}
					if (!found->second.key.empty()) {
						throw std::invalid_argument{ "\"" + puzzle + "\" is a puzzle of a key (key=" + found->second.key + ") : drawn in the rooms of the keys, not named" };
					}
					theme.puzzles.push_back(found->second);
				}
			} else if (key == "abilities") {
				theme.abilities = Split(value);
			} else if (key == "chipset") {
				theme.chipset = value;
			} else {
				throw std::invalid_argument{ "unknown key \"" + key + "\"" };
			}
		});
		const auto need = [&path](const bool ok, const std::string& what) {
			if (!ok) {
				throw std::runtime_error{ path + " : " + what };
			}
		};
		need(!theme.name.empty(), "no name");
		need(std::set<std::string>(theme.types.begin(), theme.types.end()).size() >= 2, "types : two different ones at least");
		need(!theme.wild.empty(), "no wild");
		need(!theme.champions.empty(), "no champions");
		need(!theme.bosses.empty(), "no bosses");
		need(!theme.puzzles.empty(), "no puzzles");
		for (const auto& type : theme.types) {
			need(theme.nests.count(type) != 0, "the type " + type + " has no nest (nests.ini)");
		}
		need(theme.abilities.empty() || theme.abilities.size() == 2, "abilities : two or none");
		for (const auto& ability : theme.abilities) {
			need(IsAbility(ability), "abilities : " + ability + " is not one (Layout.cpp IsAbility)");
			need(HelperOf(ability).empty() || theme.nests.count(HelperOf(ability)) != 0, "the ability " + ability + " : its type " + HelperOf(ability) + " has no nest (nests.ini)");
		}
	}
	return catalog;
}
