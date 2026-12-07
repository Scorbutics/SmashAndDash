#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "../Generation/Png.h"
#include "Painted.h"

// The carnet de route (Data/Ui/menu.miniska, Map.journey) : the world as the player painted it, nothing else (plain C++ : ctest -R sad_chunks).
// The cells painted in a wash of their ground, inked at their edge ; the rest the bare parchment (nothing unseen is shown) ; the player a seal in
// the middle. Over it, its marks (JourneyMarks) : the lands, the villages, the places the player found (a painted cell by them), named by the script.
namespace chunks {
	// What a block of the world is on the map
	enum class MapGround : std::uint8_t { Meadow = 0, Woods = 1, Snow = 2, Desert = 3, Sea = 4, Shallow = 5 };

	struct JourneyView {
		// The block in the middle (the player), the size of the picture (pixels), the blocks a pixel
		int middleX = 0;
		int middleY = 0;
		int width = 0;
		int height = 0;
		int scale = 1;
	};

	// A pixel is painted when one of its cells is
	worldgen::RgbImage Journey(const Painted& painted, const JourneyView& view, const std::function<MapGround(int, int)>& ground);
	// A place of the world the map may mark : "what" given back as it is (Data/Ui/journey.miniska names it) ; found when a cell this near one of its
	// blocks (seen, else its own) is painted
	struct JourneySpot {
		std::string what;
		int x = 0;
		int y = 0;
		std::vector<std::pair<int, int>> seen;
	};
	struct JourneyMark {
		std::string what;
		int px = 0;
		int py = 0;
	};
	constexpr int SpotReach = 3;
	// A land is named in a picture once this many of its pixels are painted there
	constexpr int LandPixels = 24;
	// The marks of the picture of a view (Journey) : the spots in it that were found, then each land painted there ("land <n>" : landAt, the land of
	// a block, < 0 none) at the painted pixel of it nearest to the middle of its painted pixels
	std::vector<JourneyMark> JourneyMarks(const Painted& painted, const JourneyView& view, const std::vector<JourneySpot>& spots, const std::function<int(int, int)>& landAt);
	// The parchment, the ink, the seal (the tests read them)
	constexpr std::uint8_t Parchment[3] = { 236, 224, 196 };
	constexpr std::uint8_t Ink[3] = { 58, 48, 42 };
	constexpr std::uint8_t Seal[3] = { 178, 44, 34 };
}
