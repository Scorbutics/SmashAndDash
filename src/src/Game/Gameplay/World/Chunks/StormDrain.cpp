#include "StormDrain.h"
#include <algorithm>
#include <cmath>

using chunks::StormDrain;

namespace {
	float Distance(const std::pair<int, int> cell, const std::pair<float, float> from) {
		constexpr auto Size = static_cast<float>(chunks::Painted::Cell);
		return std::hypot((static_cast<float>(cell.first) + 0.5F) * Size - from.first, (static_cast<float>(cell.second) + 0.5F) * Size - from.second);
	}
}

int StormDrain::taken(const int x, const int y) const {
	const auto found = m_taken.find(RegionOf(x, y));
	return found == m_taken.end() ? 0 : found->second;
}

bool StormDrain::take(Painted& world, const std::pair<float, float> player, const std::pair<float, float> middle, const std::function<bool(int, int)>& safe, std::minstd_rand& random) {
	const auto roll = [&random]() { return std::uniform_real_distribution<float>{ 0.F, 1.F }(random); };
	// (A few tries : many blocks are taken already, or safe ; half of them around the player)
	constexpr auto Tries = 10;
	const auto first = static_cast<int>(random() % 2);
	for (auto k = first; k < Tries; k++) {
		const auto here = k % 2 == 0;
		const auto angle = roll() * 6.2831853F;
		const auto away = (here ? Around : Reach) * std::sqrt(roll());
		const auto& from = here ? player : middle;
		const auto x = static_cast<int>(from.first + std::cos(angle) * away), y = static_cast<int>(from.second + std::sin(angle) * away);
		// (The middle of its cell : a cell is taken whole)
		const auto cell = std::make_pair(x / Painted::Cell, y / Painted::Cell);
		if (!world.painted(x, y) || Distance(cell, middle) > Reach || Distance(cell, player) < Near || taken(x, y) >= MostCells) {
			continue;
		}
		const auto left = cell.first * Painted::Cell, top = cell.second * Painted::Cell;
		if (safe(left, top) || safe(left + 1, top) || safe(left, top + 1) || safe(left + 1, top + 1)) {
			continue;
		}
		add(world.wash(x, y));
		return true;
	}
	return false;
}

void StormDrain::add(const std::pair<int, int> cell) {
	m_held.push_back(cell);
	m_taken[RegionOf(cell.first * Painted::Cell, cell.second * Painted::Cell)]++;
}

void StormDrain::release(const std::pair<float, float> from) {
	m_from = from;
	m_radius = 0.F;
	m_releasing = true;
	// (The farthest first : taken from the end)
	std::sort(m_held.begin(), m_held.end(), [&](const auto& a, const auto& b) { return Distance(a, from) > Distance(b, from); });
}

bool StormDrain::rush(Painted& world, const unsigned int elapsed) {
	m_radius += Rush * static_cast<float>(elapsed) / 1000.F;
	while (m_releasing && !m_held.empty() && Distance(m_held.back(), m_from) <= m_radius) {
		world.restore(m_held.back());
		m_held.pop_back();
	}
	if (m_held.empty()) {
		clear();
	}
	return m_releasing;
}

void StormDrain::clear() {
	m_held.clear();
	m_taken.clear();
	m_releasing = false;
}
