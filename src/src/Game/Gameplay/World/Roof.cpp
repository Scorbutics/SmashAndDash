#include "Game/__internalConfig/LoggerConfig.h"
#include "Roof.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include "Generation/Region.h"
#include "Graphic/System/CameraSystem.h"
#include "Game/Gameplay/CustomEntityManager.h"
#include "Game/Gameplay/Data/SavePaths.h"
#include "Game/Gameplay/Control/PlayerControls.h"
#include "Game/Gameplay/World/WorldState.h"
#include "Game/Script/ScriptConstants.h"
#include "Scripting/ScriptVM.h"
#include "MapNames.h"
#include "Sizes.h"
#include "Base/IO/Assets.h"

Roof::Roof(CustomEntityManager& entityManager, WorldState& worldState) :
	m_entityManager(entityManager),
	m_worldState(worldState) {
}

void Roof::update(const unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	const auto came = !m_there;
	m_there = m_worldState.roof();
	// (The events of a map run the first time only : its script is asked each time)
	if (came && m_there) {
		auto context = ska::scripting::ScriptContext{};
		context.name = "./Levels/roof.miniska";
		// (Its tower : the name of the roof, <id>_9)
		const auto name = m_worldState.getMapName();
		m_worldState.getScripts().start(context.name, { "place", name.substr(0, name.rfind('_')) }, context);
	}
	if (!m_there) {
		skipIntro();
		m_bolts.stop();
		m_burst = -1.F;
	} else if (m_intro >= 0.F && !m_frozen) {
		m_intro += static_cast<float>(ellapsedTime);
		if (m_intro >= Intro::End) {
			skipIntro();
		}
	}
	// (A fight, a message, a menu : the bolts wait)
	if (const auto player = m_worldState.playerPosition(); m_there && player && m_worldState.battleStage() == nullptr && m_worldState.playerFree()) {
		const auto events = m_bolts.update(static_cast<int>(std::min(ellapsedTime, 100U)), player->x / units::BlockLength + 0.5F, player->y / units::BlockLength + 0.75F);
		const auto tell = [this](const char* what) {
			auto context = ska::scripting::ScriptContext{};
			context.name = "./Levels/roof.miniska";
			m_worldState.getScripts().start(context.name, { what, std::to_string(m_bolts.grounded()) }, context);
		};
		if (events.fell) {
			m_worldState.getCamera().shake(events.grounded || events.missed ? 380 : 150, events.grounded || events.missed ? 11 : 3);
		}
		if (events.hit || events.greatHit) {
			tell(events.greatHit ? "greatHit" : "hit");
		}
		if (events.grounded || events.missed) {
			SLOG(ska::LogLevel::Info) << "Roof : the great bolt " << (events.grounded ? "falls in the rod, " : "misses the rod, ") << m_bolts.grounded();
			tell(events.grounded ? "grounded" : "missed");
		}
	}
	if (m_burst >= 0.F) {
		m_burst += static_cast<float>(ellapsedTime);
		if (m_burst >= BurstEnd) {
			m_burst = -1.F;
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
		auto in = ska::Assets::stream(WorldDirectory() + tower + ".landmark");
		auto x = 0, y = 0;
		if (!(in >> x >> y)) {
			return;
		}
		m_tower = tower;
		m_foot = { x, y };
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

void Roof::startIntro(const bool whole) {
	skipIntro();
	m_intro = whole ? 0.F : Intro::Flash - 900.F;
	m_frozen = false;
	if (const auto* trainer = m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER); trainer != nullptr) {
		m_held = *trainer;
		HoldPlayerControls(m_entityManager, *m_held);
	}
}

void Roof::skipIntro() {
	m_intro = -1.F;
	m_frozen = false;
	if (m_held) {
		ReleasePlayerControls(m_entityManager, *m_held);
		m_held.reset();
	}
}

void Roof::burst() {
	m_bolts.stop();
	m_calm = true;
	m_burst = 0.F;
	if (m_view == nullptr || !m_view->ready()) {
		return;
	}
	// (What is seen from here, all of it)
	constexpr auto Wide = 104, High = 66;
	m_worldState.paintedWorld().paintAll(m_foot.first - Wide / 2, m_foot.second - High / 2, Wide, High);
	m_before = m_picture;
	m_picture = m_view->shown(m_worldState.paintedWorld());
	m_version++;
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
	if (m_bolts.act() != chunks::RoofBolts::Act::None) {
		return m_bolts.light();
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
	const auto px = player->x / units::BlockLength, py = player->y / units::BlockLength;
	m_age += ellapsedTime;
	if (m_age >= 2000) {
		m_age = 0;
		m_towers.clear();
		const auto region = worldgen::RegionOf(static_cast<int>(px), static_cast<int>(py));
		for (auto k = 0; k < 9; k++) {
			auto in = ska::Assets::stream(WorldDirectory() + mapnames::Dungeon("fleche", region.first + k % 3 - 1, region.second + k / 3 - 1) + ".landmark");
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
