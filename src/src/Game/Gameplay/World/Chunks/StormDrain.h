#pragma once
#include <functional>
#include <map>
#include <random>
#include <utility>
#include <vector>
#include "Painted.h"

// What a storm takes from the painted world (plain C++ : ctest -R sad_chunks) : a cell at a time, around the player or around its middle,
// a share of a region at most, and gives back. World/Storm plays it.
namespace chunks {
	class StormDrain {
	public:
		// The blocks of a region, the share taken at most (percents)
		static constexpr int Region = 320, Most = 20;
		static constexpr int MostCells = Region / Painted::Cell * (Region / Painted::Cell) * Most / 100;
		// Around the player (never nearer than Near), around the middle (blocks)
		static constexpr float Around = 24.F, Near = 3.F, Reach = 60.F;
		// What it gives back goes that fast (blocks a second)
		static constexpr float Rush = 45.F;

		// "safe" : this block cannot be taken. Takes a cell or nothing
		bool take(Painted& world, std::pair<float, float> player, std::pair<float, float> middle, const std::function<bool(int, int)>& safe, std::minstd_rand& random);
		// All of it comes back, from there : a little at each call ; false : nothing left
		void release(std::pair<float, float> from);
		bool rush(Painted& world, unsigned int elapsed);
		void clear();
		// Read from a save
		void add(std::pair<int, int> cell);

		const std::vector<std::pair<int, int>>& held() const { return m_held; }
		bool releasing() const { return m_releasing; }
		static std::pair<int, int> RegionOf(int x, int y) { return { x / Region, y / Region }; }
		int taken(int x, int y) const;

	private:
		std::vector<std::pair<int, int>> m_held;
		std::map<std::pair<int, int>, int> m_taken;
		std::pair<float, float> m_from;
		float m_radius = 0.F;
		bool m_releasing = false;
	};
}
