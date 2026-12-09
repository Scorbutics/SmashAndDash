#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <vector>
#include <string>
#include "Layout.h"

// The content of the dungeons (plain C++) : what lives in each theme, from Data/Dungeons (<kind>.ini, nests.ini)
namespace dungeon {
	struct Catalog {
		std::array<Theme, Factions> themes;
		const Theme& of(int faction) const { return themes.at(static_cast<std::size_t>(faction)); }
		// The ice cave of the massifs of the Beyond (glace.ini), apart from the factions : its faction the Marees' (its door, its words)
		Theme ice;
		// The kinds of the packs (Data/Dungeons/<name>.ini, like=) : in the Beyond, a share of the dungeons of the kind each is like
		std::vector<Theme> variants;
		// The theme of the dungeon of a region of the Beyond of that faction : a kind of a pack by its share (drawn from the region), else none
		const Theme* variantOf(int faction, int rx, int ry, std::int64_t seed) const;
		// The masterpiece of the land of that faction when a kind of a pack takes its place (masterpiece=true), else none
		const Theme* masterpieceOf(int faction) const;
	};
	// "folder" : Data/Dungeons. Throws (the file, the line) on a missing file, an unknown or a missing key, a value that cannot be used
	Catalog LoadCatalog(const std::string& folder);
	// The puzzles of the rooms (<folder>/puzzles/<name>.ini : those of the base and of the packs), by name
	std::map<std::string, Puzzle> LoadPuzzles(const std::string& folder);
}
