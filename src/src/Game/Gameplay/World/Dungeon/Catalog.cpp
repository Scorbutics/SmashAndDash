#include "Catalog.h"
#include <fstream>
#include <functional>
#include <set>
#include <stdexcept>
#include "Base/IO/Assets.h"
#include "../Borders/Lands.h"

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

namespace {
	// A theme from its file (a kind of a pack : pack, its keys like=, share=, text.<what>=)
	void ReadTheme(dungeon::Theme& theme, const std::string& path, const std::map<std::string, dungeon::Puzzle>& puzzles, const bool pack) {
		using namespace dungeon;
		Read(path, [&theme, &puzzles, pack](const std::string& key, const std::string& value) {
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
			} else if (key == "where") {
				theme.where = Split(value);
				for (const auto& w : theme.where) {
					if (w != "valley" && w != "land") {
						throw std::invalid_argument{ "where= valley, land (the first the world meets), not \"" + w + "\"" };
					}
				}
			} else if (pack && key == "like") {
				theme.kind = value;
			} else if (pack && key == "share") {
				theme.share = Number(value);
			} else if (pack && key == "small") {
				theme.small = Number(value);
			} else if (pack && key == "masterpiece") {
				if (value != "true" && value != "false") {
					throw std::invalid_argument{ "masterpiece=true or false" };
				}
				theme.masterpiece = value == "true";
			} else if (pack && key.rfind("text.", 0) == 0) {
				// (Its texts : Map.themeText, Levels/dungeon.miniska)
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
			need(IsAbility(ability), "abilities : " + ability + " is not one (Layout.cpp IsAbility, Data/Dungeons/abilities)");
			need(HelperOf(ability).empty() || theme.nests.count(HelperOf(ability)) != 0, "the ability " + ability + " : its type " + HelperOf(ability) + " has no nest (nests.ini)");
		}
	}
}

dungeon::Catalog dungeon::LoadCatalog(const std::string& folder) {
	const auto puzzles = LoadPuzzles(folder);
	auto nests = std::map<std::string, int>{};
	Read(folder + "/nests.ini", [&nests](const std::string& type, const std::string& species) { nests[type] = Number(species); });
	// The abilities of the packs (<folder>/abilities/<name>.ini)
	auto abilities = std::map<std::string, PackAbility>{};
	for (const auto& file : ska::Assets::list(folder + "/abilities")) {
		if (file.size() <= 4 || file.compare(file.size() - 4, 4, ".ini") != 0) {
			continue;
		}
		auto ability = PackAbility{};
		ability.name = file.substr(0, file.size() - 4);
		const auto path = folder + "/abilities/" + file;
		Read(path, [&ability](const std::string& key, const std::string& value) {
			if (key == "type") {
				ability.type = value;
			} else if (key == "sprite") {
				ability.sprite = Number(value);
			} else if (key == "tool") {
				ability.tool = Number(value);
			} else {
				throw std::invalid_argument{ "unknown key \"" + key + "\" (type, sprite, tool)" };
			}
		});
		if (ability.sprite == 0 || ability.tool == 0) {
			throw std::runtime_error{ path + " : sprite= and tool=" };
		}
		if (ability.type.empty() ? false : nests.count(ability.type) == 0) {
			throw std::runtime_error{ path + " : the type " + ability.type + " has no nest (nests.ini)" };
		}
		abilities[ability.name] = ability;
	}
	UsePackAbilities(abilities);

	auto catalog = Catalog{};
	const auto fresh = [&nests, &puzzles](Theme& theme) {
		theme.nests = nests;
		for (const auto& [name, puzzle] : puzzles) {
			if (puzzle.key != "small" && puzzle.key != "big") {
				continue;
			}
			const auto big = puzzle.key == "big";
			// (One a base faction names : in its place, its number)
			auto named = false;
			for (auto f = 0; f < static_cast<int>(theme.baseSmall.size()); f++) {
				const auto* faction = borders::FactionKindOf(f);
				if (faction != nullptr && (big ? faction->keyBig : faction->keySmall) == name) {
					(big ? theme.baseBig : theme.baseSmall)[static_cast<std::size_t>(f)] = puzzle;
					named = true;
				}
			}
			if (!named) {
				(big ? theme.bigKeys : theme.smallKeys).push_back(puzzle);
			}
		}
	};
	for (auto faction = 0; faction <= Factions; faction++) {
		// (The last one : the ice cave, apart)
		const auto ice = faction == Factions;
		auto& theme = ice ? catalog.ice : catalog.themes[static_cast<std::size_t>(faction)];
		theme.faction = ice ? 3 : faction;
		theme.kind = ice ? "glace" : KindOf(faction);
		fresh(theme);
		if (theme.kind.empty()) {
			// (A faction no pack in play brings)
			continue;
		}
		ReadTheme(theme, folder + "/" + theme.kind + ".ini", puzzles, false);
	}
	// The kinds of the packs : any other <name>.ini, like= one of the game's
	auto game = std::set<std::string>{ "glace", "nests" };
	for (auto faction = 0; faction < Factions; faction++) {
		game.insert(KindOf(faction));
	}
	for (const auto& file : ska::Assets::list(folder)) {
		if (file.size() <= 4 || file.compare(file.size() - 4, 4, ".ini") != 0 || game.count(file.substr(0, file.size() - 4)) > 0) {
			continue;
		}
		auto theme = Theme{};
		theme.variant = file.substr(0, file.size() - 4);
		theme.kind = "";
		fresh(theme);
		const auto path = folder + "/" + file;
		ReadTheme(theme, path, puzzles, true);
		auto like = -1;
		for (auto f = 0; f < Factions; f++) {
			like = !theme.kind.empty() && theme.kind == KindOf(f) ? f : like;
		}
		if (like < 0) {
			throw std::runtime_error{ path + " : like=<kind> : the masterpiece of a faction in play (Data/World/factions)" };
		}
		if (like == borders::BaseTower && (theme.masterpiece || theme.small != 0)) {
			throw std::runtime_error{ path + " : like=" + theme.kind + " : a tower is no masterpiece and no small dungeon (masterpiece=, small=)" };
		}
		if (theme.share < 0 || theme.share > 100 || theme.small < 0 || theme.small > 100 || (theme.share == 0 && !theme.masterpiece && theme.small == 0)) {
			throw std::runtime_error{ path + " : share= the dungeons of its kind in the Beyond it takes, 0 .. 100 (percent), small= the small dungeons of "
				"its theme, 0 .. 100 ; one of them, or masterpiece=true" };
		}
		theme.faction = like;
		if (theme.masterpiece) {
			for (const auto& other : catalog.variants) {
				if (other.masterpiece && other.faction == like) {
					throw std::runtime_error{ path + " : masterpiece=true : " + other.variant + " is already the masterpiece of " + theme.kind };
				}
			}
		}
		if (theme.chipset.empty()) {
			theme.chipset = theme.variant;
		}
		catalog.variants.push_back(std::move(theme));
	}
	return catalog;
}

const dungeon::Theme* dungeon::Catalog::variantOf(const int faction, const int rx, const int ry, const std::int64_t seed) const {
	// (A roll of the region, the same whatever was asked before ; the kinds of the packs of that faction one after the other)
	auto roll = static_cast<int>((static_cast<std::uint64_t>(rx) * 73856093ULL ^ static_cast<std::uint64_t>(ry) * 19349663ULL
		^ static_cast<std::uint64_t>(seed) * 83492791ULL ^ 0x5eedULL) % 100ULL);
	for (const auto& theme : variants) {
		if (theme.faction != borders::Like(faction)) {
			continue;
		}
		if (roll < theme.share) {
			return &theme;
		}
		roll -= theme.share;
	}
	return nullptr;
}

const dungeon::Theme* dungeon::Catalog::masterpieceOf(const int faction) const {
	for (const auto& theme : variants) {
		if (theme.faction == borders::Like(faction) && theme.masterpiece) {
			return &theme;
		}
	}
	return nullptr;
}

const dungeon::Theme* dungeon::Catalog::smallOf(const int faction, const int land, const int which, const std::int64_t seed) const {
	// (A roll of the small dungeon, the same whatever was asked before ; the kinds of the packs of that faction one after the other)
	auto roll = static_cast<int>((static_cast<std::uint64_t>(land) * 2654435761ULL ^ static_cast<std::uint64_t>(which) * 40503ULL
		^ static_cast<std::uint64_t>(seed) * 83492791ULL ^ 0x5a11ULL) % 100ULL);
	for (const auto& theme : variants) {
		if (theme.faction != borders::Like(faction) || theme.small == 0) {
			continue;
		}
		if (roll < theme.small) {
			return &theme;
		}
		roll -= theme.small;
	}
	return nullptr;
}
