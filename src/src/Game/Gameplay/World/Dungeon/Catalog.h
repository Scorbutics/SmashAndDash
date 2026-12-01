#pragma once
#include <array>
#include <string>
#include "Layout.h"

// The content of the dungeons (plain C++) : what lives in each theme, from Data/Dungeons (<kind>.ini, nests.ini)
namespace dungeon {
	struct Catalog {
		std::array<Theme, Factions> themes;
		const Theme& of(int faction) const { return themes.at(static_cast<std::size_t>(faction)); }
	};
	// "folder" : Data/Dungeons. Throws (the file, the line) on a missing file, an unknown or a missing key, a value that cannot be used
	Catalog LoadCatalog(const std::string& folder);
}
