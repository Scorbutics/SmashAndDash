#include "Game/__internalConfig/LoggerConfig.h"
#include "Roof.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include "Generation/Region.h"
#include "Graphic/System/CameraSystem.h"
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
	if (!m_there) {
		skipIntro();
	} else if (m_intro >= 0.F && !m_frozen) {
		m_intro += static_cast<float>(ellapsedTime);
		if (m_intro >= Intro::End) {
			skipIntro();
		}
	}
	m_blown += static_cast<float>(ellapsedTime) * wind();
	if (m_worldState.outdoors()) {
		look(ellapsedTime);
		if (const auto season = m_worldState.season(); season >= 0) {
			m_season = season;
		}
		// (What is painted changes : drawn again the next time)
		m_tower.clear();
		m_view.reset();
		return;
	}
	m_gaze = 0.F;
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

float Roof::gloom() const {
	constexpr auto Usual = 0.55F;
	if (intro() < 0.F) {
		return Usual;
	}
	const auto up = std::clamp((intro() - 400.F) / 2200.F, 0.F, 1.F), down = std::clamp((intro() - Intro::Name) / 1800.F, 0.F, 1.F);
	return Usual + (1.F - Usual) * up * (1.F - 0.7F * down);
}

float Roof::lit() const {
	if (intro() >= 0.F) {
		const auto since = intro() - Intro::Flash;
		return since < 0.F ? 0.F : std::clamp(1.F - since / 2200.F, 0.F, 1.F);
	}
	const auto strike = m_time % Strike;
	return storm() && strike < Light ? 1.F - static_cast<float>(strike) / static_cast<float>(Light) : 0.F;
}

void Roof::look(const unsigned int ellapsedTime) {
	const auto player = m_worldState.playerPosition();
	// (A fight has its own camera)
	if (!player || m_worldState.battleStage() != nullptr) {
		return;
	}
	const auto px = player->x / 48.F, py = player->y / 48.F;
	m_age += ellapsedTime;
	if (m_age >= 2000) {
		m_age = 0;
		m_towers.clear();
		const auto region = worldgen::RegionOf(static_cast<int>(px), static_cast<int>(py));
		for (auto k = 0; k < 9; k++) {
			auto in = std::ifstream{ WorldDirectory() + "w_fleche_" + std::to_string(region.first + k % 3 - 1) + "_" + std::to_string(region.second + k / 3 - 1) + ".landmark" };
			auto x = 0, y = 0;
			if (in >> x >> y) {
				m_towers.emplace_back(x, y);
			}
		}
	}
	// (In front of it, or around its foot)
	auto wanted = 0.F;
	for (const auto& [x, y] : m_towers) {
		const auto far = std::hypot((px - static_cast<float>(x)) * 1.2F, std::max(0.F, py - static_cast<float>(y) - 2.F) + std::max(0.F, static_cast<float>(y) - 8.F - py) * 2.F);
		wanted = std::max(wanted, std::clamp((15.F - far) / 9.F, 0.F, 1.F));
	}
	wanted = wanted * wanted * (3.F - 2.F * wanted);
	const auto before = m_gaze;
	m_gaze += (wanted - m_gaze) * (1.F - std::exp(-static_cast<float>(ellapsedTime) / 420.F));
	if (std::abs(wanted - m_gaze) < 0.002F) {
		m_gaze = wanted;
	}
	if (m_gaze != before) {
		m_worldState.getCamera().setZoom(m_worldState.mapZoom() * (1.F - GoBack * m_gaze));
	}
}
