#pragma once
#include <cstdint>
#include <string>
#include <vector>

// The lines of the golden files of the world generator (tests/worldgen/golden.txt : the finite world, infinite.txt :
// the infinite one), made by the C++ generator : sad_worldgen_test compares them with the files, "sad_worldgen_test
// --write" writes them. The fields are summed up by an FNV-1a 64 hash of their exact values (the bits of the floats).
// Run from the root of the repository.
namespace goldens {
	std::vector<std::string> Finite();
	std::vector<std::string> Infinite();
	// The files of the region of the first village, built in a window "margin" blocks around it, summed up : a line a file
	std::vector<std::string> StartRegionFiles(std::int64_t seed, int margin);
}
