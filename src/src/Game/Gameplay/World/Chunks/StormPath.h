#pragma once
#include <utility>

// Where a storm is (plain C++ : ctest -R sad_chunks) : a cell that crosses the land in a straight line, a pure function of the time played.
// World/Storm plays it.
namespace chunks {
	struct StormPath {
		// The radius of the cell, of its middle, of its heart (blocks) ; how far it is heard
		static constexpr float Edge = 30.F, Middle = 18.F, Heart = 8.F, Heard = 120.F;
		// It is announced (ms) before its edge is there, goes at this pace (blocks a second)
		static constexpr long long Warning = 120000;
		static constexpr float Pace = 0.2F;
		// Its life : the warning, the crossing, then it dies away
		static constexpr long long Crossing = 360000, Fading = 20000;

		long long start = 0;
		// Where it was to be felt first, its way (of length 1)
		float x = 0.F, y = 0.F, dx = 1.F, dy = 0.F;

		// "warning" : shorter for the one that is called
		static StormPath Towards(float x, float y, float dx, float dy, long long now, long long warning = Warning);

		std::pair<float, float> center(long long time) const;
		bool alive(long long time) const { return time >= start && time < start + Warning + Crossing; }
		// 0 .. 1 : it dies away at its end
		float strength(long long time) const;
		// 0 out of it, 1 its edge, 2 its middle, 3 its heart
		static int Ring(float distance);
		float distance(float px, float py, long long time) const;
		// How far is seen there (blocks) ; how thick its fog is (0 : none .. 1)
		static float Sight(float distance);
		static float Fog(float distance);
		// The walk of the trainer under it (World/Storm, GridMovementSystem) : no running, slower and slower towards its heart ; the pace of the walk
		// (1 out of it, WalkSlowest at its middle)
		static constexpr float WalkSlowest = 0.5F;
		static bool Runs(float distance) { return distance >= Edge; }
		static float WalkPace(float distance);
	};
}
