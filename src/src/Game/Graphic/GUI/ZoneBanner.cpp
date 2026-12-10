#include "Game/__internalConfig/LoggerConfig.h"
#include "ZoneBanner.h"
#include <algorithm>
#include <cctype>
#include "Core/Draw/DrawableContainer.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Gameplay/Fight/BattleRules.h"
#include "../../Utils/IDs.h"
#include "../../Gameplay/World/Sizes.h"
#include "../../Gameplay/World/Borders/Borders.h"

ZoneBanner::ZoneBanner(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 2),
	m_piece(worldState, "./Data/Ui/hud/zone.miniska") {
}

void ZoneBanner::refresh(unsigned int ellapsedTime) {
	m_age = std::min(Shown, m_age + ellapsedTime);
	if (m_worldState.battleStage() != nullptr) {
		return;
	}
	if (auto title = m_worldState.takeTitle()) {
		SLOG(ska::LogLevel::Info) << "Zone : the title " << title->first << " (" << title->second << ")";
		m_titled = true;
		m_zone = std::move(title->first);
		m_line = std::move(title->second);
		m_age = 0;
		m_piece.clear();
		return;
	}
	// (A title stays its time)
	if (m_titled && m_age < Shown) {
		return;
	}
	m_titled = false;
	const auto level = m_worldState.zoneLevel();
	if (level <= 0) {
		return;
	}
	// (A Blank island : its own name, whatever the level there ; a land whose pack is gone : the Terres effacées, Data/World/beyond.miniska)
	const auto player = m_worldState.playerPosition();
	const auto bx = player ? static_cast<int>((player->x + 24.F) / units::BlockLength) : 0, by = player ? static_cast<int>((player->y + 36.F) / units::BlockLength) : 0;
	const auto blank = player && m_worldState.placeAt(bx, by) == WorldState::Place::Blank;
	const auto* edges = m_worldState.bordersOf();
	const auto gone = blank && edges != nullptr && borders::IsBlank(edges->landAt(bx, by));
	const auto name = gone ? std::string{ "Terres effacées" } : blank ? std::string{ "Île blanche" } : m_worldState.getBattleRules().zoneName(level);
	const auto season = m_worldState.season();
	if (name.empty() || (name == m_zone && (season == m_season || season < 0))) {
		return;
	}
	SLOG(ska::LogLevel::Info) << "Zone : " << name << " (level " << level << ")";
	// (A zone of this name for the first time : its jingle ; zone_<its name>, in the Carnet)
	if (name != m_zone) {
		auto key = std::string{ "zone_" };
		for (const auto c : name) {
			key += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';
		}
		if (m_worldState.getCarnet().claim(key)) {
			m_worldState.jingle("land");
		}
	}
	m_zone = name;
	m_level = level;
	m_season = season;
	m_painted = m_worldState.paintedPercent();
	m_age = 0;
	m_piece.clear();
}

void ZoneBanner::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_age < Shown && m_worldState.battleStage() == nullptr) {
		if (!m_piece.built() || m_piece.stale()) {
			m_piece.begin();
			if (m_titled) {
				m_piece.call("title", { ska::NodeValue{ std::make_shared<std::string>(m_zone) }, ska::NodeValue{ std::make_shared<std::string>(m_line) } });
			} else {
				m_piece.call("build", { ska::NodeValue{ std::make_shared<std::string>(m_zone) }, ska::NodeValue{ static_cast<ska::Integer>(m_season) },
					ska::NodeValue{ static_cast<ska::Integer>(m_level) }, ska::NodeValue{ static_cast<ska::Integer>(m_worldState.painted() != nullptr ? m_painted : -1) }});
			}
		}
		drawables.add(m_layer);
	}
}

void ZoneBanner::render(Ui::Canvas& canvas) const {
	const auto fadeIn = std::min(1.F, static_cast<float>(m_age) / Fade);
	const auto fadeOut = std::min(1.F, static_cast<float>(Shown - m_age) / Fade);
	const auto alpha = static_cast<unsigned char>(255.F * std::min(fadeIn, fadeOut));
	// It comes down a little as it shows
	m_piece.render(canvas, m_age, alpha, 0, static_cast<int>(12.F * fadeIn) - 12);
}
