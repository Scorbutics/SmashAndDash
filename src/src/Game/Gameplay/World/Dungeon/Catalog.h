#pragma once
#include <array>
#include <map>
#include <string>
#include "Layout.h"

// The content of the dungeons (plain C++) : what lives in each theme, from Data/Dungeons (<kind>.ini, nests.ini)
namespace dungeon {
	struct Catalog {
		std::array<Theme, Factions> themes;
		const Theme& of(int faction) const { return themes.at(static_cast<std::size_t>(faction)); }
		// The ice cave of the massifs of the Beyond (glace.ini), apart from the factions : its faction the Marees' (its door, its words)
		Theme ice;
	};
	// "folder" : Data/Dungeons. Throws (the file, the line) on a missing file, an unknown or a missing key, a value that cannot be used
	Catalog LoadCatalog(const std::string& folder);
	// The puzzles of the rooms (<folder>/puzzles/<name>.ini : those of the base and of the packs), by name
	std::map<std::string, Puzzle> LoadPuzzles(const std::string& folder);
}
