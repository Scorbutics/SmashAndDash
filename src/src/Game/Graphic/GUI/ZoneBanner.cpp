#include "Game/__internalConfig/LoggerConfig.h"
#include "ZoneBanner.h"
#include <algorithm>
#include "Core/Draw/DrawableContainer.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Gameplay/Fight/BattleRules.h"
#include "../../Utils/IDs.h"

ZoneBanner::ZoneBanner(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 2) {
}

void ZoneBanner::refresh(unsigned int ellapsedTime) {
	m_age = std::min(Shown, m_age + ellapsedTime);
	if (m_worldState.battleStage() != nullptr) {
		return;
	}
	const auto level = m_worldState.zoneLevel();
	if (level <= 0) {
		return;
	}
	const auto name = m_worldState.getBattleRules().zoneName(level);
	const auto season = m_worldState.season();
	if (name.empty() || (name == m_zone && (season == m_season || season < 0))) {
		return;
	}
	SLOG(ska::LogLevel::Info) << "Zone : " << name << " (level " << level << ")";
	m_zone = name;
	m_level = level;
	m_season = season;
	m_painted = m_worldState.paintedPercent();
	m_age = 0;
}

void ZoneBanner::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_age < Shown && m_worldState.battleStage() == nullptr) {
		drawables.add(m_layer);
	}
}

void ZoneBanner::render(Ui::Canvas& canvas) const {
	const auto fadeIn = std::min(1.F, static_cast<float>(m_age) / Fade);
	const auto fadeOut = std::min(1.F, static_cast<float>(Shown - m_age) / Fade);
	const auto alpha = static_cast<unsigned char>(255.F * std::min(fadeIn, fadeOut));
	const auto screen = m_worldState.getCamera().getScreenSize();
	const auto width = std::min(screen.x - 64, m_worldState.painted() != nullptr ? 540 : 440);
	// It comes down a little as it shows
	const auto box = ska::Rectangle{ (screen.x - width) / 2, 18 + static_cast<int>(12.F * fadeIn) - 12, width, 70 };
	canvas.panel("panel_small.png", box, 18, alpha);
	auto title = Ui::TextStyle{};
	title.size = 24;
	title.color = Ui::Ink;
	title.alpha = alpha;
	canvas.text(m_zone, title, box.x + box.w / 2, box.y + 10, Ui::Align::Center);
	auto line = Ui::TextStyle{};
	line.size = 15;
	line.color = Ui::Faded;
	line.alpha = alpha;
	static const char* Seasons[] = { "Printemps", "Été", "Automne", "Hiver" };
	canvas.text((m_season >= 0 && m_season < 4 ? std::string{ Seasons[m_season] } + "    " : std::string{}) + "Pokémon sauvages : niveau " + std::to_string(m_level) + " environ" + (m_worldState.painted() != nullptr ? "    peint à " + std::to_string(m_painted) + " %" : std::string{}), line, box.x + box.w / 2, box.y + 42, Ui::Align::Center);
}
