#include "Game/__internalConfig/LoggerConfig.h"
#include "Roof.h"
#include <fstream>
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
	if (m_worldState.outdoors()) {
		if (const auto season = m_worldState.season(); season >= 0) {
			m_season = season;
		}
		// (What is painted changes : drawn again the next time)
		m_tower.clear();
		m_view.reset();
		return;
	}
	if (m_worldState.dungeonKind() != "fleche") {
		return;
	}
	// The tower the player is in : w_fleche_<rx>_<ry>
	const auto map = m_worldState.getMapName();
	const auto tower = map.substr(0, map.rfind('_'));
	if (tower != m_tower) {
		auto in = std::ifstream{ WorldDirectory() + tower + ".landmark" };
		auto x = 0, y = 0;
		if (!(in >> x >> y)) {
			return;
		}
		m_tower = tower;
		m_version = 0;
		m_view = std::make_unique<chunks::LandView>(WorldDirectory(), "./Resources/Chipsets/corr.png", std::make_pair(x, y), static_cast<chunks::Season>(m_season));
	}
	// (A chunk each update on the roof, now and then before)
	if (m_view != nullptr && !m_view->ready() && (m_there || m_time / 500 != (m_time - ellapsedTime) / 500)) {
		m_view->step();
	}
	if (m_there && m_view != nullptr && m_view->ready() && m_version == 0) {
		m_picture = m_view->shown(m_worldState.paintedWorld());
		m_version = 1;
		SLOG(ska::LogLevel::Info) << "Roof : the land around " << m_tower << " is drawn, " << m_view->missing() << " chunks not written";
	}
}
