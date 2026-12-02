#include "Places.h"
#include <cmath>
#include <tuple>
#include "../Generation/Infinite.h"
#include "../Generation/Region.h"
#include "Ford.h"
#include "Layout.h"

namespace {
	constexpr int RegionSide = 320;
	// (As InfiniteFiles : no entrance nearer to the paper)
	constexpr double AwayFromPaper = 6.;
}

bool dungeon::Places::inside(const int rx, const int ry) const {
	return m_borders != nullptr && m_borders->landAt(rx * RegionSide + RegionSide / 2, ry * RegionSide + RegionSide / 2) != borders::Land::Beyond;
}

dungeon::Places::Places(worldgen::Infinite& plain, const borders::Borders* borders) : m_borders(borders) {
	if (borders == nullptr) {
		return;
	}
	const auto& plan = borders->plan();
	const auto [sx, sy] = plan.start;
	const auto home = worldgen::RegionOf(sx, sy);
	const auto reach = plan.outer / RegionSide + 2;
	// Each land but the Racines (the Tree of the valley is their masterpiece) : the region with the most of that land on dry ground (100
	// points over it : in the land, out of the sea ; 4 at least, the Marees are islands : its entrance stands there, Places::stands), the
	// nearest to the start between two as good
	for (const auto land : { borders::Land::Pinceaux, borders::Land::Forges, borders::Land::Marees }) {
		auto best = std::optional<std::tuple<int, int, std::pair<int, int>>>{};
		for (auto ry = home.second - reach; ry <= home.second + reach; ry++) {
			for (auto rx = home.first - reach; rx <= home.first + reach; rx++) {
				if (worldgen::Cell2{ rx, ry } == home) {
					continue;
				}
				auto ours = 0;
				for (auto i = 0; i < 100; i++) {
					const auto x = rx * RegionSide + 16 + 32 * (i % 10), y = ry * RegionSide + 16 + 32 * (i / 10);
					// (Where an entrance may stand : InfiniteFiles keeps them AwayFromPaper of the paper)
					ours += borders->landAt(x, y) == land && plain.ocean(x, y) == worldgen::Sea::None && borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper ? 1 : 0;
				}
				if (ours < 4) {
					continue;
				}
				const auto key = std::make_tuple(-ours, std::abs(rx - home.first) + std::abs(ry - home.second), std::make_pair(rx, ry));
				if (!best || key < *best) {
					best = key;
				}
			}
		}
		if (best) {
			m_masterpieces[std::get<2>(*best)] = static_cast<int>(land);
		}
	}
}

std::optional<int> dungeon::Places::at(worldgen::Infinite& plain, const int rx, const int ry, const std::pair<int, int> home) const {
	if (std::make_pair(rx, ry) == home) {
		return std::nullopt;
	}
	if (inside(rx, ry)) {
		const auto found = m_masterpieces.find({ rx, ry });
		return found == m_masterpieces.end() ? std::nullopt : std::optional<int>{ found->second };
	}
	if (Chosen(rx, ry, plain.seed())) {
		return FactionOf(rx, ry);
	}
	// (A tower : the first region of its square in the Beyond that can have it)
	if (Tower(plain, rx, ry, home, [this](int x, int y) { return !inside(x, y); })) {
		return 4;
	}
	return std::nullopt;
}

std::optional<borders::Land> dungeon::Places::landOf(const int rx, const int ry) const {
	const auto found = m_masterpieces.find({ rx, ry });
	return found == m_masterpieces.end() ? std::nullopt : std::optional<borders::Land>{ static_cast<borders::Land>(found->second) };
}

bool dungeon::Places::stands(const int rx, const int ry, const int x, const int y) const {
	const auto land = landOf(rx, ry);
	return !land || (m_borders != nullptr && m_borders->landAt(x, y) == *land);
}
