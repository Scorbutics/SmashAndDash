#pragma once
#include "Core/Draw/Color.h"
#include "Graphic/SDLSurface.h"
#include "Borders/Borders.h"
#include "Chunks/Season.h"
#include "Generation/Png.h"

// What the two files of the streamer share (WorldStreamer.cpp, WorldStreamerStaging.cpp)
namespace streamer {
	inline ska::SDLSurface Surface(const worldgen::RgbImage& image, const ska::Color* key = nullptr) {
		auto surface = ska::SDLSurface{};
		if (image.width > 0 && image.height > 0) {
			surface.loadFromRgb(image.rgb.data(), image.width, image.height, key);
		}
		return surface;
	}

	// A crossing the summer opens (into the sea land, Data/World/layout.miniska SEA : the shallow water dries)
	inline bool SummerCrossing(const borders::Crossing& c) {
		return c.tints == 1 << static_cast<int>(chunks::Season::Summer);
	}

	inline bool OneTint(const borders::Crossing& c) {
		return c.tints != 0 && (c.tints & (c.tints - 1)) == 0;
	}
}
