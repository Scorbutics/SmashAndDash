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
		// The themes of the base factions (KindOf)
		std::array<Theme, Factions> themes;
		// The theme of a faction (a land, the tower : borders::Like, the base faction it borrows from ; its faction the one asked for)
		Theme of(int faction) const {
			auto theme = themes.at(static_cast<std::size_t>(borders::Like(faction)));
			theme.faction = faction;
			return theme;
		}
		// The ice cave of the massifs of the Beyond (glace.ini), apart from the factions : its faction the sea land's (Data/World/layout.miniska SEA : its door, its words)
		Theme ice;
		// The kinds of the packs (Data/Dungeons/<name>.ini, like=) : in the Beyond, a share of the dungeons of the kind each is like (the towers
		// too) ; a share of the small dungeons of the lands of its theme ; the masterpiece of its land
		std::vector<Theme> variants;
		// (Of a faction : a land, the tower ; the kinds of the packs are like a base faction, borders::Like)
		// The theme of the dungeon of a region of the Beyond of that faction : a kind of a pack by its share (drawn from the region), else none
		const Theme* variantOf(int faction, int rx, int ry, std::int64_t seed) const;
		// The masterpiece of the land of that faction when a kind of a pack takes its place (masterpiece=true), else none
		const Theme* masterpieceOf(int faction) const;
		// The theme of a small dungeon of a land of that theme (its faction 0 .. 3) : a kind of a pack by its small= (drawn from the land and
		// which of its two), else none
		const Theme* smallOf(int faction, int land, int which, std::int64_t seed) const;
	};
	// "folder" : Data/Dungeons. Throws (the file, the line) on a missing file, an unknown or a missing key, a value that cannot be used
	Catalog LoadCatalog(const std::string& folder);
	// The puzzles of the rooms (<folder>/puzzles/<name>.ini : those of the base and of the packs), by name
	std::map<std::string, Puzzle> LoadPuzzles(const std::string& folder);
}
