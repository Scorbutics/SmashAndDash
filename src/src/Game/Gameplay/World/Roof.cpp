#include "Game/__internalConfig/LoggerConfig.h"
#include "Roof.h"
#include <algorithm>
#include <fstream>
#include "Generation/InfiniteFiles.h"
#include "Game/Gameplay/CustomEntityManager.h"
#include "Game/Gameplay/Data/SavePaths.h"
#include "Game/Gameplay/World/WorldState.h"

Roof::Roof(CustomEntityManager& entityManager, WorldState& worldState) :
	m_entityManager(entityManager),
	m_worldState(worldState) {
}

void Roof::update(const unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	m_there = m_worldState.roof();
	if (m_worldState.dungeonKind() != "fleche") {
		return;
	}
	// The tower the player is in : w_fleche_<rx>_<ry>
	const auto map = m_worldState.getMapName();
	const auto tower = map.substr(0, map.rfind('_'));
	if (tower != m_tower) {
		auto in = std::ifstream{ WorldDirectory() + tower + ".landmark" };
		auto x = 0, y = 0;
		// (Indoors the streamer has no seed : the one of the world written)
		const auto seed = worldgen::InfiniteSeed(WorldDirectory());
		if (!seed || !(in >> x >> y)) {
			return;
		}
		m_tower = tower;
		m_view.reset();
		m_plan = std::make_unique<worldgen::Infinite>(*seed);
		m_view = std::make_unique<chunks::Panorama>(*m_plan, std::make_pair(x, y));
		m_version = 0;
	}
	// (On the roof already : as fast as it can)
	for (auto k = 0; m_view != nullptr && !m_view->ready() && k < (m_there ? 40 : 2); k++) {
		m_view->step();
	}
	if (m_there && view() != nullptr && m_version == 0) {
		m_picture = m_view->shown(m_worldState.paintedWorld());
		// The haze of the height, thicker far from under the tower
		for (auto y = 0; y < m_picture.height; y++) {
			for (auto x = 0; x < m_picture.width; x++) {
				const auto dx = static_cast<float>(x) / static_cast<float>(m_picture.width) - 0.5F, dy = static_cast<float>(y) / static_cast<float>(m_picture.height) - 0.5F;
				const auto k = std::min(0.5F, 0.10F + 1.1F * (dx * dx + dy * dy));
				auto* p = m_picture.at(x, y);
				constexpr float Haze[] = { 198.F, 210.F, 226.F };
				for (auto n = 0; n < 3; n++) {
					p[n] = static_cast<std::uint8_t>(static_cast<float>(p[n]) * (1.F - k) + Haze[n] * k);
				}
			}
		}
		m_version = 1;
		SLOG(ska::LogLevel::Info) << "Roof : the land around " << m_tower << " is drawn";
	}
}
