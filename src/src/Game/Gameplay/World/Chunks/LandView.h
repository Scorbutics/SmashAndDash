#pragma once
#include <array>
#include <string>
#include <utility>
#include <vector>
#include "../Generation/Png.h"
#include "Painted.h"
#include "Season.h"

// The land under the roof of a tower (plain C++ : tools/roof-view draws it without the game) : the chunks of the world around it, as they are
// drawn, a block Scale pixels instead of 48. What the player painted has its colours, the rest is a sketch. A chunk at a time (step) : it
// is begun as the player comes into the tower. World/Roof shows it.
namespace chunks {
	class LandView {
	public:
		static constexpr int Scale = 16;
		// Its size in blocks : what the screen shows at that scale, and the margin of its slide
		static constexpr int Width = 104, Height = 66;

		// Around a block of the world, its files in this folder ; corr : Resources/Chipsets/corr.png
		LandView(std::string folder, const std::string& corr, std::pair<int, int> middle, Season season);
		// A chunk ; true : all is drawn
		bool step();
		bool ready() const { return m_next == m_chunks.size(); }
		// Not written by the world yet : left to the clouds
		int missing() const { return m_missing; }
		const worldgen::RgbImage& colours() const { return m_colours; }
		// By what is painted : the sketch where it is not (as Shaders/paper), the haze of the height
		worldgen::RgbImage shown(const Painted& painted) const;

	private:
		bool draw(int cx, int cy);

		std::string m_folder;
		worldgen::RgbImage m_corr;
		int m_left, m_top;
		Season m_season;
		std::vector<std::pair<int, int>> m_chunks;
		std::size_t m_next = 0;
		int m_missing = 0;
		worldgen::RgbImage m_colours;
		// The cell of each colour of the corr image
		std::vector<std::pair<std::uint32_t, std::pair<int, int>>> m_cells;
	};
}
