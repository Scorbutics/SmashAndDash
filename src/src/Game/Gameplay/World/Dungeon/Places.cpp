#include "Places.h"
#include <cmath>
#include <tuple>
#include "../Generation/Infinite.h"
#include "../Generation/Region.h"
#include "Ford.h"
#include "Layout.h"
#include "Moat.h"
#include "../Generation/Noise.h"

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
	m_home = { home.first, home.second };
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
	// The white tower : the Blank island nearest the start, its middle on dry ground
	{
		const auto side = borders::BlankSquare * RegionSide;
		const auto qx = worldgen::FloorDiv(sx, side), qy = worldgen::FloorDiv(sy, side);
		auto best = std::optional<std::pair<long long, worldgen::Block>>{};
		for (auto j = qy - 3; j <= qy + 3; j++) {
			for (auto i = qx - 3; i <= qx + 3; i++) {
				const auto island = borders->blankIsland(i, j);
				if (!island || plain.ocean(island->first, island->second) != worldgen::Sea::None || plain.height(island->first, island->second) < 0.42) {
					continue;
				}
				const auto dx = static_cast<long long>(island->first - sx), dy = static_cast<long long>(island->second - sy);
				if (!best || dx * dx + dy * dy < best->first) {
					best = std::pair{ dx * dx + dy * dy, *island };
				}
			}
		}
		if (best) {
			m_white = best->second;
		}
	}
	// The frozen lake : the Beyond, ring after ring around the start (the nearest first, then the first along a ring), away from the paper
	const auto keep = [borders](const int x, const int y) { return borders->landAt(x, y) == borders::Land::Beyond && borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper; };
	for (auto ring = 1; ring <= reach + 3 && !m_lake; ring++) {
		for (auto j = -ring; j <= ring && !m_lake; j++) {
			for (auto i = -ring; i <= ring && !m_lake; i++) {
				if (std::max(std::abs(i), std::abs(j)) == ring && !inside(home.first + i, home.second + j)) {
					m_lake = LakeSite(plain, home.first + i, home.second + j, keep);
				}
			}
		}
	}
}

std::optional<worldgen::Block> dungeon::Places::hole(worldgen::Infinite& plain, const int rx, const int ry) const {
	if (m_borders == nullptr) {
		return std::nullopt;
	}
	const auto region = std::make_pair(rx, ry);
	if (const auto found = m_holes.find(region); found != m_holes.end()) {
		return found->second;
	}
	auto site = std::optional<worldgen::Block>{};
	if (region != m_home && lakeRegion() != region && whiteRegion() != region && m_masterpieces.count(region) == 0
		&& worldgen::H01(rx, ry, plain.seed() + 989) < 0.25) {
		const auto keep = [this](const int x, const int y) {
			const auto land = m_borders->landAt(x, y);
			return land != borders::Land::Paper && land != borders::Land::Valley && m_borders->paperAt(x + 0.5, y + 0.5) < -AwayFromPaper && !m_borders->blankAt(x, y);
		};
		site = HoleSite(plain, rx, ry, keep);
	}
	return m_holes[region] = site;
}

std::optional<std::pair<int, int>> dungeon::Places::whiteRegion() const {
	if (!m_white) {
		return std::nullopt;
	}
	return worldgen::RegionOf(m_white->first, m_white->second);
}

std::optional<std::pair<int, int>> dungeon::Places::lakeRegion() const {
	if (!m_lake) {
		return std::nullopt;
	}
	return worldgen::RegionOf(m_lake->middle.first, m_lake->middle.second);
}

std::optional<int> dungeon::Places::at(worldgen::Infinite& plain, const int rx, const int ry, const std::pair<int, int> home) const {
	if (std::make_pair(rx, ry) == home || lakeRegion() == std::make_pair(rx, ry)) {
		return std::nullopt;
	}
	if (whiteRegion() == std::make_pair(rx, ry)) {
		return 4;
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
