#pragma once
#include <cstdint>
#include <utility>
#include <vector>
#include "../Generation/Infinite.h"
#include "../Generation/Png.h"
#include "Painted.h"

// The land around a tower, seen from its roof (plain C++ : tools/roof-view draws it without the game) : a map painted from the plan of the
// world, a block is Scale pixels. What the player painted has its colours, the rest is a sketch. Drawn a little at a time (step) : it is
// begun on the last floor. World/Roof shows it.
namespace chunks {
	class Panorama {
	public:
		static constexpr int Scale = 3;
		// Its size in blocks : what the screen shows at that scale, and the margin of its slide
		static constexpr int Width = 460, Height = 320;

		// Around a block of the world. Two pictures : all in colours, all in sketch ; which one is seen where : shown
		Panorama(worldgen::Infinite& plan, std::pair<int, int> middle);
		// A slice of the work (a few ms) ; true : all is drawn
		bool step();
		bool ready() const { return m_stage == Stages; }
		std::pair<int, int> middle() const { return m_middle; }
		const worldgen::RgbImage& colours() const { return m_colours; }
		const worldgen::RgbImage& sketch() const { return m_sketch; }
		// The two put together, by what is painted
		worldgen::RgbImage shown(const Painted& painted) const;

	private:
		struct Tone {
			float r = 0.F, g = 0.F, b = 0.F;
		};
		static constexpr int Stages = 4;
		// A point of the plan each Step blocks
		static constexpr int Step = 2;
		static constexpr int Columns = Width / Step + 2, Rows = Height / Step + 2;

		static Tone Mix(const Tone& a, const Tone& b, float k);
		static Tone Times(const Tone& a, float k);
		float at(const std::vector<float>& values, float x, float y) const;
		void put(int px, int py, const Tone& tone, float ink, float k = 1.F);
		void read(int row);
		void ground(int blockRow);
		void stands(int blockRow);
		void built();

		worldgen::Infinite& m_plan;
		std::pair<int, int> m_middle;
		int m_left, m_top;
		int m_stage = 0, m_row = 0;
		std::vector<float> m_height, m_wet, m_deep;
		std::vector<float> m_share[4];
		std::vector<int> m_biome;
		worldgen::RgbImage m_colours, m_sketch;
		// (The roads, one at a time)
		std::vector<std::pair<worldgen::Cell2, worldgen::Cell2>> m_roads;
		bool m_listed = false;
	};
}
