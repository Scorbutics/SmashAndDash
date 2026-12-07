#include "StormPath.h"
#include <algorithm>
#include <cmath>

using chunks::StormPath;

StormPath StormPath::Towards(const float x, const float y, const float dx, const float dy, const long long now, const long long warning) {
	const auto length = std::max(0.001F, std::hypot(dx, dy));
	auto path = StormPath{};
	// (Older than it is when its warning is shorter : nearer)
	path.start = now - (Warning - std::clamp(warning, 0LL, Warning));
	path.x = x;
	path.y = y;
	path.dx = dx / length;
	path.dy = dy / length;
	return path;
}

std::pair<float, float> StormPath::center(const long long time) const {
	// Its edge reaches (x, y) at the end of the warning
	const auto along = static_cast<float>(time - start - Warning) / 1000.F * Pace - Edge;
	return { x + dx * along, y + dy * along };
}

float StormPath::strength(const long long time) const {
	if (!alive(time)) {
		return 0.F;
	}
	const auto left = start + Warning + Crossing - time;
	return std::min(1.F, static_cast<float>(left) / static_cast<float>(Fading));
}

int StormPath::Ring(const float distance) {
	return distance < Heart ? 3 : distance < Middle ? 2 : distance < Edge ? 1 : 0;
}

float StormPath::distance(const float px, const float py, const long long time) const {
	const auto [cx, cy] = center(time);
	return std::hypot(px - cx, py - cy);
}

float StormPath::Sight(const float distance) {
	const auto between = [distance](const float a, const float b, const float from, const float to) { return from + (to - from) * std::clamp((distance - a) / (b - a), 0.F, 1.F); };
	if (distance < Middle) {
		return between(Heart - 2.F, Heart + 4.F, 3.F, 6.F);
	}
	return distance < Edge - 4.F ? between(Middle, Middle + 5.F, 6.F, 10.F) : between(Edge - 4.F, Edge + 6.F, 10.F, 16.F);
}

float StormPath::WalkPace(const float distance) {
	return 1.F - (1.F - WalkSlowest) * std::clamp(1.F - distance / Edge, 0.F, 1.F);
}

float StormPath::Fog(const float distance) {
	return std::clamp((Edge + 6.F - distance) / 12.F, 0.F, 1.F);
}
