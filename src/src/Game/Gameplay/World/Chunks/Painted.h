#pragma once
#include <bitset>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <string>
#include <utility>

// What the player painted of the infinite world (plain C++, no engine : ctest -R sad_chunks) : the world is an ink sketch on
// parchment, it gains its colours where the player goes. Kept by cells of 2 x 2 blocks, saved in <save>/painted.txt.
namespace chunks {
	class Painted {
	public:
		// A cell, the cells of a side of a chunk (40 blocks) ; the time a cell takes to gain its colours (ms)
		static constexpr int Cell = 2;
		static constexpr int Side = 20;
		static constexpr int FadeTime = 900;

		// The blocks at most "radius" away from a block : how many cells are new
		int paint(int blockX, int blockY, float radius);
		// The blocks of a rectangle, all of them
		int paintAll(int blockX, int blockY, int width, int height);
		// The cell of a block loses its colours : which one
		std::pair<int, int> wash(int blockX, int blockY);
		// A cell gets them back
		void restore(std::pair<int, int> cell);
		// The time goes (ms) : the new cells gain their colours
		void update(unsigned int elapsed);
		// Nothing is gaining its colours
		bool still() const { return m_fresh.empty() && m_washed.empty(); }

		bool painted(int blockX, int blockY) const;
		// The colours at a point of the world, in blocks : 0 a sketch .. 1 painted, smooth between the cells
		float at(float x, float y) const;
		// How much of a rectangle of blocks is painted, percents
		int percent(int blockX, int blockY, int width, int height) const;
		// The blocks painted, everywhere
		int blocks() const;
		bool empty() const { return m_chunks.empty(); }

		// Changed since the last save
		bool dirty() const { return m_dirty; }
		void save(std::ostream& out);
		void load(std::istream& in);

	private:
		using Bits = std::bitset<Side * Side>;
		bool set(int cellX, int cellY);
		bool get(int cellX, int cellY) const;
		float value(int cellX, int cellY) const;

		std::map<std::pair<int, int>, Bits> m_chunks;
		// The cells gaining their colours : the time since (ms)
		std::map<std::pair<int, int>, unsigned int> m_fresh;
		// The cells losing their colours : the time left (ms)
		std::map<std::pair<int, int>, unsigned int> m_washed;
		bool m_dirty = false;
	};
}
