#pragma once
#include <optional>
#include <string>
#include <vector>

// The packs laid over the files of the game (ska::Assets::layer) : the Kanto pack over the public base, and others over them, the last
// one on top (packs/kanto/README.md). Chosen by SAD_PACKS=<folder>[:<folder>...] (";" too), else by the file packs.txt of the game
// (a folder a line, "#" a note ; kept out of git : what this copy of the game plays) ; none : the base alone. Plain C++.
namespace packs {
	// The folders of the packs, from the bottom one to the top one : those of "asked" (SAD_PACKS) when given, else those of "file"
	std::vector<std::string> Roots(const char* asked, const std::optional<std::string>& file);

	// The packs of this game laid over its files (SAD_PACKS, packs.txt), before any of them is read ; the folders kept
	std::vector<std::string> Use();
}
