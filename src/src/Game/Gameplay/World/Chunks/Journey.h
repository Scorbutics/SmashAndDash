#pragma once
#include <cstdint>
#include <functional>
#include "../Generation/Png.h"
#include "Painted.h"

// The carnet de route (Data/Ui/menu.miniska, Map.journey) : the world as the player painted it, nothing else (plain C++ : ctest -R sad_chunks).
// The cells painted in a wash of their ground, inked at their edge ; the rest the bare parchment (nothing unseen is shown, no place named :
// the hints stay words) ; the player a seal in the middle.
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
	// The parchment, the ink, the seal (the tests read them)
	constexpr std::uint8_t Parchment[3] = { 236, 224, 196 };
	constexpr std::uint8_t Ink[3] = { 58, 48, 42 };
	constexpr std::uint8_t Seal[3] = { 178, 44, 34 };
}
